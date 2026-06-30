// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BulletHellHealthComponent.generated.h"

class AController;
class UDamageType;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FBulletHellHealthChangedSignature, UBulletHellHealthComponent*
                                              , HealthComponent, float, CurrentHealth, float, Delta, AActor*, Causer);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FBulletHellDeathSignature, UBulletHellHealthComponent*, HealthComponent
                                             , AActor*, Causer);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class BULLETHELL_API UBulletHellHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBulletHellHealthComponent();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "Bullet Hell|Health")
	bool ApplyHealthChange(float Delta, AActor* Causer);

	UFUNCTION(BlueprintCallable, Category = "Bullet Hell|Health")
	bool ApplyDamage(float DamageAmount, AActor* DamageCauser);

	UFUNCTION(BlueprintCallable, Category = "Bullet Hell|Health")
	bool Heal(float HealAmount, AActor* HealCauser);

	UFUNCTION(BlueprintCallable, Category = "Bullet Hell|Health")
	void SetMaxHealth(float NewMaxHealth, bool bResetCurrentHealth = true);

	UFUNCTION(BlueprintCallable, Category = "Bullet Hell|Health")
	void SetDestroyOwnerOnDeath(bool bNewDestroyOwnerOnDeath);

	UFUNCTION(BlueprintPure, Category = "Bullet Hell|Health")
	float GetCurrentHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintPure, Category = "Bullet Hell|Health")
	float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "Bullet Hell|Health")
	float GetHealthNormalized() const;

	UFUNCTION(BlueprintPure, Category = "Bullet Hell|Health")
	bool IsDead() const { return bIsDead; }

	UFUNCTION(BlueprintPure, Category = "Bullet Hell|Health")
	bool IsAlive() const { return !bIsDead && CurrentHealth > 0.0f; }

	UPROPERTY(BlueprintAssignable, Category = "Bullet Hell|Health")
	FBulletHellHealthChangedSignature OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "Bullet Hell|Health")
	FBulletHellDeathSignature OnDeath;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Health", meta = (ClampMin = "1.0"))
	float MaxHealth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Health")
	bool bDestroyOwnerOnDeath = true;

private:
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Bullet Hell|Health"
		, meta = (AllowPrivateAccess = "true"))
	float CurrentHealth = 0.0f;

	UPROPERTY(Transient)
	bool bIsDead = false;

	UFUNCTION()
	void HandleOwnerTakeAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType
	                              , AController* InstigatedBy, AActor* DamageCauser);
};
