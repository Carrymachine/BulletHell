// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/BulletHellMainMenuHUD.h"

#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"
#include "UI/BulletHellMenuWidget.h"

ABulletHellMainMenuHUD::ABulletHellMainMenuHUD()
{
	MainMenuWidgetClass = UBulletHellMainMenuWidget::StaticClass();
}

void ABulletHellMainMenuHUD::BeginPlay()
{
	Super::BeginPlay();

	APlayerController* OwningController = GetOwningPlayerController();
	if (!OwningController || !MainMenuWidgetClass)
	{
		return;
	}

	// 메인메뉴 레벨에서는 게임 조작 대신 UI 버튼 입력만 받도록 커서와 입력 모드를 고정한다.
	MainMenuWidget = CreateWidget<UBulletHellMenuWidget>(OwningController, MainMenuWidgetClass);
	if (!MainMenuWidget)
	{
		return;
	}

	MainMenuWidget->AddToViewport(100);

	OwningController->bShowMouseCursor = true;
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(MainMenuWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	OwningController->SetInputMode(InputMode);
}
