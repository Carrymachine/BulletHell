// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/BulletHellMenuWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

UBulletHellMainMenuWidget::UBulletHellMainMenuWidget()
{
	MenuMode = EBulletHellMenuMode::MainMenu;
}

UBulletHellPauseMenuWidget::UBulletHellPauseMenuWidget()
{
	MenuMode = EBulletHellMenuMode::PauseMenu;
}

UBulletHellGameClearWidget::UBulletHellGameClearWidget()
{
	MenuMode = EBulletHellMenuMode::GameClear;
}

void UBulletHellMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	BindMenuButtons();
}

TSharedRef<SWidget> UBulletHellMenuWidget::RebuildWidget()
{
	// WBP에서 직접 배치한 RootWidget이 없으면 C++ 기본 레이아웃을 생성한다.
	// 이렇게 해두면 에디터 에셋이 아직 비어 있어도 메뉴와 버튼 흐름은 바로 테스트할 수 있다.
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"));
	}

	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultMenuLayout();
	}

	return Super::RebuildWidget();
}

void UBulletHellMenuWidget::BuildDefaultMenuLayout()
{
	if (!WidgetTree)
	{
		return;
	}

	// 메뉴 타입별로 필요한 버튼만 생성한다.
	// MainMenu, PauseMenu, GameClear가 같은 기반 위젯을 공유하므로 여기서 분기해 기본 UI를 만든다.
	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	WidgetTree->RootWidget = RootCanvas;

	UVerticalBox* MenuBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("MenuBox"));
	UCanvasPanelSlot* MenuBoxSlot = RootCanvas->AddChildToCanvas(MenuBox);
	MenuBoxSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	MenuBoxSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	MenuBoxSlot->SetAutoSize(true);

	FText TitleText = NSLOCTEXT("BulletHellMenu", "MainMenuTitle", "BULLET HELL");
	if (MenuMode == EBulletHellMenuMode::PauseMenu)
	{
		TitleText = NSLOCTEXT("BulletHellMenu", "PauseTitle", "PAUSED");
	}
	else if (MenuMode == EBulletHellMenuMode::GameClear)
	{
		TitleText = NSLOCTEXT("BulletHellMenu", "ClearTitle", "GAME CLEAR");
	}

	UTextBlock* TitleBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Text_Title"));
	TitleBlock->SetText(TitleText);
	TitleBlock->SetJustification(ETextJustify::Center);
	TitleBlock->SetColorAndOpacity(FSlateColor(FLinearColor(0.2f, 1.0f, 0.2f, 1.0f)));

	UVerticalBoxSlot* TitleSlot = MenuBox->AddChildToVerticalBox(TitleBlock);
	TitleSlot->SetHorizontalAlignment(HAlign_Center);
	TitleSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 32.0f));

	if (MenuMode == EBulletHellMenuMode::MainMenu)
	{
		Button_GameStart = CreateMenuButton(TEXT("Button_GameStart"), NSLOCTEXT("BulletHellMenu", "StartGame", "Game Start"));
		MenuBox->AddChildToVerticalBox(Button_GameStart)->SetPadding(FMargin(0.0f, 8.0f));
		Button_GameQuit = CreateMenuButton(TEXT("Button_GameQuit"), NSLOCTEXT("BulletHellMenu", "QuitGame", "Quit Game"));
		MenuBox->AddChildToVerticalBox(Button_GameQuit)->SetPadding(FMargin(0.0f, 8.0f));
	}
	else if (MenuMode == EBulletHellMenuMode::PauseMenu)
	{
		Button_RestartLevel = CreateMenuButton(
			TEXT("Button_RestartLevel"),
			NSLOCTEXT("BulletHellMenu", "RestartLevel", "Restart Level"));
		MenuBox->AddChildToVerticalBox(Button_RestartLevel)->SetPadding(FMargin(0.0f, 8.0f));
		Button_GameQuit = CreateMenuButton(TEXT("Button_GameQuit"), NSLOCTEXT("BulletHellMenu", "QuitGame", "Quit Game"));
		MenuBox->AddChildToVerticalBox(Button_GameQuit)->SetPadding(FMargin(0.0f, 8.0f));
	}
	else
	{
		Button_ReturnMainMenu = CreateMenuButton(
			TEXT("Button_ReturnMainMenu"),
			NSLOCTEXT("BulletHellMenu", "ReturnMainMenu", "Return Main Menu"));
		MenuBox->AddChildToVerticalBox(Button_ReturnMainMenu)->SetPadding(FMargin(0.0f, 8.0f));
		Button_GameQuit = CreateMenuButton(TEXT("Button_GameQuit"), NSLOCTEXT("BulletHellMenu", "QuitGame", "Quit Game"));
		MenuBox->AddChildToVerticalBox(Button_GameQuit)->SetPadding(FMargin(0.0f, 8.0f));
	}
}

UButton* UBulletHellMenuWidget::CreateMenuButton(FName ButtonName, const FText& ButtonText)
{
	UButton* NewButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), ButtonName);
	UTextBlock* ButtonLabel = WidgetTree->ConstructWidget<UTextBlock>(
		UTextBlock::StaticClass(),
		*FString::Printf(TEXT("Text_%s"), *ButtonName.ToString()));
	ButtonLabel->SetText(ButtonText);
	ButtonLabel->SetJustification(ETextJustify::Center);
	ButtonLabel->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	NewButton->AddChild(ButtonLabel);
	return NewButton;
}

void UBulletHellMenuWidget::BindMenuButtons()
{
	// WBP에서 직접 만든 버튼이든 C++ 기본 레이아웃 버튼이든 같은 클릭 핸들러를 사용한다.
	// BindWidgetOptional 구조라 없는 버튼은 건너뛰고, 해당 메뉴에 존재하는 버튼만 동작한다.
	if (Button_GameStart)
	{
		Button_GameStart->OnClicked.AddUniqueDynamic(this, &UBulletHellMenuWidget::HandleGameStartClicked);
	}

	if (Button_GameQuit)
	{
		Button_GameQuit->OnClicked.AddUniqueDynamic(this, &UBulletHellMenuWidget::HandleGameQuitClicked);
	}

	if (Button_RestartLevel)
	{
		Button_RestartLevel->OnClicked.AddUniqueDynamic(this, &UBulletHellMenuWidget::HandleRestartLevelClicked);
	}

	if (Button_ReturnMainMenu)
	{
		Button_ReturnMainMenu->OnClicked.AddUniqueDynamic(this, &UBulletHellMenuWidget::HandleReturnMainMenuClicked);
	}
}

void UBulletHellMenuWidget::HandleGameStartClicked()
{
	UGameplayStatics::SetGamePaused(this, false);
	RestoreGameplayInputMode();
	UGameplayStatics::OpenLevel(this, GameplayLevelName);
}

void UBulletHellMenuWidget::HandleGameQuitClicked()
{
	UGameplayStatics::SetGamePaused(this, false);
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, true);
}

void UBulletHellMenuWidget::HandleRestartLevelClicked()
{
	UGameplayStatics::SetGamePaused(this, false);
	RestoreGameplayInputMode();
	const FName CurrentLevelName(*UGameplayStatics::GetCurrentLevelName(this, true));
	UGameplayStatics::OpenLevel(this, CurrentLevelName);
}

void UBulletHellMenuWidget::HandleReturnMainMenuClicked()
{
	UGameplayStatics::SetGamePaused(this, false);
	UGameplayStatics::OpenLevel(this, MainMenuLevelName);
}

void UBulletHellMenuWidget::RestoreGameplayInputMode()
{
	APlayerController* OwningPlayer = GetOwningPlayer();
	if (!OwningPlayer)
	{
		return;
	}

	OwningPlayer->bShowMouseCursor = false;
	OwningPlayer->SetInputMode(FInputModeGameOnly());
}
