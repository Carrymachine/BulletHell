// Fill out your copyright notice in the Description page of Project Settings.


#include "Entity/Fighterjet/Component/FighterjetAttackComponent.h"

#include "Components/SceneComponent.h"
#include "DrawDebugHelpers.h"
#include "Entity/Fighterjet/Component/FighterjetAimComponent.h"
#include "Entity/Fighterjet/PlayerFighterjet.h"
#include "Entity/Weapon/WeaponBase.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"

// Sets default values for this component's properties
UFighterjetAttackComponent::UFighterjetAttackComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}

// Called when the game starts
void UFighterjetAttackComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...

	if (DefaultWeaponClass)
	{
		EquipWeapon(DefaultWeaponClass);
	}
}


bool UFighterjetAttackComponent::CanAttack_Implementation() const
{
	if (!CurrentWeapon)
	{
		return false;
	}

	return CurrentWeapon->CanFire(BuildFireContext());
}

void UFighterjetAttackComponent::StartAttack_Implementation()
{
	bIsAttacking = true;

	if (CanAttack_Implementation())
	{
		FireOnce();
	}
}

void UFighterjetAttackComponent::StopAttack_Implementation()
{
	bIsAttacking = false;
}

float UFighterjetAttackComponent::GetAttackCoolDown_Implementation() const
{
	return CurrentWeapon ? CurrentWeapon->GetFireInterval() : 0.f;
}


// Called every frame
void UFighterjetAttackComponent::TickComponent(float DeltaTime, ELevelTick TickType
                                               , FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bIsAttacking && CanAttack_Implementation())
	{
		FireOnce();
	}
}

void UFighterjetAttackComponent::FireOnce()
{
	if (!CurrentWeapon)
	{
		return;
	}

	const FWeaponFireContext Context = BuildFireContext();

	if (!CurrentWeapon->CanFire(Context))
	{
		return;
	}

	CurrentWeapon->Fire(Context);
}

void UFighterjetAttackComponent::EquipWeapon(TSubclassOf<UWeaponBase> NewWeaponClass)
{
	if (!NewWeaponClass)
	{
		CurrentWeapon = nullptr;
		return;
	}

	CurrentWeapon = NewObject<UWeaponBase>(this, NewWeaponClass);

	if (CurrentWeapon)
	{
		CurrentWeapon->Initialize(this);
	}
}

FWeaponFireContext UFighterjetAttackComponent::BuildFireContext() const
{
	FWeaponFireContext Context;

	APlayerFighterjet* Fighterjet = Cast<APlayerFighterjet>(GetOwner());
	if (!Fighterjet)
	{
		return Context;
	}

	USceneComponent* MuzzleComponent = Fighterjet->GetMuzzleComponent();
	UFighterjetAimComponent* AimComponent = Fighterjet->GetFighterjetAimComponent();

	const FVector MuzzleLocation = MuzzleComponent
		                               ? MuzzleComponent->GetComponentLocation()
		                               : Fighterjet->GetActorLocation();

	const FVector MuzzleDirection = MuzzleComponent
		                                ? MuzzleComponent->GetForwardVector()
		                                : Fighterjet->GetActorForwardVector();

	const FVector MuzzleRightDirection = MuzzleComponent
		                                     ? MuzzleComponent->GetRightVector()
		                                     : Fighterjet->GetActorRightVector();

	const FVector AimWorldLocation = AimComponent
		                                 ? AimComponent->GetAimWorldLocation()
		                                 : Fighterjet->GetActorLocation() + Fighterjet->GetActorForwardVector() *
		                                 5000.f;

	const FVector AimDirection = AimComponent
		                             ? AimComponent->GetAimDirectionFrom(MuzzleLocation)
		                             : Fighterjet->GetActorForwardVector();

	const FVector AimRayOrigin = AimComponent
		                             ? AimComponent->GetAimRayOrigin()
		                             : Fighterjet->GetActorLocation();

	const FVector AimRayDirection = AimComponent
		                                ? AimComponent->GetAimRayDirection()
		                                : Fighterjet->GetActorForwardVector();

	Context.OwnerActor = Fighterjet;
	Context.InstigatorPawn = Fighterjet;
	Context.MuzzleLocation = MuzzleLocation;
	Context.MuzzleDirection = MuzzleDirection;
	Context.MuzzleRightDirection = MuzzleRightDirection;
	Context.AimWorldLocation = AimWorldLocation;
	Context.AimDirection = AimDirection;
	Context.AimRayOrigin = AimRayOrigin;
	Context.AimRayDirection = AimRayDirection;
	Context.World = GetWorld();

	return Context;
}
