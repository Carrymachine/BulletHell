// Fill out your copyright notice in the Description page of Project Settings.

#include "Entity/Item/BulletHellInventoryComponent.h"

#include "Entity/Item/BulletHellItemData.h"

UBulletHellInventoryComponent::UBulletHellInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UBulletHellInventoryComponent::AddItem(UBulletHellItemData* ItemData, int32 Quantity)
{
	if (!ItemData || Quantity <= 0)
	{
		return false;
	}

	if (FBulletHellInventoryEntry* Entry = FindEntry(ItemData))
	{
		Entry->Quantity += Quantity;
	}
	else
	{
		FBulletHellInventoryEntry NewEntry;
		NewEntry.ItemData = ItemData;
		NewEntry.Quantity = Quantity;
		Items.Add(NewEntry);
	}

	OnInventoryChanged.Broadcast();
	return true;
}

bool UBulletHellInventoryComponent::RemoveItem(UBulletHellItemData* ItemData, int32 Quantity)
{
	if (!ItemData || Quantity <= 0)
	{
		return false;
	}

	for (int32 Index = 0; Index < Items.Num(); ++Index)
	{
		FBulletHellInventoryEntry& Entry = Items[Index];
		if (Entry.ItemData != ItemData)
		{
			continue;
		}

		if (Entry.Quantity < Quantity)
		{
			return false;
		}

		Entry.Quantity -= Quantity;
		if (Entry.Quantity <= 0)
		{
			Items.RemoveAt(Index);
		}

		OnInventoryChanged.Broadcast();
		return true;
	}

	return false;
}

int32 UBulletHellInventoryComponent::GetQuantity(UBulletHellItemData* ItemData) const
{
	const FBulletHellInventoryEntry* Entry = FindEntry(ItemData);
	return Entry ? Entry->Quantity : 0;
}

FBulletHellInventoryEntry* UBulletHellInventoryComponent::FindEntry(UBulletHellItemData* ItemData)
{
	return Items.FindByPredicate([ItemData](const FBulletHellInventoryEntry& Entry)
	{
		return Entry.ItemData == ItemData;
	});
}

const FBulletHellInventoryEntry* UBulletHellInventoryComponent::FindEntry(UBulletHellItemData* ItemData) const
{
	return Items.FindByPredicate([ItemData](const FBulletHellInventoryEntry& Entry)
	{
		return Entry.ItemData == ItemData;
	});
}
