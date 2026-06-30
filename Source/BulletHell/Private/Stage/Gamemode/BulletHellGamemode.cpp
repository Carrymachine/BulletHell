// Fill out your copyright notice in the Description page of Project Settings.


#include "Stage/Gamemode/BulletHellGamemode.h"

#include "EngineUtils.h"
#include "Entity/Fighterjet/PlayerFighterjet.h"
#include "Entity/Fighterjet/PlayerFighterjetController.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UI/BulletHellGameplayHUD.h"

ABulletHellGamemode::ABulletHellGamemode()
{
	DefaultPawnClass = APlayerFighterjet::StaticClass();
	PlayerControllerClass = APlayerFighterjetController::StaticClass();
	HUDClass = ABulletHellGameplayHUD::StaticClass();
}

void ABulletHellGamemode::BeginPlay()
{
	Super::BeginPlay();

	if (bDisableSplitScreen)
	{
		UGameplayStatics::SetForceDisableSplitscreen(this, true);
	}

	if (bAutoCreateSecondLocalPlayer)
	{
		TryCreateLocalPlayer();
	}
}

void ABulletHellGamemode::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId
                                   , FString& ErrorMessage)
{
	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);

	if (!ErrorMessage.IsEmpty())
	{
		return;
	}

	if (!CanAcceptMorePlayers())
	{
		ErrorMessage = FString::Printf(TEXT("This stage supports up to %d players."), GetClampedMaxPlayerCount());
	}
}

void ABulletHellGamemode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
}

void ABulletHellGamemode::Logout(AController* Exiting)
{
	Super::Logout(Exiting);
}

int32 ABulletHellGamemode::GetMaxPlayerCount() const
{
	return GetClampedMaxPlayerCount();
}

int32 ABulletHellGamemode::GetCurrentPlayerCount() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0;
	}

	int32 PlayerCount = 0;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		if (It->Get())
		{
			++PlayerCount;
		}
	}

	return PlayerCount;
}

bool ABulletHellGamemode::CanAcceptMorePlayers() const
{
	return GetCurrentPlayerCount() < GetClampedMaxPlayerCount();
}

APlayerController* ABulletHellGamemode::TryCreateLocalPlayer(int32 ControllerId)
{
	if (!CanAcceptMorePlayers())
	{
		return nullptr;
	}

	APlayerController* NewPlayer = UGameplayStatics::CreatePlayer(this, ControllerId, true);

	return NewPlayer;
}


void ABulletHellGamemode::ApplySharedCamera(APlayerController* PlayerController)
{
	if (!PlayerController)
	{
	}
}

int32 ABulletHellGamemode::GetClampedMaxPlayerCount() const
{
	return FMath::Clamp(MaxPlayerCount, 1, 2);
}


void ABulletHellGamemode::IncreaseScore()
{
	Score += 10;
}
