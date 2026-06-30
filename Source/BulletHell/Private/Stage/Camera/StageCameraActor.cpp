// Fill out your copyright notice in the Description page of Project Settings.

#include "Stage/Camera/StageCameraActor.h"

#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"

AStageCameraActor::AStageCameraActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	StageCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("StageCamera"));
	StageCamera->SetupAttachment(SceneRoot);
	StageCamera->SetRelativeLocation(FVector(-1200.0f, 0.0f, 800.0f));
	StageCamera->SetRelativeRotation(FRotator(-35.0f, 0.0f, 0.0f));
	StageCamera->SetFieldOfView(80.0f);
}
