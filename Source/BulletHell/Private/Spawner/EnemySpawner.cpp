// Fill out your copyright notice in the Description page of Project Settings.

#include "Spawner/EnemySpawner.h"

#include "DataAsset/BulletHellWaveDataAsset.h"
#include "Entity/Enemy/EnemyFighterjet.h"
#include "Entity/Item/BulletHellItemActor.h"
#include "Entity/Weapon/Projectile/ProjectileBase.h"
#include "Kismet/GameplayStatics.h"
#include "Pooling/BulletHellPoolSubsystem.h"

AEnemySpawner::AEnemySpawner()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AEnemySpawner::BeginPlay()
{
	Super::BeginPlay();

	CachePlayerPawn();

	if (WaveData)
	{
		WaveData->EnsureDefaultItemDropSettings();
	}

	if (bPrewarmWavePoolsOnBeginPlay)
	{
		PrewarmPools();
	}

	if (bAutoStart)
	{
		StartSpawning();
	}
}

void AEnemySpawner::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateSpawning(DeltaTime);
}

int32 AEnemySpawner::GetCurrentWaveNumber() const
{
	return CurrentWaveIndex == INDEX_NONE ? 0 : CurrentWaveIndex + 1;
}

void AEnemySpawner::StartSpawning()
{
	if (!WaveData)
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemySpawner: WaveData is empty."));
		return;
	}

	if (WaveData->GetRuntimeWaveCount() <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemySpawner: WaveData has no valid waves."));
		return;
	}

	if (WaveData->Waves.Num() != UBulletHellWaveDataAsset::MaxWaveCount)
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemySpawner: Runtime uses first %d waves. Current asset wave count is %d."),
		       UBulletHellWaveDataAsset::MaxWaveCount,
		       WaveData->Waves.Num());
	}

	bIsSpawning = true;
	bWaitingForNextWave = false;
	CurrentWaveIndex = INDEX_NONE;
	ActiveWaveEnemies.Reset();

	StartWave(0);
}

void AEnemySpawner::StopSpawning()
{
	bIsSpawning = false;
	bWaitingForNextWave = false;
}

void AEnemySpawner::SetWaveData(UBulletHellWaveDataAsset* NewWaveData)
{
	if (WaveData == NewWaveData)
	{
		return;
	}

	WaveData = NewWaveData;
	if (WaveData)
	{
		WaveData->EnsureDefaultItemDropSettings();
	}
	StopSpawning();
}

void AEnemySpawner::CachePlayerPawn()
{
	if (IsValid(CachedPlayerPawn))
	{
		return;
	}

	CachedPlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
}

void AEnemySpawner::PrewarmPools()
{
	UBulletHellPoolSubsystem* PoolSubsystem = GetWorld()
		                                          ? GetWorld()->GetSubsystem<UBulletHellPoolSubsystem>()
		                                          : nullptr;
	if (!PoolSubsystem)
	{
		return;
	}

	// WaveData에 등장하는 Enemy와 Enemy Projectile은 스폰 순간에 끊김이 생기지 않도록
	// BeginPlay에서 미리 생성해 둔다. 추가 아이템/무기는 AdditionalPrewarmPools에 직접 등록한다.
	TSet<UClass*> PrewarmedEnemyClasses;
	TSet<UClass*> PrewarmedProjectileClasses;
	TSet<UClass*> PrewarmedItemClasses;
	if (WaveData)
	{
		const int32 RuntimeWaveCount = WaveData->GetRuntimeWaveCount();
		for (int32 WaveIndex = 0; WaveIndex < RuntimeWaveCount; ++WaveIndex)
		{
			const FBulletHellWaveDefinition& WaveDefinition = WaveData->Waves[WaveIndex];
			for (const FBulletHellEnemySpawnSpec& SpawnSpec : WaveDefinition.EnemySpecs)
			{
				UClass* EnemyClass = SpawnSpec.EnemyClass.Get();
				if (EnemyClass && !PrewarmedEnemyClasses.Contains(EnemyClass))
				{
					PoolSubsystem->PrewarmPool(SpawnSpec.EnemyClass, PrewarmCountPerEnemyClass);
					PrewarmedEnemyClasses.Add(EnemyClass);
				}

				UClass* ProjectileClass = SpawnSpec.ProjectileClass.Get();
				if (ProjectileClass && !PrewarmedProjectileClasses.Contains(ProjectileClass))
				{
					PoolSubsystem->PrewarmPool(ProjectileClass, PrewarmCountPerProjectileClass);
					PrewarmedProjectileClasses.Add(ProjectileClass);
				}
			}

			for (const FBulletHellItemDropSpec& ItemDropSpec : WaveDefinition.ItemDropSpecs)
			{
				UClass* ItemClass = ItemDropSpec.ItemClass.Get();
				if (ItemClass && !PrewarmedItemClasses.Contains(ItemClass))
				{
					PoolSubsystem->PrewarmPool(ItemDropSpec.ItemClass, PrewarmCountPerItemClass);
					PrewarmedItemClasses.Add(ItemClass);
				}
			}
		}
	}

	PoolSubsystem->PrewarmPools(AdditionalPrewarmPools);
}

void AEnemySpawner::UpdateSpawning(float DeltaTime)
{
	if (!bIsSpawning || !WaveData)
	{
		return;
	}

	CachePlayerPawn();
	CleanupInvalidEnemies();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (bWaitingForNextWave)
	{
		if (World->GetTimeSeconds() >= NextWaveStartTime)
		{
			StartWave(CurrentWaveIndex + 1);
		}
		return;
	}

	const FBulletHellWaveDefinition* WaveDefinition = GetCurrentWaveDefinition();
	if (!WaveDefinition)
	{
		StopSpawning();
		OnAllWavesCompleted.Broadcast();
		return;
	}

	CurrentWaveElapsedTime += DeltaTime;
	if (CurrentWaveElapsedTime < WaveDefinition->InitialDelay)
	{
		return;
	}

	if (SpawnedCountInCurrentWave >= WaveDefinition->TotalSpawnCount)
	{
		if (CanCompleteWave(*WaveDefinition))
		{
			CompleteCurrentWave();
		}
		return;
	}

	TimeSinceLastSpawn += DeltaTime;
	if (TimeSinceLastSpawn >= WaveDefinition->SpawnInterval)
	{
		TimeSinceLastSpawn = 0.0f;
		SpawnEnemyBatch(*WaveDefinition);
	}
}

void AEnemySpawner::StartWave(int32 NewWaveIndex)
{
	if (!WaveData || NewWaveIndex >= WaveData->GetRuntimeWaveCount())
	{
		StopSpawning();
		OnAllWavesCompleted.Broadcast();
		return;
	}

	CurrentWaveIndex = NewWaveIndex;
	SpawnedCountInCurrentWave = 0;
	CurrentWaveElapsedTime = 0.0f;
	TimeSinceLastSpawn = BIG_NUMBER;
	bWaitingForNextWave = false;
	ActiveWaveEnemies.Reset();

	if (const FBulletHellWaveDefinition* WaveDefinition = GetCurrentWaveDefinition())
	{
		UE_LOG(LogTemp, Warning, TEXT("Spawner broadcast wave: %d"), CurrentWaveIndex + 1);
		OnWaveStarted.Broadcast(CurrentWaveIndex + 1);
	}
}

void AEnemySpawner::CompleteCurrentWave()
{
	const FBulletHellWaveDefinition* WaveDefinition = GetCurrentWaveDefinition();
	if (!WaveDefinition)
	{
		return;
	}

	OnWaveCompleted.Broadcast(CurrentWaveIndex + 1);

	const int32 NextWaveIndex = CurrentWaveIndex + 1;
	if (!WaveData || NextWaveIndex >= WaveData->GetRuntimeWaveCount())
	{
		StopSpawning();
		OnAllWavesCompleted.Broadcast();
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		StopSpawning();
		return;
	}

	bWaitingForNextWave = true;
	NextWaveStartTime = World->GetTimeSeconds() + WaveDefinition->DelayAfterWave;
}

void AEnemySpawner::CleanupInvalidEnemies()
{
	ActiveWaveEnemies.RemoveAll([](const TObjectPtr<AEnemyFighterjet>& Enemy)
	{
		return !IsValid(Enemy) || Enemy->IsHidden() || !Enemy->CanBeAttacked_Implementation();
	});
}

const FBulletHellWaveDefinition* AEnemySpawner::GetCurrentWaveDefinition() const
{
	if (!WaveData || CurrentWaveIndex == INDEX_NONE || CurrentWaveIndex >= UBulletHellWaveDataAsset::MaxWaveCount)
	{
		return nullptr;
	}

	return WaveData->Waves.IsValidIndex(CurrentWaveIndex) ? &WaveData->Waves[CurrentWaveIndex] : nullptr;
}

const FBulletHellEnemySpawnSpec* AEnemySpawner::SelectEnemySpawnSpec(
	const FBulletHellWaveDefinition& WaveDefinition) const
{
	float TotalWeight = 0.0f;
	for (const FBulletHellEnemySpawnSpec& SpawnSpec : WaveDefinition.EnemySpecs)
	{
		if (SpawnSpec.EnemyClass && SpawnSpec.SpawnWeight > 0.0f)
		{
			TotalWeight += SpawnSpec.SpawnWeight;
		}
	}

	if (TotalWeight <= 0.0f)
	{
		return nullptr;
	}

	float RandomWeight = FMath::FRandRange(0.0f, TotalWeight);
	for (const FBulletHellEnemySpawnSpec& SpawnSpec : WaveDefinition.EnemySpecs)
	{
		if (!SpawnSpec.EnemyClass || SpawnSpec.SpawnWeight <= 0.0f)
		{
			continue;
		}

		RandomWeight -= SpawnSpec.SpawnWeight;
		if (RandomWeight <= 0.0f)
		{
			return &SpawnSpec;
		}
	}

	return nullptr;
}

bool AEnemySpawner::CanCompleteWave(const FBulletHellWaveDefinition& WaveDefinition) const
{
	return !WaveDefinition.bWaitForEnemiesDestroyed || ActiveWaveEnemies.Num() == 0;
}

bool AEnemySpawner::SpawnEnemyBatch(const FBulletHellWaveDefinition& WaveDefinition)
{
	const FBulletHellEnemySpawnSpec* SpawnSpec = SelectEnemySpawnSpec(WaveDefinition);
	if (!SpawnSpec)
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemySpawner: No valid enemy spec in wave %d."), CurrentWaveIndex + 1);
		return false;
	}

	const int32 RemainingSpawnCount = WaveDefinition.TotalSpawnCount - SpawnedCountInCurrentWave;
	const int32 SpawnCount = FMath::Min(FMath::Max(SpawnSpec->CountPerSpawn, 1), RemainingSpawnCount);
	bool bSpawnedAny = false;

	for (int32 Index = 0; Index < SpawnCount; ++Index)
	{
		if (SpawnEnemyFromSpec(*SpawnSpec))
		{
			++SpawnedCountInCurrentWave;
			bSpawnedAny = true;
		}
	}

	return bSpawnedAny;
}

bool AEnemySpawner::SpawnEnemyFromSpec(const FBulletHellEnemySpawnSpec& SpawnSpec)
{
	if (!SpawnSpec.EnemyClass)
	{
		return false;
	}

	FVector SpawnLocation = FVector::ZeroVector;
	if (!FindSpawnLocation(SpawnLocation))
	{
		UE_LOG(LogTemp, Warning, TEXT("EnemySpawner: Failed to find spawn location."));
		return false;
	}

	const FVector PlayerLocation = IsValid(CachedPlayerPawn)
		                               ? CachedPlayerPawn->GetActorLocation()
		                               : SpawnLocation + FVector::ForwardVector;
	const FRotator SpawnRotation = (PlayerLocation - SpawnLocation).Rotation();

	UBulletHellPoolSubsystem* PoolSubsystem = GetWorld()->GetSubsystem<UBulletHellPoolSubsystem>();
	if (!PoolSubsystem)
	{
		return false;
	}

	AActor* PooledActor = PoolSubsystem->AcquireActorFromPool(
		SpawnSpec.EnemyClass,
		FTransform(SpawnRotation, SpawnLocation),
		this,
		nullptr);
	AEnemyFighterjet* SpawnedEnemy = Cast<AEnemyFighterjet>(PooledActor);

	if (!SpawnedEnemy)
	{
		return false;
	}

	SpawnedEnemy->InitializeFromSpawnSpec(SpawnSpec);
	if (!SpawnedEnemy->GetController())
	{
		SpawnedEnemy->SpawnDefaultController();
	}

	SpawnedEnemy->SetCombatTarget(CachedPlayerPawn);
	SpawnedEnemy->StartAttack();
	SpawnedEnemy->OnEnemyDestroyed.AddUniqueDynamic(this, &AEnemySpawner::HandleEnemyDestroyed);
	ActiveWaveEnemies.Add(SpawnedEnemy);
	return true;
}

bool AEnemySpawner::FindSpawnLocation(FVector& OutSpawnLocation) const
{
	if (!IsValid(CachedPlayerPawn))
	{
		return false;
	}

	const float SafeMaxDistance = FMath::Max(MaxSpawnDistanceFromPlayer, 1.0f);
	const float SafeMinDistance = FMath::Clamp(MinSpawnDistanceFromPlayer, 0.0f, SafeMaxDistance);
	const int32 AttemptCount = FMath::Max(MaxSpawnLocationAttempts, 1);

	for (int32 Attempt = 0; Attempt < AttemptCount; ++Attempt)
	{
		FVector Direction = bUseSphericalSpawnArea
			                    ? FMath::VRand()
			                    : FVector(FMath::FRandRange(-1.0f, 1.0f), FMath::FRandRange(-1.0f, 1.0f)
			                              , 0.0f).GetSafeNormal();
		if (Direction.IsNearlyZero())
		{
			Direction = FVector::ForwardVector;
		}

		const float Distance = FMath::FRandRange(SafeMinDistance, SafeMaxDistance);
		OutSpawnLocation = CachedPlayerPawn->GetActorLocation() + Direction * Distance;
		return true;
	}

	return false;
}

const FBulletHellItemDropSpec* AEnemySpawner::SelectItemDropSpec(const FBulletHellWaveDefinition& WaveDefinition) const
{
	// WaveData의 ItemDropSpecs를 Enemy SpawnWeight와 같은 방식으로 추첨한다.
	// SpawnWeight가 0 이하이거나 ItemClass가 비어 있는 항목은 런타임 후보에서 제외한다.
	float TotalWeight = 0.0f;
	for (const FBulletHellItemDropSpec& ItemDropSpec : WaveDefinition.ItemDropSpecs)
	{
		if (ItemDropSpec.ItemClass && ItemDropSpec.SpawnWeight > 0.0f)
		{
			TotalWeight += ItemDropSpec.SpawnWeight;
		}
	}

	if (TotalWeight <= 0.0f)
	{
		return nullptr;
	}

	float RandomWeight = FMath::FRandRange(0.0f, TotalWeight);
	for (const FBulletHellItemDropSpec& ItemDropSpec : WaveDefinition.ItemDropSpecs)
	{
		if (!ItemDropSpec.ItemClass || ItemDropSpec.SpawnWeight <= 0.0f)
		{
			continue;
		}

		RandomWeight -= ItemDropSpec.SpawnWeight;
		if (RandomWeight <= 0.0f)
		{
			return &ItemDropSpec;
		}
	}

	return nullptr;
}

bool AEnemySpawner::TrySpawnItemDrop(const FVector& SpawnLocation)
{
	// 적이 죽을 때마다 먼저 Wave의 ItemDropChance로 드랍 여부를 굴린 뒤,
	// 성공했을 때만 Wave별 Powerup/Shield 가중치로 실제 아이템을 선택한다.
	const FBulletHellWaveDefinition* WaveDefinition = GetCurrentWaveDefinition();
	if (!WaveDefinition)
	{
		return false;
	}

	if (FMath::FRand() > WaveDefinition->ItemDropChance)
	{
		return false;
	}

	const FBulletHellItemDropSpec* ItemDropSpec = SelectItemDropSpec(*WaveDefinition);
	if (!ItemDropSpec || !ItemDropSpec->ItemClass)
	{
		return false;
	}

	return SpawnItemDrop(ItemDropSpec->ItemClass, SpawnLocation) != nullptr;
}

ABulletHellItemActor* AEnemySpawner::SpawnItemDrop(
	TSubclassOf<ABulletHellItemActor> ItemClass,
	const FVector& SpawnLocation)
{
	// 아이템도 Projectile/Enemy와 같은 풀을 사용한다. 풀이 없을 때만 일반 SpawnActor로 폴백한다.
	// 드랍 위치는 Enemy 사망 위치를 그대로 쓰고, 회전만 랜덤으로 줘서 같은 위치 반복감을 줄인다.
	if (!ItemClass || !GetWorld())
	{
		return nullptr;
	}

	const FRotator SpawnRotation(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f);
	const FTransform SpawnTransform(SpawnRotation, SpawnLocation);
	AActor* ItemActor = nullptr;
	if (UBulletHellPoolSubsystem* PoolSubsystem = GetWorld()->GetSubsystem<UBulletHellPoolSubsystem>())
	{
		ItemActor = PoolSubsystem->AcquireActorFromPool(ItemClass, SpawnTransform, this, nullptr);
	}
	else
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ItemActor = GetWorld()->SpawnActor<ABulletHellItemActor>(ItemClass, SpawnTransform, SpawnParams);
	}

	return Cast<ABulletHellItemActor>(ItemActor);
}

void AEnemySpawner::HandleEnemyDestroyed(AEnemyFighterjet* Enemy, FVector DeathLocation)
{
	ActiveWaveEnemies.RemoveAll([Enemy](const TObjectPtr<AEnemyFighterjet>& ActiveEnemy)
	{
		return ActiveEnemy == Enemy;
	});

	TrySpawnItemDrop(DeathLocation);
}
