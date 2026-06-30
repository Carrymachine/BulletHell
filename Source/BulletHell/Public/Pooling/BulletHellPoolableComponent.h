// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BulletHellPoolableComponent.generated.h"

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class BULLETHELL_API UBulletHellPoolableComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBulletHellPoolableComponent();

	UFUNCTION(BlueprintCallable, Category = "Bullet Hell|Pool")
	void SetInPool(bool bNewInPool);

	UFUNCTION(BlueprintPure, Category = "Bullet Hell|Pool")
	bool IsInPool() const { return bIsInPool; }

private:
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Bullet Hell|Pool", meta = (AllowPrivateAccess = "true"))
	bool bIsInPool = false;
};
