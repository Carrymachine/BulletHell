// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/BulletHellPlayerHUDWidget.h"

#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UBulletHellPlayerHUDWidget::OnHealthChanged_Implementation(float CurrentHealth, float MaxHealth
                                                                , float NormalizedHealth)
{
	if (Bar_HP)
	{
		Bar_HP->SetPercent(NormalizedHealth);
	}

	if (Text_HP)
	{
		// HP 델리게이트에서 넘어온 값을 위젯에 표시하기 좋게 정수 텍스트로 변환한다.
		const FText HealthText = FText::Format(
			NSLOCTEXT("BulletHellHUD", "HealthFormat", "{0} / {1}"),
			FText::AsNumber(FMath::RoundToInt(CurrentHealth)),
			FText::AsNumber(FMath::RoundToInt(MaxHealth)));
		Text_HP->SetText(HealthText);
	}
}

void UBulletHellPlayerHUDWidget::OnInventoryChanged_Implementation(int32 ItemSlotCount)
{
}

void UBulletHellPlayerHUDWidget::OnWaveChanged_Implementation(int CurrentWave)
{
	if (Text_CurrentWave)
	{
		const FText WaveText = FText::Format(
			NSLOCTEXT("BulletHellHUD", "WaveFormat", "Wave {0}"),
			FText::AsNumber(CurrentWave)
		);
		Text_CurrentWave->SetText(WaveText);
	}
}


void UBulletHellPlayerHUDWidget::OnScoreChanged_Implementation(int Score)
{
	if (Text_Score)
	{
		const FText ScoreText = FText::Format(
			NSLOCTEXT("BulletHellHUD", "ScoreFormat", "{0}"),
			FText::AsNumber(Score)
		);

		Text_Score->SetText(ScoreText);
	}
}
