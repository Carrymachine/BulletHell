// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StageCameraActor.generated.h"

class UCameraComponent;
class USceneComponent;

UCLASS(Blueprintable)
class BULLETHELL_API AStageCameraActor : public AActor
{
	GENERATED_BODY()

public:
	AStageCameraActor();

	UFUNCTION(BlueprintPure, Category = "Stage|Camera")
	UCameraComponent* GetStageCamera() const { return StageCamera; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stage|Camera")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stage|Camera")
	TObjectPtr<UCameraComponent> StageCamera;
};
