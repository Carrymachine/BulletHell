#include "Entity/Fighterjet/PlayerFighterjetController.h"

#include "Blueprint/UserWidget.h"
#include "Entity/Fighterjet/PlayerFighterjet.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "UI/BulletHellMenuWidget.h"

APlayerFighterjetController::APlayerFighterjetController()
{
	PrimaryActorTick.bCanEverTick = true;
	bShowMouseCursor = false;
	PauseMenuWidgetClass = UBulletHellPauseMenuWidget::StaticClass();
}

void APlayerFighterjetController::BeginPlay()
{
	Super::BeginPlay();

	UGameplayStatics::SetGamePaused(this, false);
	bShowMouseCursor = false;
	SetInputMode(FInputModeGameOnly());
}

void APlayerFighterjetController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	APlayerFighterjet* Fighterjet = Cast<APlayerFighterjet>(GetPawn());
	if (!Fighterjet)
	{
		return;
	}

	UpdateAimAndFlight(Fighterjet);
}

void APlayerFighterjetController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (!InputComponent)
	{
		return;
	}

	FInputKeyBinding& EscapeBinding = InputComponent->BindKey(
		EKeys::Escape,
		IE_Pressed,
		this,
		&APlayerFighterjetController::TogglePauseMenu);
	EscapeBinding.bExecuteWhenPaused = true;
}

float APlayerFighterjetController::ApplyDeadZone(float Value) const
{
	return FMath::Abs(Value) < InputDeadZone ? 0.0f : Value;
}

FVector2D APlayerFighterjetController::GetViewportAimInput()
{
	// 뷰포트 중앙을 기준으로 마우스 위치를 -1~1 비행 입력값으로 변환한다.
	int32 ViewportSizeX = 0;
	int32 ViewportSizeY = 0;
	GetViewportSize(ViewportSizeX, ViewportSizeY);

	if (bAimFromViewportCenter || ViewportSizeX <= 0 || ViewportSizeY <= 0)
	{
		return FVector2D::ZeroVector;
	}

	float MouseX = 0.0f;
	float MouseY = 0.0f;
	if (!GetMousePosition(MouseX, MouseY))
	{
		return FVector2D::ZeroVector;
	}

	const float CenterX = ViewportSizeX * 0.5f;
	const float CenterY = ViewportSizeY * 0.5f;
	const float AimX = FMath::Clamp((MouseX - CenterX) / CenterX, -1.0f, 1.0f);
	const float AimY = FMath::Clamp((CenterY - MouseY) / CenterY, -1.0f, 1.0f);

	return FVector2D(ApplyDeadZone(AimX), ApplyDeadZone(AimY));
}

void APlayerFighterjetController::UpdateAimAndFlight(APlayerFighterjet* Fighterjet)
{
	FVector AimOrigin = FVector::ZeroVector;
	FVector AimDirection = FVector::ForwardVector;

	// 조준 Ray는 발사/크로스헤어용이고, 비행 회전 입력은 뷰포트 마우스 위치에서 별도로 계산한다.
	bool bHasAimRay = false;
	if (bAimFromViewportCenter)
	{
		int32 ViewportSizeX = 0;
		int32 ViewportSizeY = 0;
		GetViewportSize(ViewportSizeX, ViewportSizeY);
		bHasAimRay = ViewportSizeX > 0
			&& ViewportSizeY > 0
			&& DeprojectScreenPositionToWorld(ViewportSizeX * 0.5f, ViewportSizeY * 0.5f, AimOrigin, AimDirection);
	}
	else
	{
		bHasAimRay = DeprojectMousePositionToWorld(AimOrigin, AimDirection);
	}

	if (!bHasAimRay)
	{
		if (PlayerCameraManager)
		{
			AimOrigin = PlayerCameraManager->GetCameraLocation();
			AimDirection = PlayerCameraManager->GetActorForwardVector();
		}
		else
		{
			AimOrigin = Fighterjet->GetActorLocation();
			AimDirection = Fighterjet->GetActorForwardVector();
		}
	}

	Fighterjet->SetAimFromViewRay(AimOrigin, AimDirection);

	const FVector2D AimInput = GetViewportAimInput();
	Fighterjet->SetAimSideAlpha(AimInput.X);
	Fighterjet->SetAimPitchAlpha(AimInput.Y);
	Fighterjet->SetFlightControlInput(AimInput);
}

void APlayerFighterjetController::TogglePauseMenu()
{
	if (UGameplayStatics::IsGamePaused(this))
	{
		HidePauseMenu();
		return;
	}

	ShowPauseMenu();
}

void APlayerFighterjetController::ShowPauseMenu()
{
	if (!PauseMenuWidgetClass)
	{
		return;
	}

	// 게임을 멈춘 뒤 UI 입력 모드로 전환하되, ESC 입력은 컨트롤러가 계속 받을 수 있게 GameAndUI를 사용한다.
	UGameplayStatics::SetGamePaused(this, true);

	if (!PauseMenuWidget)
	{
		PauseMenuWidget = CreateWidget<UBulletHellMenuWidget>(this, PauseMenuWidgetClass);
	}

	if (PauseMenuWidget && !PauseMenuWidget->IsInViewport())
	{
		PauseMenuWidget->AddToViewport(100);
	}

	bShowMouseCursor = true;
	FInputModeGameAndUI InputMode;
	if (PauseMenuWidget)
	{
		InputMode.SetWidgetToFocus(PauseMenuWidget->TakeWidget());
	}
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
}

void APlayerFighterjetController::HidePauseMenu()
{
	if (PauseMenuWidget && PauseMenuWidget->IsInViewport())
	{
		PauseMenuWidget->RemoveFromParent();
	}

	UGameplayStatics::SetGamePaused(this, false);
	bShowMouseCursor = false;
	SetInputMode(FInputModeGameOnly());
}
