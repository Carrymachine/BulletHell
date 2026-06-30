// Fill out your copyright notice in the Description page of Project Settings.

#include "Entity/Enemy/Component/EnemyAttackComponent.h"

#include "Entity/Enemy/EnemyFighterjet.h"
#include "Entity/Weapon/Projectile/ProjectileBase.h"
#include "GameFramework/Controller.h"
#include "Kismet/GameplayStatics.h"
#include "Pooling/BulletHellPoolSubsystem.h"

UEnemyAttackComponent::UEnemyAttackComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UEnemyAttackComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerEnemy = Cast<AEnemyFighterjet>(GetOwner());
}

void UEnemyAttackComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bIsAttacking && CanAttack_Implementation())
	{
		FireOnce();
	}
}

bool UEnemyAttackComponent::CanAttack_Implementation() const
{
	const UWorld* World = GetWorld();
	if (!World || !OwnerEnemy || !ProjectileClass)
	{
		return false;
	}

	if (OwnerEnemy->IsPooled() || OwnerEnemy->IsHidden())
	{
		return false;
	}

	if (!OwnerEnemy->CanBeAttacked_Implementation())
	{
		return false;
	}

	return World->GetTimeSeconds() - LastFireTime >= FireInterval;
}

void UEnemyAttackComponent::StartAttack_Implementation()
{
	if (!OwnerEnemy || OwnerEnemy->IsPooled() || OwnerEnemy->IsHidden())
	{
		return;
	}

	bIsAttacking = true;

	if (CanAttack_Implementation())
	{
		FireOnce();
	}
}

void UEnemyAttackComponent::StopAttack_Implementation()
{
	bIsAttacking = false;
}

float UEnemyAttackComponent::GetAttackCoolDown_Implementation() const
{
	return FireInterval;
}

void UEnemyAttackComponent::FireOnce()
{
	UWorld* World = GetWorld();
	if (!World || !OwnerEnemy || !ProjectileClass)
	{
		return;
	}

	if (OwnerEnemy->IsPooled() || OwnerEnemy->IsHidden())
	{
		return;
	}

	const FVector FireDirection = ResolveFireDirection();
	const FVector SpawnLocation = OwnerEnemy->GetMuzzleLocation() + FireDirection * ProjectileSpawnForwardOffset;
	const FRotator SpawnRotation = FireDirection.Rotation();

	AActor* ProjectileActor = nullptr;
	if (UBulletHellPoolSubsystem* PoolSubsystem = World->GetSubsystem<UBulletHellPoolSubsystem>())
	{
		ProjectileActor = PoolSubsystem->AcquireActorFromPool(
			ProjectileClass,
			FTransform(SpawnRotation, SpawnLocation),
			OwnerEnemy,
			OwnerEnemy);
	}
	else
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = OwnerEnemy;
		SpawnParams.Instigator = OwnerEnemy;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		ProjectileActor = World->SpawnActor<AProjectileBase>(
			ProjectileClass,
			SpawnLocation,
			SpawnRotation,
			SpawnParams);
	}

	AProjectileBase* Projectile = Cast<AProjectileBase>(ProjectileActor);

	if (Projectile)
	{
		// Enemy의 Muzzle 기준 방향을 ProjectileBase 초기화 함수로 넘겨 실제 이동 방향을 확정한다.
		Projectile->InitializeProjectile(OwnerEnemy, OwnerEnemy, FireDirection, ProjectileDamage, ProjectileSpeed);
	}

	LastFireTime = World->GetTimeSeconds();
}

void UEnemyAttackComponent::SetCombatTarget(AActor* NewTarget)
{
	CombatTarget = NewTarget;
}

void UEnemyAttackComponent::ConfigureProjectileAttack(
	TSubclassOf<AProjectileBase> NewProjectileClass,
	float NewProjectileDamage,
	float NewProjectileSpeed,
	float NewFireInterval)
{
	if (NewProjectileClass)
	{
		ProjectileClass = NewProjectileClass;
	}

	ProjectileDamage = FMath::Max(NewProjectileDamage, 0.0f);
	ProjectileSpeed = FMath::Max(NewProjectileSpeed, 0.0f);
	FireInterval = FMath::Max(NewFireInterval, 0.01f);
}

FVector UEnemyAttackComponent::ResolveFireDirection() const
{
	if (!OwnerEnemy)
	{
		return FVector::ForwardVector;
	}

	if (CombatTarget)
	{
		const FVector DirectionToTarget = CombatTarget->GetActorLocation() - OwnerEnemy->GetMuzzleLocation();
		const FVector SafeDirectionToTarget = DirectionToTarget.GetSafeNormal();
		if (!SafeDirectionToTarget.IsNearlyZero())
		{
			return SafeDirectionToTarget;
		}
	}

	const FVector OwnerForward = OwnerEnemy->GetActorForwardVector().GetSafeNormal();
	return OwnerForward.IsNearlyZero() ? FVector::ForwardVector : OwnerForward;
}
