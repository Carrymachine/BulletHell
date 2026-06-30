// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/FighterjetCrosshairHUD.h"

#include "Engine/Canvas.h"
#include "Entity/Fighterjet/Component/FighterjetAimComponent.h"
#include "Entity/Fighterjet/PlayerFighterjet.h"
#include "GameFramework/PlayerController.h"

void AFighterjetCrosshairHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!bDrawCrosshair || !Canvas)
	{
		return;
	}

	FVector2D ScreenPosition = FVector2D::ZeroVector;
	if (GetAimScreenPosition(ScreenPosition))
	{
		DrawCrosshairAt(ScreenPosition);
	}
}

bool AFighterjetCrosshairHUD::GetAimScreenPosition(FVector2D& OutScreenPosition) const
{
	APlayerController* PlayerController = GetOwningPlayerController();
	if (!PlayerController)
	{
		return false;
	}

	const APlayerFighterjet* Fighterjet = Cast<APlayerFighterjet>(PlayerController->GetPawn());
	const UFighterjetAimComponent* AimComponent = Fighterjet ? Fighterjet->GetFighterjetAimComponent() : nullptr;
	if (AimComponent && PlayerController->ProjectWorldLocationToScreen(AimComponent->GetAimWorldLocation(), OutScreenPosition, true))
	{
		return true;
	}

	if (bFallbackToViewportCenter && Canvas)
	{
		OutScreenPosition = FVector2D(Canvas->SizeX * 0.5f, Canvas->SizeY * 0.5f);
		return true;
	}

	return false;
}

void AFighterjetCrosshairHUD::DrawCrosshairAt(const FVector2D& ScreenPosition)
{
	const FLinearColor Color = CrosshairColor;
	const float Left = ScreenPosition.X - CenterGap - ArmLength;
	const float LeftEnd = ScreenPosition.X - CenterGap;
	const float Right = ScreenPosition.X + CenterGap;
	const float RightEnd = ScreenPosition.X + CenterGap + ArmLength;
	const float Top = ScreenPosition.Y - CenterGap - ArmLength;
	const float TopEnd = ScreenPosition.Y - CenterGap;
	const float Bottom = ScreenPosition.Y + CenterGap;
	const float BottomEnd = ScreenPosition.Y + CenterGap + ArmLength;

	DrawLine(Left, ScreenPosition.Y, LeftEnd, ScreenPosition.Y, Color, LineThickness);
	DrawLine(Right, ScreenPosition.Y, RightEnd, ScreenPosition.Y, Color, LineThickness);
	DrawLine(ScreenPosition.X, Top, ScreenPosition.X, TopEnd, Color, LineThickness);
	DrawLine(ScreenPosition.X, Bottom, ScreenPosition.X, BottomEnd, Color, LineThickness);

	if (CornerRadius > 0.0f)
	{
		DrawCircleLines(ScreenPosition, CornerRadius, CircleSegments, Color, LineThickness);
	}
}

void AFighterjetCrosshairHUD::DrawCircleLines(const FVector2D& Center, float Radius, int32 Segments, const FLinearColor& Color, float Thickness)
{
	const int32 ClampedSegments = FMath::Max(Segments, 4);
	const float Step = UE_TWO_PI / static_cast<float>(ClampedSegments);

	for (int32 Index = 0; Index < ClampedSegments; ++Index)
	{
		const float A0 = Step * Index;
		const float A1 = Step * (Index + 1);
		const FVector2D P0 = Center + FVector2D(FMath::Cos(A0), FMath::Sin(A0)) * Radius;
		const FVector2D P1 = Center + FVector2D(FMath::Cos(A1), FMath::Sin(A1)) * Radius;
		DrawLine(P0.X, P0.Y, P1.X, P1.Y, Color, Thickness);
	}
}
