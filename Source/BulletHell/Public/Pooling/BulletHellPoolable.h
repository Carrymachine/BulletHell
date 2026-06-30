// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "BulletHellPoolable.generated.h"

UINTERFACE(MinimalAPI)
class UBulletHellPoolable : public UInterface
{
	GENERATED_BODY()
};

class BULLETHELL_API IBulletHellPoolable
{
	GENERATED_BODY()

public:
	virtual void HandleAcquireFromPool();
	virtual void HandleReturnToPool();
};
