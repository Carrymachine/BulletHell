#include "Entity/Fighterjet/Component/FighterjetMovementComponent.h"

UFighterjetMovementComponent::UFighterjetMovementComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UFighterjetMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (ShouldSkipUpdate(DeltaTime) || !PawnOwner || !UpdatedComponent)
	{
		return;
	}

	// 마우스 위치 입력을 비행 조작값으로 사용해 기체 전체를 회전시키고, 회전된 정면으로 전진한다.
	ConsumeInputVector();
	const float TurnInput = FMath::Abs(FlightControlInput.X) <= InputDeadZone ? 0.0f : FlightControlInput.X;
	const float PitchInput = FMath::Abs(FlightControlInput.Y) <= InputDeadZone ? 0.0f : FlightControlInput.Y;

	FRotator NewRotation = UpdatedComponent->GetComponentRotation();
	const float CurrentPitch = FRotator::NormalizeAxis(NewRotation.Pitch);
	NewRotation.Yaw += TurnInput * YawTurnRate * DeltaTime;
	NewRotation.Pitch = FMath::Clamp(CurrentPitch + PitchInput * PitchTurnRate * DeltaTime, MinFlightPitch, MaxFlightPitch);
	NewRotation.Roll = 0.0f;

	const FVector Forward = NewRotation.Vector();
	Velocity = Forward * ForwardSpeed;

	const FVector Delta = Velocity * DeltaTime;
	if (!Delta.IsNearlyZero() || !UpdatedComponent->GetComponentRotation().Equals(NewRotation))
	{
		FHitResult Hit;
		SafeMoveUpdatedComponent(Delta, NewRotation.Quaternion(), true, Hit);

		if (Hit.IsValidBlockingHit())
		{
			SlideAlongSurface(Delta, 1.0f - Hit.Time, Hit.Normal, Hit);
		}
	}
}

float UFighterjetMovementComponent::GetMaxSpeed() const
{
	return ForwardSpeed;
}

void UFighterjetMovementComponent::StopMovementImmediately()
{
	Super::StopMovementImmediately();
	Velocity = FVector::ZeroVector;
	FlightControlInput = FVector2D::ZeroVector;
	ConsumeInputVector();
}

void UFighterjetMovementComponent::AddPlaneInput(FVector2D MoveInput)
{
	AddFlightInput(MoveInput);
}

void UFighterjetMovementComponent::AddFlightInput(FVector2D MoveInput)
{
	SetFlightControlInput(MoveInput);
}

void UFighterjetMovementComponent::AddSteeringInput(float Value)
{
	SetFlightControlInput(FVector2D(Value, FlightControlInput.Y));
}

void UFighterjetMovementComponent::SetFlightControlInput(FVector2D Value)
{
	FlightControlInput = Value.GetClampedToMaxSize(1.0f);
}

void UFighterjetMovementComponent::SetFlightPitch(float Pitch)
{
	if (!UpdatedComponent)
	{
		return;
	}

	FRotator NewRotation = UpdatedComponent->GetComponentRotation();
	NewRotation.Pitch = FMath::Clamp(Pitch, MinFlightPitch, MaxFlightPitch);
	NewRotation.Roll = 0.0f;
	UpdatedComponent->MoveComponent(FVector::ZeroVector, NewRotation.Quaternion(), false);
}

void UFighterjetMovementComponent::SetFlightRotation(FRotator Rotation)
{
	if (!UpdatedComponent)
	{
		return;
	}

	Rotation.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Rotation.Pitch), MinFlightPitch, MaxFlightPitch);
	Rotation.Roll = 0.0f;
	UpdatedComponent->MoveComponent(FVector::ZeroVector, Rotation.Quaternion(), false);
}
