// Fill out your copyright notice in the Description page of Project Settings.

#include "Stage/Gamemode/BulletHellMainMenuGameMode.h"

#include "GameFramework/PlayerController.h"
#include "UI/BulletHellMainMenuHUD.h"

ABulletHellMainMenuGameMode::ABulletHellMainMenuGameMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = APlayerController::StaticClass();
	HUDClass = ABulletHellMainMenuHUD::StaticClass();
}
