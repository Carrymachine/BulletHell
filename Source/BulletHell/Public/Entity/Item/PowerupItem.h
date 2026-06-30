// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Entity/Item/BulletHellItemActor.h"
#include "PowerupItem.generated.h"

UCLASS()
class BULLETHELL_API APowerupItem : public ABulletHellItemActor
{
	GENERATED_BODY()

public:
	APowerupItem();

protected:
	virtual bool ApplyItemEffect_Implementation(APlayerFighterjet* Picker) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Item|Powerup")
	TArray<int32> ProjectileCountSequence;
};
