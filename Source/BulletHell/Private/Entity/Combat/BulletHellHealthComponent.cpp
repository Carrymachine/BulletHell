// Fill out your copyright notice in the Description page of Project Settings.

#include "Entity/Combat/BulletHellHealthComponent.h"

#include "GameFramework/Actor.h"

UBulletHellHealthComponent::UBulletHellHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UBulletHellHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	CurrentHealth = MaxHealth;
	bIsDead = CurrentHealth <= 0.0f;

	if (AActor* Owner = GetOwner())
	{
		Owner->OnTakeAnyDamage.AddDynamic(this, &UBulletHellHealthComponent::HandleOwnerTakeAnyDamage);
	}

	OnHealthChanged.Broadcast(this, CurrentHealth, 0.0f, nullptr);
}

bool UBulletHellHealthComponent::ApplyHealthChange(float Delta, AActor* Causer)
{
	if (bIsDead || FMath::IsNearlyZero(Delta))
	{
		return false;
	}

	const float OldHealth = CurrentHealth;
	CurrentHealth = FMath::Clamp(CurrentHealth + Delta, 0.0f, MaxHealth);
	const float ActualDelta = CurrentHealth - OldHealth;

	if (FMath::IsNearlyZero(ActualDelta))
	{
		return false;
	}

	OnHealthChanged.Broadcast(this, CurrentHealth, ActualDelta, Causer);

	if (CurrentHealth <= 0.0f)
	{
		bIsDead = true;
		OnDeath.Broadcast(this, Causer);

		if (bDestroyOwnerOnDeath)
		{
			if (AActor* Owner = GetOwner())
			{
				Owner->Destroy();
			}
		}
	}

	return true;
}

bool UBulletHellHealthComponent::ApplyDamage(float DamageAmount, AActor* DamageCauser)
{
	if (DamageAmount <= 0.0f)
	{
		return false;
	}

	return ApplyHealthChange(-DamageAmount, DamageCauser);
}

bool UBulletHellHealthComponent::Heal(float HealAmount, AActor* HealCauser)
{
	if (HealAmount <= 0.0f)
	{
		return false;
	}

	return ApplyHealthChange(HealAmount, HealCauser);
}

void UBulletHellHealthComponent::SetMaxHealth(float NewMaxHealth, bool bResetCurrentHealth)
{
	MaxHealth = FMath::Max(NewMaxHealth, 1.0f);

	if (bResetCurrentHealth)
	{
		CurrentHealth = MaxHealth;
		bIsDead = CurrentHealth <= 0.0f;
		OnHealthChanged.Broadcast(this, CurrentHealth, 0.0f, nullptr);
	}
}

void UBulletHellHealthComponent::SetDestroyOwnerOnDeath(bool bNewDestroyOwnerOnDeath)
{
	bDestroyOwnerOnDeath = bNewDestroyOwnerOnDeath;
}

float UBulletHellHealthComponent::GetHealthNormalized() const
{
	return MaxHealth > 0.0f ? CurrentHealth / MaxHealth : 0.0f;
}

void UBulletHellHealthComponent::HandleOwnerTakeAnyDamage(AActor* DamagedActor, float Damage
                                                          , const UDamageType* DamageType, AController* InstigatedBy
                                                          , AActor* DamageCauser)
{
	ApplyDamage(Damage, DamageCauser);
}
