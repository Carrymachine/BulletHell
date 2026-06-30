// Fill out your copyright notice in the Description page of Project Settings.

#include "Entity/Enemy/EnemyFighterjet.h"

#include "NiagaraFunctionLibrary.h"
#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DataAsset/BulletHellWaveDataAsset.h"
#include "Entity/Combat/BulletHellHealthComponent.h"
#include "Entity/Enemy/Component/EnemyAttackComponent.h"
#include "Entity/Enemy/EnemyAIController.h"
#include "Entity/Interface/Attacker.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "NiagaraComponent.h"
#include "Pooling/BulletHellPoolableComponent.h"
#include "Pooling/BulletHellPoolSubsystem.h"
#include "TimerManager.h"
#include "Stage/Gamemode/BulletHellGamemode.h"

AEnemyFighterjet::AEnemyFighterjet()
{
	PrimaryActorTick.bCanEverTick = true;
	AIControllerClass = AEnemyAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	CollisionComponent = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComponent"));
	SetRootComponent(CollisionComponent);
	CollisionComponent->InitSphereRadius(80.0f);
	CollisionComponent->SetCollisionProfileName(TEXT("Pawn"));
	CollisionComponent->SetEnableGravity(false);

	VisualMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VisualMeshComponent"));
	VisualMeshComponent->SetupAttachment(CollisionComponent);
	VisualMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	MuzzleComponent = CreateDefaultSubobject<USceneComponent>(TEXT("MuzzleComponent"));
	MuzzleComponent->SetupAttachment(VisualMeshComponent);
	MuzzleComponent->SetRelativeLocation(FVector(220.0f, 0.0f, 0.0f));

	FloatingPawnMovementComponent = CreateDefaultSubobject<
		UFloatingPawnMovement>(TEXT("FloatingPawnMovementComponent"));
	FloatingPawnMovementComponent->SetUpdatedComponent(CollisionComponent);
	FloatingPawnMovementComponent->bConstrainToPlane = false;
	FloatingPawnMovementComponent->MaxSpeed = RandomMoveMaxSpeed;
	FloatingPawnMovementComponent->Acceleration = RandomMoveAcceleration;
	FloatingPawnMovementComponent->Deceleration = RandomMoveDeceleration;

	HealthComponent = CreateDefaultSubobject<UBulletHellHealthComponent>(TEXT("HealthComponent"));
	HealthComponent->SetMaxHealth(EnemyMaxHealth, true);
	HealthComponent->SetDestroyOwnerOnDeath(false);

	EnemyAttackComponent = CreateDefaultSubobject<UEnemyAttackComponent>(TEXT("EnemyAttackComponent"));

	PoolableComponent = CreateDefaultSubobject<UBulletHellPoolableComponent>(TEXT("PoolableComponent"));
}

void AEnemyFighterjet::BeginPlay()
{
	Super::BeginPlay();

	RandomMoveAnchorLocation = GetActorLocation();
	ApplyRandomMovementSettings();

	if (HealthComponent)
	{
		HealthComponent->SetMaxHealth(EnemyMaxHealth, true);
		HealthComponent->SetDestroyOwnerOnDeath(false);
		HealthComponent->OnDeath.AddUniqueDynamic(this, &AEnemyFighterjet::HandleDeath);
	}

	PickRandomMoveTarget();
}

void AEnemyFighterjet::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateRandomMovement(DeltaTime);
	UpdateTargetRotation(DeltaTime);
}

UPawnMovementComponent* AEnemyFighterjet::GetMovementComponent() const
{
	return FloatingPawnMovementComponent;
}

void AEnemyFighterjet::ReceiveAttack_Implementation(float Damage, AActor* DamageInstigator, AActor* DamageCauser)
{
	if (HealthComponent)
	{
		HealthComponent->ApplyDamage(Damage, DamageCauser ? DamageCauser : DamageInstigator);
	}
}

void AEnemyFighterjet::IsAlive_Implementation() const
{
}

bool AEnemyFighterjet::CanBeAttacked_Implementation() const
{
	return HealthComponent && HealthComponent->IsAlive() && !IsPooled() && !IsHidden();
}

void AEnemyFighterjet::HandleAcquireFromPool()
{
	if (FloatingPawnMovementComponent)
	{
		FloatingPawnMovementComponent->StopMovementImmediately();
	}

	RandomMoveAnchorLocation = GetActorLocation();
	bHasRandomMoveTarget = false;
	bHasEnteredCombatDistance = false;
	NextRandomMoveTargetTime = 0.0f;
}

void AEnemyFighterjet::HandleReturnToPool()
{
	StopAttack();
	SetCombatTarget(nullptr);

	if (FloatingPawnMovementComponent)
	{
		FloatingPawnMovementComponent->StopMovementImmediately();
	}

	bHasRandomMoveTarget = false;
	bHasEnteredCombatDistance = false;
}

bool AEnemyFighterjet::IsPooled() const
{
	return PoolableComponent && PoolableComponent->IsInPool();
}

void AEnemyFighterjet::StartAttack()
{
	if (IsPooled() || IsHidden())
	{
		return;
	}

	if (EnemyAttackComponent)
	{
		IAttacker::Execute_StartAttack(EnemyAttackComponent);
	}
}

void AEnemyFighterjet::StopAttack()
{
	if (EnemyAttackComponent)
	{
		IAttacker::Execute_StopAttack(EnemyAttackComponent);
	}
}

void AEnemyFighterjet::SetCombatTarget(AActor* NewTarget)
{
	CombatTarget = NewTarget;

	if (EnemyAttackComponent)
	{
		EnemyAttackComponent->SetCombatTarget(NewTarget);
	}
}

FVector AEnemyFighterjet::GetMuzzleLocation() const
{
	return MuzzleComponent ? MuzzleComponent->GetComponentLocation() : GetActorLocation();
}

void AEnemyFighterjet::InitializeFromSpawnSpec(const FBulletHellEnemySpawnSpec& SpawnSpec)
{
	EnemyMaxHealth = FMath::Max(SpawnSpec.MaxHealth, 1.0f);
	RandomMoveMaxSpeed = SpawnSpec.RandomMoveMaxSpeed;
	RandomMoveAcceleration = SpawnSpec.RandomMoveAcceleration;
	RandomMoveDeceleration = SpawnSpec.RandomMoveDeceleration;
	PreferredCombatDistance = SpawnSpec.PreferredCombatDistance;
	CombatDistanceTolerance = SpawnSpec.CombatDistanceTolerance;
	ReapproachCombatDistance = SpawnSpec.ReapproachCombatDistance;
	RandomMoveRadius = SpawnSpec.RandomMoveRadius;
	RandomMoveVerticalRange = SpawnSpec.RandomMoveVerticalRange;

	if (HealthComponent)
	{
		HealthComponent->SetMaxHealth(EnemyMaxHealth, true);
	}

	if (EnemyAttackComponent)
	{
		EnemyAttackComponent->ConfigureProjectileAttack(
			SpawnSpec.ProjectileClass,
			SpawnSpec.ProjectileDamage,
			SpawnSpec.ProjectileSpeed,
			SpawnSpec.FireInterval);
	}

	ApplyRandomMovementSettings();
	RandomMoveAnchorLocation = GetActorLocation();
	bHasEnteredCombatDistance = false;
	PickRandomMoveTarget();
}

void AEnemyFighterjet::UpdateTargetRotation(float DeltaTime)
{
	if (!bRotateTowardCombatTarget || !CombatTarget)
	{
		return;
	}

	const FVector DirectionToTarget = CombatTarget->GetActorLocation() - GetActorLocation();
	const FVector SafeDirection = DirectionToTarget.GetSafeNormal();
	if (SafeDirection.IsNearlyZero())
	{
		return;
	}

	// Enemy는 이동 제한이 없는 전투기이므로 Pitch/Yaw를 모두 사용해 플레이어 방향을 바라본다.
	const FRotator TargetRotation = SafeDirection.Rotation();
	const FRotator NewRotation = FMath::RInterpTo(GetActorRotation(), TargetRotation, DeltaTime, RotationInterpSpeed);
	SetActorRotation(NewRotation);
}

void AEnemyFighterjet::UpdateRandomMovement(float DeltaTime)
{
	if (!bUseRandomMovement || !FloatingPawnMovementComponent || !CanBeAttacked_Implementation())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (ApplyCombatDistanceCorrection())
	{
		return;
	}

	const float DistanceSquaredToTarget = FVector::DistSquared(GetActorLocation(), CurrentRandomMoveTarget);
	const bool bReachedTarget = DistanceSquaredToTarget <= FMath::Square(RandomMoveAcceptanceRadius);
	const bool bShouldRetargetByTime = World->GetTimeSeconds() >= NextRandomMoveTargetTime;
	if (!bHasRandomMoveTarget || bReachedTarget || bShouldRetargetByTime)
	{
		PickRandomMoveTarget();
	}

	const FVector MoveDirection = (CurrentRandomMoveTarget - GetActorLocation()).GetSafeNormal();
	if (!MoveDirection.IsNearlyZero())
	{
		// NavMesh를 쓰지 않고 월드 방향 입력을 직접 주기 때문에 X/Y/Z 축 제한 없이 비행 이동한다.
		AddMovementInput(MoveDirection, RandomMoveInputScale);
	}
}

bool AEnemyFighterjet::ApplyCombatDistanceCorrection()
{
	if (!bUseCombatDistanceCorrection || !CombatTarget)
	{
		return false;
	}

	const FVector ToTarget = CombatTarget->GetActorLocation() - GetActorLocation();
	const float DistanceToTarget = ToTarget.Size();
	if (DistanceToTarget <= KINDA_SMALL_NUMBER)
	{
		return false;
	}

	const float SafePreferredDistance = FMath::Max(PreferredCombatDistance, 0.0f);
	const float SafeReapproachDistance = FMath::Max(ReapproachCombatDistance, SafePreferredDistance);
	const FVector DirectionToTarget = ToTarget / DistanceToTarget;

	// 2000 안에 한 번 들어온 뒤에는 자유 비행을 유지한다.
	// 단, 플레이어와 5000 이상 벌어지면 다시 접근 모드로 되돌린다.
	if (bHasEnteredCombatDistance)
	{
		if (DistanceToTarget < SafeReapproachDistance)
		{
			return false;
		}

		bHasEnteredCombatDistance = false;
		bHasRandomMoveTarget = false;
	}

	if (DistanceToTarget > SafePreferredDistance)
	{
		bHasRandomMoveTarget = false;
		AddMovementInput(DirectionToTarget, RandomMoveInputScale);
		return true;
	}

	bHasEnteredCombatDistance = true;
	RandomMoveAnchorLocation = GetActorLocation();
	PickRandomMoveTarget();

	return false;
}

void AEnemyFighterjet::PickRandomMoveTarget()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float SafeRadius = FMath::Max(RandomMoveRadius, 0.0f);
	const float SafeVerticalRange = FMath::Max(RandomMoveVerticalRange, 0.0f);
	const float RandomYawRadians = FMath::DegreesToRadians(FMath::FRandRange(0.0f, 360.0f));
	const float RandomRadius = FMath::Sqrt(FMath::FRand()) * SafeRadius;
	const FVector HorizontalOffset(
		FMath::Cos(RandomYawRadians) * RandomRadius,
		FMath::Sin(RandomYawRadians) * RandomRadius,
		0.0f);
	const FVector VerticalOffset(0.0f, 0.0f, FMath::FRandRange(-SafeVerticalRange, SafeVerticalRange));
	const FVector AnchorLocation = bUseSpawnLocationAsRandomMoveAnchor ? RandomMoveAnchorLocation : GetActorLocation();

	CurrentRandomMoveTarget = AnchorLocation + HorizontalOffset + VerticalOffset;
	bHasRandomMoveTarget = true;

	const float MinInterval = FMath::Max(RandomMoveRetargetIntervalMin, 0.05f);
	const float MaxInterval = FMath::Max(RandomMoveRetargetIntervalMax, MinInterval);
	NextRandomMoveTargetTime = World->GetTimeSeconds() + FMath::FRandRange(MinInterval, MaxInterval);
}

void AEnemyFighterjet::ApplyRandomMovementSettings()
{
	if (!FloatingPawnMovementComponent)
	{
		return;
	}

	FloatingPawnMovementComponent->bConstrainToPlane = false;
	FloatingPawnMovementComponent->MaxSpeed = RandomMoveMaxSpeed;
	FloatingPawnMovementComponent->Acceleration = RandomMoveAcceleration;
	FloatingPawnMovementComponent->Deceleration = RandomMoveDeceleration;
}

void AEnemyFighterjet::HandleDeath(UBulletHellHealthComponent* DeadHealthComponent, AActor* Causer)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector DeathLocation = GetActorLocation();
	OnEnemyDestroyed.Broadcast(this, DeathLocation);


	// 점수 계산
	ABulletHellGamemode* Gamemode = Cast<ABulletHellGamemode>(World->GetAuthGameMode());
	Gamemode->IncreaseScore();
	Gamemode->OnScoreChanged.Broadcast(Gamemode->GetScore());

	UE_LOG(LogTemp, Warning, TEXT("%d"), Gamemode->GetScore());


	const auto ReturnThisToPool = [this, World]()
	{
		if (UBulletHellPoolSubsystem* PoolSubsystem = World->GetSubsystem<UBulletHellPoolSubsystem>())
		{
			PoolSubsystem->ReturnActorToPool(this);
			return;
		}

		Destroy();
	};

	if (!DeathVFX)
	{
		ReturnThisToPool();
		return;
	}

	// DeathVFX Niagara 에셋이 Looping 상태여도 죽은 자리에서 계속 반복되지 않도록
	// 지정 시간 이후 스폰된 Niagara 컴포넌트를 강제로 정리한다.
	UNiagaraComponent* SpawnedDeathVFX = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		World,
		DeathVFX,
		GetActorLocation(),
		GetActorRotation(),
		FVector(10.f, 10.f, 10.f)
	);
	if (!SpawnedDeathVFX || DeathVFXLifeTime <= 0.0f)
	{
		ReturnThisToPool();
		return;
	}

	SpawnedDeathVFX->SetAutoDestroy(true);

	FTimerHandle DestroyVFXTimerHandle;
	TWeakObjectPtr<UNiagaraComponent> WeakDeathVFX = SpawnedDeathVFX;
	World->GetTimerManager().SetTimer(
		DestroyVFXTimerHandle,
		FTimerDelegate::CreateLambda([WeakDeathVFX]()
		{
			if (WeakDeathVFX.IsValid())
			{
				WeakDeathVFX->DestroyComponent();
			}
		}),
		DeathVFXLifeTime,
		false
	);

	ReturnThisToPool();
}
