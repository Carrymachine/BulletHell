// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Entity/Weapon/WeaponBase.h"
#include "ProjectileWeapon.generated.h"

class AProjectileBase;
/**
 * 
 */
UCLASS(Blueprintable, BlueprintType)
class BULLETHELL_API UProjectileWeapon : public UWeaponBase
{
	GENERATED_BODY()

public:
	virtual bool CanFire(const FWeaponFireContext& Context) const override;
	virtual void Fire(const FWeaponFireContext& Context) override;

	UFUNCTION(BlueprintPure, Category = "Weapon|Projectile")
	int32 GetProjectileCount() const { return ProjectileCount; }

	UFUNCTION(BlueprintCallable, Category = "Weapon|Projectile")
	void SetProjectileCount(int32 NewProjectileCount);

	UFUNCTION(BlueprintCallable, Category = "Weapon|Projectile")
	bool AdvanceProjectileCount(const TArray<int32>& ProjectileCountSequence);

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TSubclassOf<AProjectileBase> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta=(ClampMin = "0.0"))
	float ProjectileDamage = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta=(ClampMin = "0.0"))
	float ProjectileSpeed = 4000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta=(ClampMin = "1"))
	int32 ProjectileCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta=(ClampMin = "0.0"))
	float SpreadAngle = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta=(ClampMin = "0.0"))
	float ProjectileLateralSpacing = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta=(ClampMin = "0.0"))
	float ProjectileSpawnForwardOffset = 80.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta=(ClampMin = "100.0"))
	float ProjectileAimConvergenceDistance = 1200.f;

private:
	void SpawnProjectile(const FWeaponFireContext& Context, const FVector& Direction, const FVector& SpawnOffset);
	FVector ResolveProjectileAimPoint(const FWeaponFireContext& Context) const;
	TArray<FVector> BuildFireDirection(const FVector& BaseDirection) const;
	FVector BuildProjectileSpawnOffset(const FWeaponFireContext& Context, int32 ProjectileIndex
	                                   , int32 ProjectileTotalCount) const;
};
