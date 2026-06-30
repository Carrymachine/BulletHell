// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BulletHellPoolSubsystem.generated.h"

class AActor;
class APawn;

USTRUCT(BlueprintType)
struct FBulletHellPoolPrewarmConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Pool")
	TSubclassOf<AActor> ActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Pool", meta = (ClampMin = "0"))
	int32 Count = 0;
};

USTRUCT()
struct FBulletHellActorPool
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<TObjectPtr<AActor>> IdleActors;

	UPROPERTY()
	TArray<TObjectPtr<AActor>> ActiveActors;

	UPROPERTY()
	int32 TotalCreated = 0;
};

UCLASS()
class BULLETHELL_API UBulletHellPoolSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Bullet Hell|Pool")
	void PrewarmPool(TSubclassOf<AActor> ActorClass, int32 Count);

	UFUNCTION(BlueprintCallable, Category = "Bullet Hell|Pool")
	void PrewarmPools(const TArray<FBulletHellPoolPrewarmConfig>& PrewarmConfigs);

	UFUNCTION(BlueprintCallable, Category = "Bullet Hell|Pool")
	AActor* AcquireActorFromPool(
		TSubclassOf<AActor> ActorClass,
		const FTransform& SpawnTransform,
		AActor* Owner,
		APawn* Instigator);

	UFUNCTION(BlueprintCallable, Category = "Bullet Hell|Pool")
	void ReturnActorToPool(AActor* Actor);

	UFUNCTION(BlueprintCallable, Category = "Bullet Hell|Pool")
	void GetActiveActorsOfClass(TSubclassOf<AActor> ActorClass, TArray<AActor*>& OutActors) const;

	UFUNCTION(BlueprintPure, Category = "Bullet Hell|Pool")
	int32 GetIdleActorCount(TSubclassOf<AActor> ActorClass) const;

	UFUNCTION(BlueprintPure, Category = "Bullet Hell|Pool")
	int32 GetActiveActorCount(TSubclassOf<AActor> ActorClass) const;

	UFUNCTION(BlueprintPure, Category = "Bullet Hell|Pool")
	int32 GetTotalCreatedCount(TSubclassOf<AActor> ActorClass) const;

private:
	UPROPERTY()
	TMap<TSubclassOf<AActor>, FBulletHellActorPool> ActorPools;

	void PrepareActorForPool(AActor* Actor);
	void PrepareActorForUse(AActor* Actor, const FTransform& SpawnTransform, AActor* Owner, APawn* Instigator);
	void RemoveInvalidActors(FBulletHellActorPool& Pool) const;
	bool IsActorAlreadyIdle(AActor* Actor) const;
};
