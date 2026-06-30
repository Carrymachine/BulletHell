// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/FighterjetCrosshairHUD.h"
#include "BulletHellGameplayHUD.generated.h"

class UBulletHellHUDPresenter;
class UBulletHellPlayerHUDWidget;

UCLASS()
class BULLETHELL_API ABulletHellGameplayHUD : public AFighterjetCrosshairHUD
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet Hell|HUD")
	TSubclassOf<UBulletHellPlayerHUDWidget> HUDWidgetClass;

private:
	UPROPERTY(Transient)
	TObjectPtr<UBulletHellPlayerHUDWidget> HUDWidget;

	UPROPERTY(Transient)
	TObjectPtr<UBulletHellHUDPresenter> HUDPresenter;
};
