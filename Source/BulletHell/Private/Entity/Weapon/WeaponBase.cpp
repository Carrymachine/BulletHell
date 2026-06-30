// Fill out your copyright notice in the Description page of Project Settings.


#include "Entity/Weapon/WeaponBase.h"

void UWeaponBase::Initialize(UActorComponent* InOwnerComponent)
{
	OwnerComponent = InOwnerComponent;
}

bool UWeaponBase::CanFire(const FWeaponFireContext& Context) const
{
	const UWorld* World = Context.World;
	if (!World)
	{
		World = OwnerComponent ? OwnerComponent->GetWorld() : nullptr;
	}

	if (!World)
	{
		return false;
	}

	return World->GetTimeSeconds() - LastFireTime >= FireInterval;
}

void UWeaponBase::Fire(const FWeaponFireContext& Context)
{
	const UWorld* World = Context.World;
	if (!World)
	{
		World = OwnerComponent ? OwnerComponent->GetWorld() : nullptr;
	}

	if (World)
	{
		LastFireTime = World->GetTimeSeconds();
	}
}

float UWeaponBase::GetFireInterval() const
{
	return FireInterval;
}
