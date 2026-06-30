#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PawnMovementComponent.h"
#include "FighterjetMovementComponent.generated.h"

UCLASS(ClassGroup = Movement, meta = (BlueprintSpawnableComponent))
class BULLETHELL_API UFighterjetMovementComponent : public UPawnMovementComponent
{
	GENERATED_BODY()

public:
	UFighterjetMovementComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual float GetMaxSpeed() const override;
	virtual void StopMovementImmediately() override;

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Movement")
	void AddPlaneInput(FVector2D MoveInput);

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Movement")
	void AddFlightInput(FVector2D MoveInput);

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Movement")
	void AddSteeringInput(float Value);

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Movement")
	void SetFlightControlInput(FVector2D Value);

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Movement")
	void SetFlightPitch(float Pitch);

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Movement")
	void SetFlightRotation(FRotator Rotation);

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fighterjet|Movement", meta = (ClampMin = "0.0"))
	float ForwardSpeed = 1200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fighterjet|Movement", meta = (ClampMin = "0.0"))
	float YawTurnRate = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fighterjet|Movement", meta = (ClampMin = "0.0"))
	float PitchTurnRate = 70.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fighterjet|Movement")
	float MinFlightPitch = -65.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fighterjet|Movement")
	float MaxFlightPitch = 65.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fighterjet|Movement", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float InputDeadZone = 0.05f;

private:
	UPROPERTY(Transient)
	FVector2D FlightControlInput = FVector2D::ZeroVector;
};
