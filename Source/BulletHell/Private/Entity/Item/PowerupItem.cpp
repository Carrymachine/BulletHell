// Fill out your copyright notice in the Description page of Project Settings.

#include "Entity/Item/PowerupItem.h"

#include "Entity/Fighterjet/PlayerFighterjet.h"

APowerupItem::APowerupItem()
{
	ProjectileCountSequence = {2, 4, 6, 7};
}

bool APowerupItem::ApplyItemEffect_Implementation(APlayerFighterjet* Picker)
{
	if (!Picker)
	{
		return false;
	}

	return Picker->ApplyProjectilePowerup(ProjectileCountSequence);
}
