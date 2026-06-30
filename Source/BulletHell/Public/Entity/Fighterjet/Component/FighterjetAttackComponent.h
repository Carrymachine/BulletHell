// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Entity/Interface/Attacker.h"
#include "FighterjetAttackComponent.generated.h"


struct FWeaponFireContext;
class UWeaponBase;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class BULLETHELL_API UFighterjetAttackComponent : public UActorComponent, public IAttacker
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UFighterjetAttackComponent();

	virtual bool CanAttack_Implementation() const override;
	virtual void StartAttack_Implementation() override;
	virtual void StopAttack_Implementation() override;
	virtual float GetAttackCoolDown_Implementation() const override;

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Combat")
	void FireOnce();

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Combat")
	void EquipWeapon(TSubclassOf<UWeaponBase> NewWeaponClass);

	UFUNCTION(BlueprintPure, Category = "Fighterjet|Combat")

	UWeaponBase* GetCurrentWeapon() const { return CurrentWeapon; }

protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Fighterjet|Combat")
	TSubclassOf<UWeaponBase> DefaultWeaponClass;

public:
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType
	                           , FActorComponentTickFunction* ThisTickFunction) override;

private:
	FWeaponFireContext BuildFireContext() const;
	UPROPERTY(Transient)
	TObjectPtr<UWeaponBase> CurrentWeapon;

	UPROPERTY(Transient)
	bool bIsAttacking = false;
};
