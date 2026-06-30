#include "Entity/Fighterjet/Component/FighterjetAimComponent.h"

#include "GameFramework/Actor.h"

UFighterjetAimComponent::UFighterjetAimComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UFighterjetAimComponent::SetAimFromViewRay(const FVector& RayOrigin, const FVector& RayDirection)
{
	// 카메라/마우스 Ray를 저장하고, 조준 표시와 발사용 기준 월드 지점을 갱신한다.
	const FVector SafeDirection = RayDirection.GetSafeNormal();
	if (SafeDirection.IsNearlyZero())
	{
		return;
	}

	LastAimRayOrigin = RayOrigin;
	LastAimDirection = SafeDirection;
	AimWorldLocation = RayOrigin + SafeDirection * AimDistance;

	if (!bTraceAim)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FHitResult Hit;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(FighterjetAimTrace), true, GetOwner());
	const FVector TraceEnd = RayOrigin + SafeDirection * TraceDistance;

	if (World->LineTraceSingleByChannel(Hit, RayOrigin, TraceEnd, AimTraceChannel, QueryParams))
	{
		AimWorldLocation = Hit.ImpactPoint;
	}
}

void UFighterjetAimComponent::SetAimFromDirection(const FVector& Direction)
{
	const FVector SafeDirection = Direction.GetSafeNormal();
	if (SafeDirection.IsNearlyZero())
	{
		return;
	}

	LastAimDirection = SafeDirection;

	const AActor* Owner = GetOwner();
	const FVector SourceLocation = Owner ? Owner->GetActorLocation() : FVector::ZeroVector;
	AimWorldLocation = SourceLocation + SafeDirection * AimDistance;
}

FVector UFighterjetAimComponent::GetAimDirectionFrom(const FVector& SourceLocation) const
{
	const FVector DirectionToAim = (AimWorldLocation - SourceLocation).GetSafeNormal();
	return DirectionToAim.IsNearlyZero() ? LastAimDirection : DirectionToAim;
}
