// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Entity/Interface/Attacker.h"
#include "EnemyAttackComponent.generated.h"

class AEnemyFighterjet;
class AProjectileBase;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class BULLETHELL_API UEnemyAttackComponent : public UActorComponent, public IAttacker
{
	GENERATED_BODY()

public:
	UEnemyAttackComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType
	                           , FActorComponentTickFunction* ThisTickFunction) override;

	virtual bool CanAttack_Implementation() const override;
	virtual void StartAttack_Implementation() override;
	virtual void StopAttack_Implementation() override;
	virtual float GetAttackCoolDown_Implementation() const override;

	UFUNCTION(BlueprintCallable, Category = "Enemy|Combat")
	void FireOnce();

	UFUNCTION(BlueprintCallable, Category = "Enemy|Combat")
	void SetCombatTarget(AActor* NewTarget);

	UFUNCTION(BlueprintCallable, Category = "Enemy|Combat")
	void ConfigureProjectileAttack(
		TSubclassOf<AProjectileBase> NewProjectileClass,
		float NewProjectileDamage,
		float NewProjectileSpeed,
		float NewFireInterval);

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat")
	TSubclassOf<AProjectileBase> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0"))
	float ProjectileDamage = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0"))
	float ProjectileSpeed = 3500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.01"))
	float FireInterval = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0"))
	float ProjectileSpawnForwardOffset = 80.0f;

private:
	UPROPERTY(Transient)
	TObjectPtr<AEnemyFighterjet> OwnerEnemy;

	UPROPERTY(Transient)
	TObjectPtr<AActor> CombatTarget;

	UPROPERTY(Transient)
	bool bIsAttacking = false;

	UPROPERTY(Transient)
	float LastFireTime = -BIG_NUMBER;

	FVector ResolveFireDirection() const;
};
