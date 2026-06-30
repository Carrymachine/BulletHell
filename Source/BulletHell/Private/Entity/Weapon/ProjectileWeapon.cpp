// Fill out your copyright notice in the Description page of Project Settings.


#include "Entity/Weapon/ProjectileWeapon.h"

#include "Entity/Weapon/Projectile/ProjectileBase.h"
#include "Pooling/BulletHellPoolSubsystem.h"

bool UProjectileWeapon::CanFire(const FWeaponFireContext& Context) const
{
	if (!Super::CanFire(Context))
	{
		return false;
	}

	return ProjectileClass != nullptr && Context.World != nullptr;
}

void UProjectileWeapon::Fire(const FWeaponFireContext& Context)
{
	if (!CanFire(Context))
	{
		return;
	}

	const FVector ProjectileAimPoint = ResolveProjectileAimPoint(Context);
	const FVector DirectionToAim = ProjectileAimPoint - Context.MuzzleLocation;
	const FVector BaseFireDirection = DirectionToAim.IsNearlyZero()
		                                  ? Context.AimDirection
		                                  : DirectionToAim.GetSafeNormal();
	const TArray<FVector> FireDirections = BuildFireDirection(BaseFireDirection);

	for (int32 Index = 0; Index < FireDirections.Num(); ++Index)
	{
		const FVector SpawnOffset = BuildProjectileSpawnOffset(Context, Index, FireDirections.Num());
		SpawnProjectile(Context, FireDirections[Index], SpawnOffset);
	}

	Super::Fire(Context);
}

void UProjectileWeapon::SetProjectileCount(int32 NewProjectileCount)
{
	ProjectileCount = FMath::Max(NewProjectileCount, 1);
}

bool UProjectileWeapon::AdvanceProjectileCount(const TArray<int32>& ProjectileCountSequence)
{
	// PowerupItem은 무기 내부의 현재 발사 수를 기준으로 다음 단계만 요청한다.
	// 현재 값보다 큰 첫 번째 단계를 적용하므로 1->2, 2->4, 4->6, 6->7 흐름이 된다.
	for (const int32 CandidateCount : ProjectileCountSequence)
	{
		if (CandidateCount > ProjectileCount)
		{
			SetProjectileCount(CandidateCount);
			return true;
		}
	}

	return false;
}

void UProjectileWeapon::SpawnProjectile(const FWeaponFireContext& Context, const FVector& Direction, const FVector& SpawnOffset)
{
	if (!Context.World || !ProjectileClass)
	{
		return;
	}

	const FVector SafeDirection = Direction.GetSafeNormal();
	const FVector SpawnLocation = Context.MuzzleLocation + SpawnOffset + SafeDirection * ProjectileSpawnForwardOffset;
	const FRotator SpawnRotation = SafeDirection.Rotation();

	AActor* ProjectileActor = nullptr;
	if (UBulletHellPoolSubsystem* PoolSubsystem = Context.World->GetSubsystem<UBulletHellPoolSubsystem>())
	{
		ProjectileActor = PoolSubsystem->AcquireActorFromPool(
			ProjectileClass,
			FTransform(SpawnRotation, SpawnLocation),
			Context.OwnerActor,
			Context.InstigatorPawn);
	}
	else
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = Context.OwnerActor;
		SpawnParams.Instigator = Context.InstigatorPawn;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		ProjectileActor = Context.World->SpawnActor<AProjectileBase>(
			ProjectileClass,
			SpawnLocation,
			SpawnRotation,
			SpawnParams);
	}

	AProjectileBase* Projectile = Cast<AProjectileBase>(ProjectileActor);

	if (Projectile)
	{
		Projectile->InitializeProjectile(
			Context.OwnerActor,
			Context.InstigatorPawn,
			SafeDirection,
			ProjectileDamage,
			ProjectileSpeed
		);
	}
}

FVector UProjectileWeapon::ResolveProjectileAimPoint(const FWeaponFireContext& Context) const
{
	// 카메라/마우스 Ray 위의 수렴점을 향해 발사해 화면상 에임 중앙으로 탄이 모이게 한다.
	const FVector SafeAimRayDirection = Context.AimRayDirection.GetSafeNormal();
	if (SafeAimRayDirection.IsNearlyZero())
	{
		return Context.AimWorldLocation;
	}

	const FVector DirectionFromRayOriginToAim = Context.AimWorldLocation - Context.AimRayOrigin;
	const float AimDistanceOnRay = FVector::DotProduct(DirectionFromRayOriginToAim, SafeAimRayDirection);
	const bool bUseHitPoint = AimDistanceOnRay > 0.0f && AimDistanceOnRay < ProjectileAimConvergenceDistance;
	if (bUseHitPoint)
	{
		return Context.AimWorldLocation;
	}

	return Context.AimRayOrigin + SafeAimRayDirection * ProjectileAimConvergenceDistance;
}

TArray<FVector> UProjectileWeapon::BuildFireDirection(const FVector& BaseDirection) const
{
	TArray<FVector> Directions;

	const FVector SafeBaseDirection = BaseDirection.GetSafeNormal();

	if (SafeBaseDirection.IsNearlyZero())
	{
		Directions.Add(FVector::ForwardVector);
		return Directions;
	}

	const int32 Count = FMath::Max(ProjectileCount, 1);

	if (Count == 1)
	{
		Directions.Add(SafeBaseDirection);
		return Directions;
	}

	if (FMath::IsNearlyZero(SpreadAngle))
	{
		for (int32 Index = 0; Index < Count; ++Index)
		{
			Directions.Add(SafeBaseDirection);
		}

		return Directions;
	}

	const FRotator BaseRotation = SafeBaseDirection.Rotation();
	const float StartAngle = -SpreadAngle * 0.5f;
	const float StepAngle = SpreadAngle / static_cast<float>(Count - 1);

	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float YawOffset = StartAngle + StepAngle * Index;
		const FRotator SpreadRotation = BaseRotation + FRotator(0.f, YawOffset, 0.f);

		Directions.Add(SpreadRotation.Vector());
	}

	return Directions;
}

FVector UProjectileWeapon::BuildProjectileSpawnOffset(
	const FWeaponFireContext& Context,
	int32 ProjectileIndex,
	int32 ProjectileTotalCount) const
{
	// 하나의 MuzzlePoint에서 여러 탄을 쏠 때 시작점이 겹치지 않도록
	// Muzzle의 RightVector 기준으로 좌우 가상 포문 위치를 만든다.
	const int32 Count = FMath::Max(ProjectileTotalCount, 1);
	if (Count == 1 || FMath::IsNearlyZero(ProjectileLateralSpacing))
	{
		return FVector::ZeroVector;
	}

	FVector RightDirection = Context.MuzzleRightDirection.GetSafeNormal();
	if (RightDirection.IsNearlyZero())
	{
		RightDirection = Context.OwnerActor ? Context.OwnerActor->GetActorRightVector() : FVector::RightVector;
	}

	const float CenteredIndex = static_cast<float>(ProjectileIndex) - static_cast<float>(Count - 1) * 0.5f;
	return RightDirection * CenteredIndex * ProjectileLateralSpacing;
}
