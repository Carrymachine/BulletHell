// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BulletHellWaveDataAsset.generated.h"

class AEnemyFighterjet;
class ABulletHellItemActor;
class AProjectileBase;

USTRUCT(BlueprintType)
struct FBulletHellItemDropSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	TSubclassOf<ABulletHellItemActor> ItemClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "0.0"))
	float SpawnWeight = 1.0f;
};

USTRUCT(BlueprintType)
struct FBulletHellEnemySpawnSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy")
	TSubclassOf<AEnemyFighterjet> EnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "0.0"))
	float SpawnWeight = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "1"))
	int32 CountPerSpawn = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Stats", meta = (ClampMin = "1.0"))
	float MaxHealth = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Attack")
	TSubclassOf<AProjectileBase> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Attack", meta = (ClampMin = "0.0"))
	float ProjectileDamage = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Attack", meta = (ClampMin = "0.0"))
	float ProjectileSpeed = 3500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Attack", meta = (ClampMin = "0.01"))
	float FireInterval = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0"))
	float RandomMoveMaxSpeed = 900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0"))
	float RandomMoveAcceleration = 3000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0"))
	float RandomMoveDeceleration = 3000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0"))
	float PreferredCombatDistance = 2000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0"))
	float CombatDistanceTolerance = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0"))
	float ReapproachCombatDistance = 5000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0"))
	float RandomMoveRadius = 1500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0"))
	float RandomMoveVerticalRange = 700.0f;
};

USTRUCT(BlueprintType)
struct FBulletHellWaveDefinition
{
	GENERATED_BODY()

	FBulletHellWaveDefinition();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave")
	FName WaveName = TEXT("Wave");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave", meta = (ClampMin = "1"))
	int32 TotalSpawnCount = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave", meta = (ClampMin = "0.05"))
	float SpawnInterval = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave", meta = (ClampMin = "0.0"))
	float InitialDelay = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave", meta = (ClampMin = "0.0"))
	float DelayAfterWave = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave")
	bool bWaitForEnemiesDestroyed = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave", meta = (TitleProperty = "DisplayName"))
	TArray<FBulletHellEnemySpawnSpec> EnemySpecs;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave|Item", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ItemDropChance = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave|Item", meta = (TitleProperty = "DisplayName"))
	TArray<FBulletHellItemDropSpec> ItemDropSpecs;
};

UCLASS(BlueprintType)
class BULLETHELL_API UBulletHellWaveDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual void PostInitProperties() override;
	virtual void PostLoad() override;

	static constexpr int32 MaxWaveCount = 3;

	UFUNCTION(BlueprintPure, Category = "Bullet Hell|Wave")
	int32 GetRuntimeWaveCount() const;

	UFUNCTION(BlueprintPure, Category = "Bullet Hell|Wave")
	bool GetWaveDefinition(int32 WaveIndex, FBulletHellWaveDefinition& OutWaveDefinition) const;

	UFUNCTION(BlueprintCallable, Category = "Bullet Hell|Wave")
	void EnsureDefaultItemDropSettings();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Wave"
		, meta = (TitleProperty = "WaveName", ClampMax = "3"))
	TArray<FBulletHellWaveDefinition> Waves;

private:
	void ApplyDefaultItemDropSettings();
};
