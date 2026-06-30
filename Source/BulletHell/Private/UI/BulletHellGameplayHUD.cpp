// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/BulletHellGameplayHUD.h"

#include "Blueprint/UserWidget.h"
#include "EngineUtils.h"
#include "Entity/Fighterjet/PlayerFighterjet.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Spawner/EnemySpawner.h"
#include "UI/BulletHellHUDPresenter.h"
#include "UI/BulletHellMenuWidget.h"
#include "UI/BulletHellPlayerHUDWidget.h"

ABulletHellGameplayHUD::ABulletHellGameplayHUD()
{
	GameClearWidgetClass = UBulletHellGameClearWidget::StaticClass();
}

void ABulletHellGameplayHUD::BeginPlay()
{
	Super::BeginPlay();

	// 기존 플레이 HUD가 설정되어 있으면 먼저 생성하고, 없더라도 웨이브 클리어 이벤트는 항상 받을 수 있게 분리한다.
	APlayerController* OwningController = GetOwningPlayerController();
	if (OwningController && HUDWidgetClass)
	{
		HUDWidget = CreateWidget<UBulletHellPlayerHUDWidget>(OwningController, HUDWidgetClass);
		if (HUDWidget)
		{
			HUDWidget->AddToViewport();

			HUDPresenter = NewObject<UBulletHellHUDPresenter>(this);
			APlayerFighterjet* PlayerFighterjet = Cast<APlayerFighterjet>(OwningController->GetPawn());
			if (HUDPresenter)
			{
				HUDPresenter->Initialize(PlayerFighterjet, HUDWidget);
			}
		}
	}


	BindWaveClearEvent();
}

void ABulletHellGameplayHUD::BindWaveClearEvent()
{
	// 레벨에 배치된 EnemySpawner의 전체 웨이브 종료 델리게이트를 HUD가 받아 클리어 메뉴를 띄운다.
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<AEnemySpawner> It(World); It; ++It)
	{
		if (AEnemySpawner* EnemySpawner = *It)
		{
			EnemySpawner->OnAllWavesCompleted.AddUniqueDynamic(
				this,
				&ABulletHellGameplayHUD::HandleAllWavesCompleted);
			return;
		}
	}
}

void ABulletHellGameplayHUD::HandleAllWavesCompleted()
{
	ShowGameClearMenu();
}

void ABulletHellGameplayHUD::ShowGameClearMenu()
{
	APlayerController* OwningController = GetOwningPlayerController();
	if (!OwningController || !GameClearWidgetClass)
	{
		return;
	}

	// 마지막 웨이브 종료 시 진행을 멈추고 클리어 메뉴만 조작할 수 있도록 UI 전용 입력 모드로 전환한다.
	UGameplayStatics::SetGamePaused(this, true);

	if (!GameClearWidget)
	{
		GameClearWidget = CreateWidget<UBulletHellMenuWidget>(OwningController, GameClearWidgetClass);
	}

	if (GameClearWidget && !GameClearWidget->IsInViewport())
	{
		GameClearWidget->AddToViewport(150);
	}

	OwningController->bShowMouseCursor = true;
	FInputModeUIOnly InputMode;
	if (GameClearWidget)
	{
		InputMode.SetWidgetToFocus(GameClearWidget->TakeWidget());
	}
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	OwningController->SetInputMode(InputMode);
}
