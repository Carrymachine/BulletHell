// Fill out your copyright notice in the Description page of Project Settings.

#include "Entity/Item/ShieldItem.h"

#include "Entity/Fighterjet/PlayerFighterjet.h"

AShieldItem::AShieldItem()
{
	ShieldHitCount = 2;
}

bool AShieldItem::ApplyItemEffect_Implementation(APlayerFighterjet* Picker)
{
	if (!Picker)
	{
		return false;
	}

	return Picker->ActivateShield(ShieldHitCount);
}
