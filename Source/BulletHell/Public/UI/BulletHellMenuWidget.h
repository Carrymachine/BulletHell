// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BulletHellMenuWidget.generated.h"

class UButton;
class UTextBlock;

UENUM(BlueprintType)
enum class EBulletHellMenuMode : uint8
{
	MainMenu,
	PauseMenu,
	GameClear
};

UCLASS()
class BULLETHELL_API UBulletHellMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Menu")
	EBulletHellMenuMode MenuMode = EBulletHellMenuMode::MainMenu;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Menu")
	FName GameplayLevelName = TEXT("TestLevel");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Menu")
	FName MainMenuLevelName = TEXT("L_MainMenu");

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_GameStart;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_GameQuit;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_RestartLevel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_ReturnMainMenu;

	UFUNCTION()
	void HandleGameStartClicked();

	UFUNCTION()
	void HandleGameQuitClicked();

	UFUNCTION()
	void HandleRestartLevelClicked();

	UFUNCTION()
	void HandleReturnMainMenuClicked();

private:
	void BuildDefaultMenuLayout();
	UButton* CreateMenuButton(FName ButtonName, const FText& ButtonText);
	void BindMenuButtons();
	void RestoreGameplayInputMode();
};

UCLASS()
class BULLETHELL_API UBulletHellMainMenuWidget : public UBulletHellMenuWidget
{
	GENERATED_BODY()

public:
	UBulletHellMainMenuWidget();
};

UCLASS()
class BULLETHELL_API UBulletHellPauseMenuWidget : public UBulletHellMenuWidget
{
	GENERATED_BODY()

public:
	UBulletHellPauseMenuWidget();
};

UCLASS()
class BULLETHELL_API UBulletHellGameClearWidget : public UBulletHellMenuWidget
{
	GENERATED_BODY()

public:
	UBulletHellGameClearWidget();
};
