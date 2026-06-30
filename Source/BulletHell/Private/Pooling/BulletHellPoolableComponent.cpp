// Fill out your copyright notice in the Description page of Project Settings.

#include "Pooling/BulletHellPoolableComponent.h"

UBulletHellPoolableComponent::UBulletHellPoolableComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UBulletHellPoolableComponent::SetInPool(bool bNewInPool)
{
	bIsInPool = bNewInPool;
}
