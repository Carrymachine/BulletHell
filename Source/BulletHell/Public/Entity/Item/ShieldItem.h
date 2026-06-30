// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Entity/Item/BulletHellItemActor.h"
#include "ShieldItem.generated.h"

UCLASS()
class BULLETHELL_API AShieldItem : public ABulletHellItemActor
{
	GENERATED_BODY()

public:
	AShieldItem();

protected:
	virtual bool ApplyItemEffect_Implementation(APlayerFighterjet* Picker) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Item|Shield", meta = (ClampMin = "1"))
	int32 ShieldHitCount = 2;
};
