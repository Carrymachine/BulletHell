// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "EnemyAIController.generated.h"

class AEnemyFighterjet;

UCLASS()
class BULLETHELL_API AEnemyAIController : public AAIController
{
	GENERATED_BODY()

public:
	AEnemyAIController();

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|AI", meta = (ClampMin = "0.05"))
	float TargetRefreshInterval = 0.5f;

private:
	UPROPERTY(Transient)
	TObjectPtr<AEnemyFighterjet> ControlledEnemy;

	UPROPERTY(Transient)
	TObjectPtr<AActor> CachedTarget;

	UPROPERTY(Transient)
	float NextTargetRefreshTime = 0.0f;

	void RefreshTarget();
	void UpdateCombatState();
};
