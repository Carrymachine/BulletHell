// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Pooling/BulletHellPoolSubsystem.h"
#include "EnemySpawner.generated.h"

class AEnemyFighterjet;
class ABulletHellItemActor;
class UBulletHellWaveDataAsset;
struct FBulletHellEnemySpawnSpec;
struct FBulletHellItemDropSpec;
struct FBulletHellWaveDefinition;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBulletHellWaveChangedSignature, int32, WaveIndex);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FBulletHellAllWavesCompletedSignature);

UCLASS()
class BULLETHELL_API AEnemySpawner : public AActor
{
	GENERATED_BODY()

public:
	AEnemySpawner();

	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Enemy Spawner")
	void StartSpawning();

	UFUNCTION(BlueprintCallable, Category = "Enemy Spawner")
	void StopSpawning();

	UFUNCTION(BlueprintCallable, Category = "Enemy Spawner")
	void SetWaveData(UBulletHellWaveDataAsset* NewWaveData);

	UFUNCTION(BlueprintPure, Category = "Enemy Spawner|Wave")
	int32 GetCurrentWaveNumber() const;

	UPROPERTY(BlueprintAssignable, Category = "Enemy Spawner|Wave")
	FBulletHellWaveChangedSignature OnWaveStarted;

	UPROPERTY(BlueprintAssignable, Category = "Enemy Spawner|Wave")
	FBulletHellWaveChangedSignature OnWaveCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Enemy Spawner|Wave")
	FBulletHellAllWavesCompletedSignature OnAllWavesCompleted;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Wave")
	TObjectPtr<UBulletHellWaveDataAsset> WaveData;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Wave")
	bool bAutoStart = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Spawn", meta = (ClampMin = "0.0"))
	float MinSpawnDistanceFromPlayer = 2500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Spawn", meta = (ClampMin = "0.0"))
	float MaxSpawnDistanceFromPlayer = 8000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Spawn")
	bool bUseSphericalSpawnArea = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Spawn", meta = (ClampMin = "1"))
	int32 MaxSpawnLocationAttempts = 12;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Pool")
	bool bPrewarmWavePoolsOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Pool", meta = (ClampMin = "0"))
	int32 PrewarmCountPerEnemyClass = 8;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Pool", meta = (ClampMin = "0"))
	int32 PrewarmCountPerProjectileClass = 32;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Pool", meta = (ClampMin = "0"))
	int32 PrewarmCountPerItemClass = 8;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy Spawner|Pool")
	TArray<FBulletHellPoolPrewarmConfig> AdditionalPrewarmPools;

private:
	UPROPERTY(Transient)
	TObjectPtr<APawn> CachedPlayerPawn;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AEnemyFighterjet>> ActiveWaveEnemies;

	UPROPERTY(Transient)
	bool bIsSpawning = false;

	UPROPERTY(Transient)
	bool bWaitingForNextWave = false;

	UPROPERTY(Transient)
	int32 CurrentWaveIndex = INDEX_NONE;

	UPROPERTY(Transient)
	int32 SpawnedCountInCurrentWave = 0;

	UPROPERTY(Transient)
	float CurrentWaveElapsedTime = 0.0f;

	UPROPERTY(Transient)
	float TimeSinceLastSpawn = 0.0f;

	UPROPERTY(Transient)
	float NextWaveStartTime = 0.0f;

	void CachePlayerPawn();
	void PrewarmPools();
	void UpdateSpawning(float DeltaTime);
	void StartWave(int32 NewWaveIndex);
	void CompleteCurrentWave();
	void CleanupInvalidEnemies();

	const FBulletHellWaveDefinition* GetCurrentWaveDefinition() const;
	const FBulletHellEnemySpawnSpec* SelectEnemySpawnSpec(const FBulletHellWaveDefinition& WaveDefinition) const;

	bool CanCompleteWave(const FBulletHellWaveDefinition& WaveDefinition) const;
	bool SpawnEnemyBatch(const FBulletHellWaveDefinition& WaveDefinition);
	bool SpawnEnemyFromSpec(const FBulletHellEnemySpawnSpec& SpawnSpec);
	bool FindSpawnLocation(FVector& OutSpawnLocation) const;
	const FBulletHellItemDropSpec* SelectItemDropSpec(const FBulletHellWaveDefinition& WaveDefinition) const;
	bool TrySpawnItemDrop(const FVector& SpawnLocation);
	ABulletHellItemActor* SpawnItemDrop(TSubclassOf<ABulletHellItemActor> ItemClass, const FVector& SpawnLocation);

	UFUNCTION()
	void HandleEnemyDestroyed(AEnemyFighterjet* Enemy, FVector DeathLocation);
};
