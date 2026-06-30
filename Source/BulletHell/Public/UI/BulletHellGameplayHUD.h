// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/FighterjetCrosshairHUD.h"
#include "BulletHellGameplayHUD.generated.h"

class UBulletHellHUDPresenter;
class UBulletHellMenuWidget;
class UBulletHellPlayerHUDWidget;

UCLASS()
class BULLETHELL_API ABulletHellGameplayHUD : public AFighterjetCrosshairHUD
{
	GENERATED_BODY()

protected:
	ABulletHellGameplayHUD();

	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet Hell|HUD")
	TSubclassOf<UBulletHellPlayerHUDWidget> HUDWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet Hell|Menu")
	TSubclassOf<UBulletHellMenuWidget> GameClearWidgetClass;

private:
	UFUNCTION()
	void HandleAllWavesCompleted();

	void BindWaveClearEvent();
	void ShowGameClearMenu();

	UPROPERTY(Transient)
	TObjectPtr<UBulletHellPlayerHUDWidget> HUDWidget;

	UPROPERTY(Transient)
	TObjectPtr<UBulletHellHUDPresenter> HUDPresenter;

	UPROPERTY(Transient)
	TObjectPtr<UBulletHellMenuWidget> GameClearWidget;
};
