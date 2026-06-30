// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/BulletHellGameplayHUD.h"

#include "Blueprint/UserWidget.h"
#include "Entity/Fighterjet/PlayerFighterjet.h"
#include "GameFramework/PlayerController.h"
#include "UI/BulletHellHUDPresenter.h"
#include "UI/BulletHellPlayerHUDWidget.h"

void ABulletHellGameplayHUD::BeginPlay()
{
	Super::BeginPlay();

	APlayerController* OwningController = GetOwningPlayerController();
	if (!OwningController || !HUDWidgetClass)
	{
		return;
	}

	HUDWidget = CreateWidget<UBulletHellPlayerHUDWidget>(OwningController, HUDWidgetClass);
	if (!HUDWidget)
	{
		return;
	}

	HUDWidget->AddToViewport();

	HUDPresenter = NewObject<UBulletHellHUDPresenter>(this);
	APlayerFighterjet* PlayerFighterjet = Cast<APlayerFighterjet>(OwningController->GetPawn());
	if (HUDPresenter)
	{
		HUDPresenter->Initialize(PlayerFighterjet, HUDWidget);
	}
}
