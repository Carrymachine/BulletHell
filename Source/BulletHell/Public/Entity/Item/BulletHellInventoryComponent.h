// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BulletHellInventoryComponent.generated.h"

class UBulletHellItemData;

USTRUCT(BlueprintType)
struct FBulletHellInventoryEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Inventory")
	TObjectPtr<UBulletHellItemData> ItemData;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Inventory", meta = (ClampMin = "0"))
	int32 Quantity = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FBulletHellInventoryChangedSignature);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class BULLETHELL_API UBulletHellInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBulletHellInventoryComponent();

	UFUNCTION(BlueprintCallable, Category = "Bullet Hell|Inventory")
	bool AddItem(UBulletHellItemData* ItemData, int32 Quantity = 1);

	UFUNCTION(BlueprintCallable, Category = "Bullet Hell|Inventory")
	bool RemoveItem(UBulletHellItemData* ItemData, int32 Quantity = 1);

	UFUNCTION(BlueprintPure, Category = "Bullet Hell|Inventory")
	int32 GetQuantity(UBulletHellItemData* ItemData) const;

	UFUNCTION(BlueprintPure, Category = "Bullet Hell|Inventory")
	TArray<FBulletHellInventoryEntry> GetItems() const { return Items; }

	UPROPERTY(BlueprintAssignable, Category = "Bullet Hell|Inventory")
	FBulletHellInventoryChangedSignature OnInventoryChanged;

private:
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Bullet Hell|Inventory", meta = (AllowPrivateAccess = "true"))
	TArray<FBulletHellInventoryEntry> Items;

	FBulletHellInventoryEntry* FindEntry(UBulletHellItemData* ItemData);
	const FBulletHellInventoryEntry* FindEntry(UBulletHellItemData* ItemData) const;
};
