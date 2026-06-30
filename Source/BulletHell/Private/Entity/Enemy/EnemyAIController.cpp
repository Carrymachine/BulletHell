// Fill out your copyright notice in the Description page of Project Settings.

#include "Entity/Enemy/EnemyAIController.h"

#include "Entity/Enemy/EnemyFighterjet.h"
#include "Kismet/GameplayStatics.h"

AEnemyAIController::AEnemyAIController()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	ControlledEnemy = Cast<AEnemyFighterjet>(InPawn);
	RefreshTarget();
	UpdateCombatState();
}

void AEnemyAIController::OnUnPossess()
{
	if (ControlledEnemy)
	{
		ControlledEnemy->StopAttack();
		ControlledEnemy->SetCombatTarget(nullptr);
	}

	ControlledEnemy = nullptr;
	CachedTarget = nullptr;

	Super::OnUnPossess();
}

void AEnemyAIController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (ControlledEnemy && ControlledEnemy->IsPooled())
	{
		return;
	}

	const UWorld* World = GetWorld();
	if (World && World->GetTimeSeconds() >= NextTargetRefreshTime)
	{
		RefreshTarget();
	}

	UpdateCombatState();
}

void AEnemyAIController::RefreshTarget()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	CachedTarget = UGameplayStatics::GetPlayerPawn(World, 0);
	NextTargetRefreshTime = World->GetTimeSeconds() + TargetRefreshInterval;
}

void AEnemyAIController::UpdateCombatState()
{
	if (!ControlledEnemy)
	{
		return;
	}

	if (ControlledEnemy->IsPooled() || ControlledEnemy->IsHidden())
	{
		ControlledEnemy->StopAttack();
		ControlledEnemy->SetCombatTarget(nullptr);
		CachedTarget = nullptr;
		return;
	}

	ControlledEnemy->SetCombatTarget(CachedTarget);

	if (CachedTarget)
	{
		// Enemy는 위치 이동 없이 정지한 상태에서 타겟을 바라보고 Projectile 공격만 반복한다.
		ControlledEnemy->StartAttack();
	}
	else
	{
		ControlledEnemy->StopAttack();
	}
}
