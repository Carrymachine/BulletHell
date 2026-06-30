// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Entity/Interface/Attackable.h"
#include "GameFramework/Pawn.h"
#include "Pooling/BulletHellPoolable.h"
#include "EnemyFighterjet.generated.h"

class UNiagaraSystem;
class AEnemyFighterjet;
class UBulletHellHealthComponent;
class UEnemyAttackComponent;
class UBulletHellPoolableComponent;
class UFloatingPawnMovement;
class USceneComponent;
class USphereComponent;
class UStaticMeshComponent;
struct FBulletHellEnemySpawnSpec;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FEnemyFighterjetDestroyedSignature,
	AEnemyFighterjet*, Enemy,
	FVector, DeathLocation);

UCLASS()
class BULLETHELL_API AEnemyFighterjet : public APawn, public IAttackable, public IBulletHellPoolable
{
	GENERATED_BODY()

public:
	AEnemyFighterjet();

	virtual UPawnMovementComponent* GetMovementComponent() const override;
	virtual void Tick(float DeltaTime) override;

	virtual void ReceiveAttack_Implementation(float Damage, AActor* DamageInstigator, AActor* DamageCauser) override;
	virtual void IsAlive_Implementation() const override;
	virtual bool CanBeAttacked_Implementation() const override;
	virtual void HandleAcquireFromPool() override;
	virtual void HandleReturnToPool() override;

	UFUNCTION(BlueprintCallable, Category = "Enemy|Combat")
	void StartAttack();

	UFUNCTION(BlueprintCallable, Category = "Enemy|Combat")
	void StopAttack();

	UFUNCTION(BlueprintCallable, Category = "Enemy|Combat")
	void SetCombatTarget(AActor* NewTarget);

	UFUNCTION(BlueprintPure, Category = "Enemy|Combat")
	AActor* GetCombatTarget() const { return CombatTarget; }

	UFUNCTION(BlueprintPure, Category = "Enemy|Pool")
	bool IsPooled() const;

	UFUNCTION(BlueprintPure, Category = "Enemy|Combat")
	FVector GetMuzzleLocation() const;

	UFUNCTION(BlueprintPure, Category = "Enemy|Components")
	UBulletHellHealthComponent* GetHealthComponent() const { return HealthComponent; }

	UFUNCTION(BlueprintPure, Category = "Enemy|Components")
	UEnemyAttackComponent* GetEnemyAttackComponent() const { return EnemyAttackComponent; }

	UFUNCTION(BlueprintCallable, Category = "Enemy|Spawn")
	void InitializeFromSpawnSpec(const FBulletHellEnemySpawnSpec& SpawnSpec);

	UFUNCTION()
	void HandleDeath(UBulletHellHealthComponent* DeadHealthComponent, AActor* Causer);

	UPROPERTY(BlueprintAssignable, Category = "Enemy|Death")
	FEnemyFighterjetDestroyedSignature OnEnemyDestroyed;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "1.0"))
	float EnemyMaxHealth = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat")
	bool bRotateTowardCombatTarget = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat", meta = (ClampMin = "0.0"))
	float RotationInterpSpeed = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement")
	bool bUseRandomMovement = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement")
	bool bUseCombatDistanceCorrection = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0"))
	float PreferredCombatDistance = 2000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0"))
	float CombatDistanceTolerance = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0"))
	float ReapproachCombatDistance = 5000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement")
	bool bUseSpawnLocationAsRandomMoveAnchor = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0"))
	float RandomMoveRadius = 1500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0"))
	float RandomMoveVerticalRange = 700.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "1.0"))
	float RandomMoveAcceptanceRadius = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.05"))
	float RandomMoveRetargetIntervalMin = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.05"))
	float RandomMoveRetargetIntervalMax = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0"))
	float RandomMoveInputScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0"))
	float RandomMoveMaxSpeed = 900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0"))
	float RandomMoveAcceleration = 3000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Movement", meta = (ClampMin = "0.0"))
	float RandomMoveDeceleration = 3000.0f;

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USphereComponent> CollisionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> VisualMeshComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> MuzzleComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UFloatingPawnMovement> FloatingPawnMovementComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBulletHellHealthComponent> HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UEnemyAttackComponent> EnemyAttackComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBulletHellPoolableComponent> PoolableComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Enemy|FX", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UNiagaraSystem> DeathVFX;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|FX", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float DeathVFXLifeTime = 2.0f;

	UPROPERTY(Transient)
	TObjectPtr<AActor> CombatTarget;

	UPROPERTY(Transient)
	FVector RandomMoveAnchorLocation = FVector::ZeroVector;

	UPROPERTY(Transient)
	FVector CurrentRandomMoveTarget = FVector::ZeroVector;

	UPROPERTY(Transient)
	bool bHasRandomMoveTarget = false;

	UPROPERTY(Transient)
	bool bHasEnteredCombatDistance = false;

	UPROPERTY(Transient)
	float NextRandomMoveTargetTime = 0.0f;

	void UpdateTargetRotation(float DeltaTime);
	void UpdateRandomMovement(float DeltaTime);
	bool ApplyCombatDistanceCorrection();
	void PickRandomMoveTarget();
	void ApplyRandomMovementSettings();
};
