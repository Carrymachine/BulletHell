// Fill out your copyright notice in the Description page of Project Settings.

#include "Pooling/BulletHellPoolSubsystem.h"

#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "Pooling/BulletHellPoolable.h"
#include "Pooling/BulletHellPoolableComponent.h"

void UBulletHellPoolSubsystem::Deinitialize()
{
	ActorPools.Empty();

	Super::Deinitialize();
}

void UBulletHellPoolSubsystem::PrewarmPool(TSubclassOf<AActor> ActorClass, int32 Count)
{
	if (!ActorClass || Count <= 0 || !GetWorld())
	{
		return;
	}

	FBulletHellActorPool& Pool = ActorPools.FindOrAdd(ActorClass);

	for (int32 Index = 0; Index < Count; ++Index)
	{
		FTransform PooledTransform(FRotator::ZeroRotator, FVector::ZeroVector);
		AActor* Actor = GetWorld()->SpawnActorDeferred<AActor>(
			ActorClass,
			PooledTransform,
			nullptr,
			nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Actor)
		{
			continue;
		}

		APawn* Pawn = Cast<APawn>(Actor);
		const EAutoPossessAI OriginalAutoPossessAI = Pawn ? Pawn->AutoPossessAI : EAutoPossessAI::Disabled;
		if (Pawn)
		{
			Pawn->AutoPossessAI = EAutoPossessAI::Disabled;
		}

		PrepareActorForPool(Actor);
		Actor->FinishSpawning(PooledTransform);
		if (Pawn)
		{
			Pawn->AutoPossessAI = OriginalAutoPossessAI;
		}

		PrepareActorForPool(Actor);
		Pool.IdleActors.Add(Actor);
		++Pool.TotalCreated;
	}
}

void UBulletHellPoolSubsystem::PrewarmPools(const TArray<FBulletHellPoolPrewarmConfig>& PrewarmConfigs)
{
	for (const FBulletHellPoolPrewarmConfig& PrewarmConfig : PrewarmConfigs)
	{
		PrewarmPool(PrewarmConfig.ActorClass, PrewarmConfig.Count);
	}
}

AActor* UBulletHellPoolSubsystem::AcquireActorFromPool(
	TSubclassOf<AActor> ActorClass,
	const FTransform& SpawnTransform,
	AActor* Owner,
	APawn* Instigator)
{
	if (!ActorClass || !GetWorld())
	{
		return nullptr;
	}

	FBulletHellActorPool& Pool = ActorPools.FindOrAdd(ActorClass);
	RemoveInvalidActors(Pool);

	AActor* Actor = nullptr;
	while (Pool.IdleActors.Num() > 0)
	{
		Actor = Pool.IdleActors.Pop(EAllowShrinking::No);
		if (IsValid(Actor))
		{
			break;
		}

		Actor = nullptr;
	}

	if (!Actor)
	{
		Actor = GetWorld()->SpawnActorDeferred<AActor>(
			ActorClass,
			SpawnTransform,
			Owner,
			Instigator,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Actor)
		{
			APawn* Pawn = Cast<APawn>(Actor);
			const EAutoPossessAI OriginalAutoPossessAI = Pawn ? Pawn->AutoPossessAI : EAutoPossessAI::Disabled;
			if (Pawn)
			{
				Pawn->AutoPossessAI = EAutoPossessAI::Disabled;
			}

			Actor->FinishSpawning(SpawnTransform);
			if (Pawn)
			{
				Pawn->AutoPossessAI = OriginalAutoPossessAI;
			}

			++Pool.TotalCreated;
		}
	}

	if (!Actor)
	{
		return nullptr;
	}

	PrepareActorForUse(Actor, SpawnTransform, Owner, Instigator);
	Pool.ActiveActors.AddUnique(Actor);

	return Actor;
}

void UBulletHellPoolSubsystem::ReturnActorToPool(AActor* Actor)
{
	if (!IsValid(Actor) || IsActorAlreadyIdle(Actor))
	{
		return;
	}

	for (TPair<TSubclassOf<AActor>, FBulletHellActorPool>& PoolPair : ActorPools)
	{
		PoolPair.Value.ActiveActors.Remove(Actor);
	}

	PrepareActorForPool(Actor);

	FBulletHellActorPool& Pool = ActorPools.FindOrAdd(Actor->GetClass());
	Pool.IdleActors.AddUnique(Actor);
}

void UBulletHellPoolSubsystem::GetActiveActorsOfClass(TSubclassOf<AActor> ActorClass, TArray<AActor*>& OutActors) const
{
	OutActors.Reset();
	if (!ActorClass)
	{
		return;
	}

	for (const TPair<TSubclassOf<AActor>, FBulletHellActorPool>& PoolPair : ActorPools)
	{
		for (AActor* Actor : PoolPair.Value.ActiveActors)
		{
			if (IsValid(Actor) && Actor->IsA(ActorClass))
			{
				OutActors.Add(Actor);
			}
		}
	}
}

int32 UBulletHellPoolSubsystem::GetIdleActorCount(TSubclassOf<AActor> ActorClass) const
{
	const FBulletHellActorPool* Pool = ActorPools.Find(ActorClass);
	return Pool ? Pool->IdleActors.Num() : 0;
}

int32 UBulletHellPoolSubsystem::GetActiveActorCount(TSubclassOf<AActor> ActorClass) const
{
	if (!ActorClass)
	{
		return 0;
	}

	int32 ActiveCount = 0;
	for (const TPair<TSubclassOf<AActor>, FBulletHellActorPool>& PoolPair : ActorPools)
	{
		for (AActor* Actor : PoolPair.Value.ActiveActors)
		{
			if (IsValid(Actor) && Actor->IsA(ActorClass))
			{
				++ActiveCount;
			}
		}
	}

	return ActiveCount;
}

int32 UBulletHellPoolSubsystem::GetTotalCreatedCount(TSubclassOf<AActor> ActorClass) const
{
	const FBulletHellActorPool* Pool = ActorPools.Find(ActorClass);
	return Pool ? Pool->TotalCreated : 0;
}

void UBulletHellPoolSubsystem::PrepareActorForPool(AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return;
	}

	// 풀로 돌아가는 액터는 월드에 남아 있으므로 수명/충돌/틱을 모두 끊고,
	// 액터별 초기화 훅에서 발사체 속도나 Enemy 공격 상태 같은 잔여 상태를 정리한다.
	Actor->SetLifeSpan(0.0f);

	if (IBulletHellPoolable* Poolable = Cast<IBulletHellPoolable>(Actor))
	{
		Poolable->HandleReturnToPool();
	}

	if (UBulletHellPoolableComponent* PoolableComponent = Actor->FindComponentByClass<UBulletHellPoolableComponent>())
	{
		PoolableComponent->SetInPool(true);
	}

	Actor->SetActorHiddenInGame(true);
	Actor->SetActorEnableCollision(false);
	Actor->SetActorTickEnabled(false);
}

void UBulletHellPoolSubsystem::PrepareActorForUse(
	AActor* Actor,
	const FTransform& SpawnTransform,
	AActor* Owner,
	APawn* Instigator)
{
	if (!IsValid(Actor))
	{
		return;
	}

	Actor->SetOwner(Owner);
	Actor->SetInstigator(Instigator);
	Actor->SetLifeSpan(0.0f);
	Actor->SetActorTransform(SpawnTransform, false, nullptr, ETeleportType::TeleportPhysics);
	Actor->SetActorHiddenInGame(false);
	Actor->SetActorEnableCollision(true);
	Actor->SetActorTickEnabled(true);

	if (UBulletHellPoolableComponent* PoolableComponent = Actor->FindComponentByClass<UBulletHellPoolableComponent>())
	{
		PoolableComponent->SetInPool(false);
	}

	if (IBulletHellPoolable* Poolable = Cast<IBulletHellPoolable>(Actor))
	{
		Poolable->HandleAcquireFromPool();
	}
}

void UBulletHellPoolSubsystem::RemoveInvalidActors(FBulletHellActorPool& Pool) const
{
	Pool.IdleActors.RemoveAll([](const TObjectPtr<AActor>& Actor)
	{
		return !IsValid(Actor);
	});

	Pool.ActiveActors.RemoveAll([](const TObjectPtr<AActor>& Actor)
	{
		return !IsValid(Actor);
	});
}

bool UBulletHellPoolSubsystem::IsActorAlreadyIdle(AActor* Actor) const
{
	if (!IsValid(Actor))
	{
		return true;
	}

	for (const TPair<TSubclassOf<AActor>, FBulletHellActorPool>& PoolPair : ActorPools)
	{
		if (PoolPair.Value.IdleActors.Contains(Actor))
		{
			return true;
		}
	}

	return false;
}
