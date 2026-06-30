// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "BulletHellGamemode.generated.h"

class APlayerController;
class AStageCameraActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBulletHellPlayerScore, int32, Score);

UCLASS()
class BULLETHELL_API ABulletHellGamemode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ABulletHellGamemode();

	virtual void BeginPlay() override;
	virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId
	                      , FString& ErrorMessage) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;

	UFUNCTION(BlueprintPure, Category = "Bullet Hell|Players")
	int32 GetMaxPlayerCount() const;

	UFUNCTION(BlueprintPure, Category = "Bullet Hell|Players")
	int32 GetCurrentPlayerCount() const;

	UFUNCTION(BlueprintPure, Category = "Bullet Hell|Players")
	bool CanAcceptMorePlayers() const;

	UFUNCTION(BlueprintCallable, Category = "Bullet Hell|Players")
	APlayerController* TryCreateLocalPlayer(int32 ControllerId = -1);

	UFUNCTION(BlueprintCallable, Category = "Bullet Hell|Score")
	void IncreaseScore();

	UFUNCTION(BlueprintCallable, Category = "Bullet Hell|Score")
	int32 GetScore() const { return this->Score; }

	UPROPERTY(BlueprintAssignable, Category = "Bullet Hell|Score")
	FBulletHellPlayerScore OnScoreChanged;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Players"
		, meta = (ClampMin = "1", ClampMax = "2", UIMin = "1", UIMax = "2"))
	int32 MaxPlayerCount = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Players")
	bool bAutoCreateSecondLocalPlayer = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Camera")
	bool bDisableSplitScreen = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Camera")
	bool bUseSharedStageCamera = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Score")
	int32 Score = 0;

private:
	AStageCameraActor* GetStageCamera();
	void ApplySharedCamera(APlayerController* PlayerController);
	int32 GetClampedMaxPlayerCount() const;
};
