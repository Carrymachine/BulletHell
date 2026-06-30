// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "BulletHellHUDPresenter.generated.h"

class AEnemySpawner;
class AActor;
class APlayerFighterjet;
class UBulletHellHealthComponent;
class UBulletHellPlayerHUDWidget;

UCLASS()
class BULLETHELL_API UBulletHellHUDPresenter : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Bullet Hell|HUD")
	void Initialize(APlayerFighterjet* InPlayer, UBulletHellPlayerHUDWidget* InView);

private:
	UPROPERTY(Transient)
	TObjectPtr<APlayerFighterjet> Player;

	UPROPERTY(Transient)
	TObjectPtr<UBulletHellPlayerHUDWidget> View;

	UPROPERTY(Transient)
	TObjectPtr<AEnemySpawner> EnemySpawner;

	UFUNCTION()
	void HandleHealthChanged(UBulletHellHealthComponent* HealthComponent, float CurrentHealth, float Delta
	                         , AActor* Causer);

	UFUNCTION()
	void HandleInventoryChanged();

	UFUNCTION()
	void HandleWaveChanged(int32 WaveIndex);

	UFUNCTION()
	void HandleScoreChanged(int32 Score);

	void RefreshAll();
};
