// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "WeaponBase.generated.h"

USTRUCT(BlueprintType)
struct FWeaponFireContext
{
	GENERATED_BODY()
	
	UPROPERTY()
	TObjectPtr<AActor> OwnerActor;
	
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<APawn> InstigatorPawn;
	
	UPROPERTY(BlueprintReadOnly)
	FVector MuzzleLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly)
	FVector MuzzleDirection = FVector::ForwardVector;

	UPROPERTY(BlueprintReadOnly)
	FVector MuzzleRightDirection = FVector::RightVector;
	
	UPROPERTY(BlueprintReadOnly)
	FVector AimDirection = FVector::ForwardVector;
	
	UPROPERTY(BlueprintReadOnly)
	FVector AimWorldLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly)
	FVector AimRayOrigin = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly)
	FVector AimRayDirection = FVector::ForwardVector;
	
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UWorld> World;
};

/**
 * 
 */
UCLASS()
class BULLETHELL_API UWeaponBase : public UObject
{
	GENERATED_BODY()
	
public:
	virtual void Initialize(UActorComponent* InOwnerComponent);
	virtual bool CanFire(const FWeaponFireContext& Context) const;
	virtual void Fire(const FWeaponFireContext& Context);
	virtual float GetFireInterval() const;
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon")
	float FireInterval = 0.12f;
	
	UPROPERTY(Transient)
	TObjectPtr<UActorComponent> OwnerComponent;
	
	UPROPERTY(Transient)
	float LastFireTime = -BIG_NUMBER;
};
