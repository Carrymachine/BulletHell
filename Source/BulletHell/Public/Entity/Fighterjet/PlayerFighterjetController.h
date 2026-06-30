#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "PlayerFighterjetController.generated.h"

class UBulletHellMenuWidget;

UCLASS()
class BULLETHELL_API APlayerFighterjetController : public APlayerController
{
	GENERATED_BODY()

public:
	APlayerFighterjetController();

	virtual void PlayerTick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fighterjet|Input"
		, meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float InputDeadZone = 0.02f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fighterjet|Aim")
	bool bAimFromViewportCenter = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bullet Hell|Menu")
	TSubclassOf<UBulletHellMenuWidget> PauseMenuWidgetClass;

private:
	float ApplyDeadZone(float Value) const;
	FVector2D GetViewportAimInput();
	void UpdateAimAndFlight(class APlayerFighterjet* Fighterjet);
	void TogglePauseMenu();
	void ShowPauseMenu();
	void HidePauseMenu();

	UPROPERTY(Transient)
	TObjectPtr<UBulletHellMenuWidget> PauseMenuWidget;
};
