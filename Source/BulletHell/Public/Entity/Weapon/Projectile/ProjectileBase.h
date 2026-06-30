// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Pooling/BulletHellPoolable.h"
#include "TimerManager.h"
#include "ProjectileBase.generated.h"

class UNiagaraSystem;
class UBulletHellPoolableComponent;
class UProjectileMovementComponent;
class USphereComponent;

UCLASS()
class BULLETHELL_API AProjectileBase : public AActor, public IBulletHellPoolable
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AProjectileBase();
	virtual void HandleAcquireFromPool() override;
	virtual void HandleReturnToPool() override;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Projectile|Components")
	TObjectPtr<USphereComponent> CollisionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Projectile|Components")
	TObjectPtr<UStaticMeshComponent> VisualMeshComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Projectile|Components")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovementComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Projectile|Components")
	TObjectPtr<UBulletHellPoolableComponent> PoolableComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Projectile", meta=(ClampMin = "0.0"))
	float Damage = 1.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Projectile", meta=(ClampMin = "0.0"))
	float Speed = 4000.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Projectile", meta=(ClampMin = "0.1"))
	float LifeSeconds = 3.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Projectile")
	bool bDestoryOnHit = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile|HitVFX")
	TObjectPtr<UNiagaraSystem> HitVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Projectile|HitVFX")
	float HitVFXLifetime = 2.f;

	UFUNCTION()
	void HitVFXFunction(FVector HitLocation, FRotator HitRotation);

	void StartLifeTimer();
	void ReturnToPoolOrDestroy();

	UFUNCTION()
	virtual void OnProjectileHit(
		UPrimitiveComponent* HitComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		FVector NormalImpulse,
		const FHitResult& Hit
	);

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category="Projectile")
	virtual void InitializeProjectile(
		AActor* InOwnerActor,
		APawn* InInstigatorPawn,
		FVector Direction,
		float InDamage,
		float InSpeed
	);

private:
	UPROPERTY(Transient)
	FTimerHandle LifeTimerHandle;

	UPROPERTY(Transient)
	bool bIsReturningToPool = false;

	UPROPERTY(Transient)
	bool bIsProjectileInitialized = false;

	void DeactivateProjectileForPool();
	void ActivateProjectileForFire(const FVector& FireDirection);
};
