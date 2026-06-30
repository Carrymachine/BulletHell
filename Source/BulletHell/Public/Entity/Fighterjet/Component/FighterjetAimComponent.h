#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FighterjetAimComponent.generated.h"

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class BULLETHELL_API UFighterjetAimComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFighterjetAimComponent();

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Aim")
	void SetAimFromViewRay(const FVector& RayOrigin, const FVector& RayDirection);

	UFUNCTION(BlueprintCallable, Category = "Fighterjet|Aim")
	void SetAimFromDirection(const FVector& Direction);

	UFUNCTION(BlueprintPure, Category = "Fighterjet|Aim")
	FVector GetAimWorldLocation() const { return AimWorldLocation; }

	UFUNCTION(BlueprintPure, Category = "Fighterjet|Aim")
	FVector GetAimRayOrigin() const { return LastAimRayOrigin; }

	UFUNCTION(BlueprintPure, Category = "Fighterjet|Aim")
	FVector GetAimRayDirection() const { return LastAimDirection; }

	UFUNCTION(BlueprintPure, Category = "Fighterjet|Aim")
	FVector GetAimDirectionFrom(const FVector& SourceLocation) const;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fighterjet|Aim", meta = (ClampMin = "100.0"))
	float AimDistance = 5000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fighterjet|Aim")
	bool bTraceAim = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fighterjet|Aim", meta = (EditCondition = "bTraceAim", ClampMin = "100.0"))
	float TraceDistance = 20000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fighterjet|Aim", meta = (EditCondition = "bTraceAim"))
	TEnumAsByte<ECollisionChannel> AimTraceChannel = ECC_Visibility;

private:
	UPROPERTY(Transient)
	FVector AimWorldLocation = FVector::ZeroVector;

	UPROPERTY(Transient)
	FVector LastAimRayOrigin = FVector::ZeroVector;

	UPROPERTY(Transient)
	FVector LastAimDirection = FVector::ForwardVector;
};
