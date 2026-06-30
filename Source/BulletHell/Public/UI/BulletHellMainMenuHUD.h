// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "BulletHellMainMenuHUD.generated.h"

class UBulletHellMenuWidget;

UCLASS()
class BULLETHELL_API ABulletHellMainMenuHUD : public AHUD
{
	GENERATED_BODY()

public:
	ABulletHellMainMenuHUD();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet Hell|Menu")
	TSubclassOf<UBulletHellMenuWidget> MainMenuWidgetClass;

private:
	UPROPERTY(Transient)
	TObjectPtr<UBulletHellMenuWidget> MainMenuWidget;
};
