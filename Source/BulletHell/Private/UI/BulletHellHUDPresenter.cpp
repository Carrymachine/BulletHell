// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/BulletHellHUDPresenter.h"

#include "EngineUtils.h"
#include "Entity/Combat/BulletHellHealthComponent.h"
#include "Entity/Fighterjet/PlayerFighterjet.h"
#include "Entity/Item/BulletHellInventoryComponent.h"
#include "Spawner/EnemySpawner.h"
#include "Stage/Gamemode/BulletHellGamemode.h"
#include "UI/BulletHellPlayerHUDWidget.h"

void UBulletHellHUDPresenter::Initialize(APlayerFighterjet* InPlayer, UBulletHellPlayerHUDWidget* InView)
{
	Player = InPlayer;
	View = InView;

	if (!Player || !View)
	{
		return;
	}

	if (UBulletHellHealthComponent* HealthComponent = Player->GetHealthComponent())
	{
		HealthComponent->OnHealthChanged.AddDynamic(this, &UBulletHellHUDPresenter::HandleHealthChanged);
	}

	if (UBulletHellInventoryComponent* InventoryComponent = Player->GetInventoryComponent())
	{
		InventoryComponent->OnInventoryChanged.AddDynamic(this, &UBulletHellHUDPresenter::HandleInventoryChanged);
	}

	for (TActorIterator<AEnemySpawner> It(Player->GetWorld()); It; ++It)
	{
		EnemySpawner = *It;

		EnemySpawner->OnWaveStarted.AddUniqueDynamic(this, &UBulletHellHUDPresenter::HandleWaveChanged);

		const int32 CurrentWave = EnemySpawner->GetCurrentWaveNumber();

		if (CurrentWave > 0)
		{
			View->OnWaveChanged(CurrentWave);
		}
		break;
	}

	if (ABulletHellGamemode* Gamemode = Cast<ABulletHellGamemode>(Player->GetWorld()->GetAuthGameMode()))
	{
		Gamemode->OnScoreChanged.AddDynamic(
			this,
			&UBulletHellHUDPresenter::HandleScoreChanged
		);

		View->OnScoreChanged(Gamemode->GetScore());
	}

	RefreshAll();
}

void UBulletHellHUDPresenter::HandleHealthChanged(UBulletHellHealthComponent* HealthComponent, float CurrentHealth
                                                  , float Delta, AActor* Causer)
{
	if (!View || !HealthComponent)
	{
		return;
	}

	View->OnHealthChanged(CurrentHealth, HealthComponent->GetMaxHealth(), HealthComponent->GetHealthNormalized());
}

void UBulletHellHUDPresenter::HandleInventoryChanged()
{
	if (!View || !Player)
	{
		return;
	}

	const UBulletHellInventoryComponent* InventoryComponent = Player->GetInventoryComponent();
	const int32 ItemSlotCount = InventoryComponent ? InventoryComponent->GetItems().Num() : 0;
	View->OnInventoryChanged(ItemSlotCount);
}

void UBulletHellHUDPresenter::HandleWaveChanged(int32 WaveIndex)
{
	if (!View || !Player)
	{
		return;
	}

	if (View)
	{
		UE_LOG(LogTemp, Warning, TEXT("HUD received wave: %d"), WaveIndex);
		View->OnWaveChanged(WaveIndex);
	}
}

void UBulletHellHUDPresenter::HandleScoreChanged(int32 Score)
{
	if (!View || !Player)
	{
		return;
	}

	if (View)
	{
		View->OnScoreChanged(Score);
	}
}

void UBulletHellHUDPresenter::RefreshAll()
{
	if (!Player || !View)
	{
		return;
	}

	if (UBulletHellHealthComponent* HealthComponent = Player->GetHealthComponent())
	{
		View->OnHealthChanged(
			HealthComponent->GetCurrentHealth(),
			HealthComponent->GetMaxHealth(),
			HealthComponent->GetHealthNormalized());
	}

	HandleInventoryChanged();
}
