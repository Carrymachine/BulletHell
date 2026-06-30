// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Entity/Interface/Attackable.h"
#include "GameFramework/Pawn.h"
#include "PlayerFighterjet.generated.h"

class UCapsuleComponent;
class UCameraComponent;
class UBulletHellHealthComponent;
class UBulletHellInventoryComponent;
class UFighterjetAimComponent;
class UFighterjetAttackComponent;
class UFighterjetMovementComponent;
class UInputAction;
class UInputMappingContext;
class USceneComponent;
class USphereComponent;
class USpringArmComponent;
class UStaticMeshComponent;
struct FInputActionValue;

UCLASS()
class BULLETHELL_API APlayerFighterjet : public APawn, public IAttackable
{
	GENERATED_BODY()

public:
	// Sets default values for this pawn's properties
	APlayerFighterjet();

	virtual UPawnMovementComponent* GetMovementComponent() const override;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	virtual void ReceiveAttack_Implementation(float Damage, AActor* DamageInstigator, AActor* DamageCauser) override;
	virtual void IsAlive_Implementation() const override;
	virtual bool CanBeAttacked_Implementation() const override;

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Movement")
	void SetMoveInput(FVector2D MoveInput);

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Movement")
	void SetSteeringInput(float Value);

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Aim")
	void SetLookInput(FVector2D Value);

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Movement")
	void SetFlightPitch(float Pitch);

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Movement")
	void SetFlightRotation(FRotator Rotation);

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Movement")
	void SetFlightControlInput(FVector2D Value);

	UFUNCTION(BlueprintPure, Category = "Fighterjet|Aim")
	FVector2D GetLookInput() const { return LookInput; }

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Aim")
	void SetAimFromViewRay(const FVector& RayOrigin, const FVector& RayDirection);

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Combat")
	void StartAttack();

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Combat")
	void StopAttack();

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Combat")
	bool DealDamage(AActor* TargetActor, float DamageAmount);

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Item")
	bool ApplyProjectilePowerup(const TArray<int32>& ProjectileCountSequence);

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Shield")
	bool ActivateShield(int32 HitCount);

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Shield")
	bool ConsumeShieldHit(AActor* DamageCauser);

	UFUNCTION(BlueprintPure, Category = "Fighterjet|Shield")
	int32 GetShieldHitsRemaining() const { return ShieldHitsRemaining; }

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Movement")
	void MoveHorizontal(float Value);

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Movement")
	void MoveVertical(float Value);

	UFighterjetMovementComponent* GetFighterjetMovementComponent() const { return FighterjetMovementComponent; }
	UFighterjetAimComponent* GetFighterjetAimComponent() const { return FighterjetAimComponent; }
	UFighterjetAttackComponent* GetFighterjetAttackComponent() const { return FighterjetAttackComponent; }

	UFUNCTION(BlueprintPure, Category = "Fighterjet|Combat")
	UBulletHellHealthComponent* GetHealthComponent() const { return HealthComponent; }

	UFUNCTION(BlueprintPure, Category = "Fighterjet|Inventory")
	UBulletHellInventoryComponent* GetInventoryComponent() const { return InventoryComponent; }

	UCameraComponent* GetCameraComponent() const { return CameraComponent; }
	USceneComponent* GetMuzzleComponent() const { return MuzzleComponent; }

	void SetAimSideAlpha(float Value) { AimSideAlpha = FMath::Clamp(Value, -1.f, 1.f); }
	float GetAimSideAlpha() const { return AimSideAlpha; }
	void SetAimPitchAlpha(float Value) { AimPitchAlpha = FMath::Clamp(Value, -1.f, 1.f); }
	float GetAimPitchAlpha() const { return AimPitchAlpha; }

private:
	void UpdateVisualBankAndCamera(float DeltaTime);
	void HandleLookInput(const FInputActionValue& Value);
	void ClearLookInput(const FInputActionValue& Value);
	void HandleFireStarted(const FInputActionValue& Value);
	void HandleFireCompleted(const FInputActionValue& Value);
	void UpdateShieldCollisionState();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighterjet|Components"
		, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCapsuleComponent> CollisionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighterjet|Components"
		, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> VisualMeshComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighterjet|Components"
		, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> MuzzleComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighterjet|Components"
		, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USphereComponent> ShieldCollisionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighterjet|Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpringArmComponent> SpringArmComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighterjet|Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> CameraComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighterjet|Components"
		, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UFighterjetMovementComponent> FighterjetMovementComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighterjet|Components"
		, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UFighterjetAimComponent> FighterjetAimComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighterjet|Components"
		, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UFighterjetAttackComponent> FighterjetAttackComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighterjet|Components"
		, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBulletHellHealthComponent> HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighterjet|Components"
		, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBulletHellInventoryComponent> InventoryComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Fighterjet|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputMappingContext> FighterjetInputMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Fighterjet|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> SteerInputAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Fighterjet|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> LookInputAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Fighterjet|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> FireInputAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Fighterjet|Input", meta = (AllowPrivateAccess = "true"))
	int32 InputMappingPriority = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fighterjet|Visual Bank"
		, meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float MaxBankRoll = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fighterjet|Visual Bank"
		, meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float MaxBankYawDelta = 35.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fighterjet|Visual Bank"
		, meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float BankInterpSpeed = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fighterjet|Camera"
		, meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float CameraArmLength = 850.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fighterjet|Camera", meta = (AllowPrivateAccess = "true"))
	FVector BaseCameraSocketOffset = FVector(0.0f, 0.0f, 210.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fighterjet|Camera", meta = (AllowPrivateAccess = "true"))
	FRotator BaseCameraRelativeRotation = FRotator(-12.0f, 0.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fighterjet|Camera"
		, meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float AimSideCameraOffset = 260.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fighterjet|Camera"
		, meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float CameraOffsetInterpSpeed = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fighterjet|Camera"
		, meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float CameraLagSpeed = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fighterjet|Camera"
		, meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float CameraRotationLagSpeed = 14.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fighterjet|Camera"
		, meta = (AllowPrivateAccess = "true", ClampMin = "5.0", ClampMax = "170.0"))
	float CameraFOV = 80.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fighterjet|Camera", meta = (AllowPrivateAccess = "true"))
	bool bCameraInheritsRoll = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fighterjet|Camera", meta = (AllowPrivateAccess = "true"))
	bool bCameraUsesPawnControlRotation = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fighterjet|Camera", meta = (AllowPrivateAccess = "true"))
	bool bCameraInheritsPitch = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fighterjet|Camera", meta = (AllowPrivateAccess = "true"))
	bool bCameraInheritsYaw = true;

	UPROPERTY(Transient)
	float AimSideAlpha = 0.f;

	UPROPERTY(Transient)
	float AimPitchAlpha = 0.f;

	UPROPERTY(Transient)
	FVector2D LookInput = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fighterjet|Shield"
		, meta = (AllowPrivateAccess = "true", ClampMin = "1"))
	int32 MaxShieldHits = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fighterjet|Shield"
		, meta = (AllowPrivateAccess = "true", ClampMin = "1.0"))
	float ShieldRadius = 260.0f;

	UPROPERTY(Transient)
	int32 ShieldHitsRemaining = 0;
};
