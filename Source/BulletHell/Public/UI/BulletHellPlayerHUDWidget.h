// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BulletHellPlayerHUDWidget.generated.h"

class UProgressBar;
class UTextBlock;

UCLASS()
class BULLETHELL_API UBulletHellPlayerHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, Category = "Bullet Hell|HUD")
	void OnHealthChanged(float CurrentHealth, float MaxHealth, float NormalizedHealth);

	UFUNCTION(BlueprintNativeEvent, Category = "Bullet Hell|HUD")
	void OnInventoryChanged(int32 ItemSlotCount);

	UFUNCTION(BlueprintNativeEvent, Category = "Bullet Hell|HUD")
	void OnWaveChanged(int CurrentWave);

	UFUNCTION(BlueprintNativeEvent, Category = "Bullet Hell|HUD")
	void OnScoreChanged(int Score);

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UProgressBar> Bar_HP;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_HP;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_CurrentWave;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_Score;
};
