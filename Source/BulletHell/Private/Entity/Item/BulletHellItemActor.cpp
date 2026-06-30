// Fill out your copyright notice in the Description page of Project Settings.

#include "Entity/Item/BulletHellItemActor.h"

#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Entity/Fighterjet/PlayerFighterjet.h"
#include "Entity/Item/BulletHellInventoryComponent.h"
#include "Pooling/BulletHellPoolableComponent.h"
#include "Pooling/BulletHellPoolSubsystem.h"

ABulletHellItemActor::ABulletHellItemActor()
{
	PrimaryActorTick.bCanEverTick = false;

	// 아이템은 Mesh가 아니라 별도 Sphere Collision으로만 습득 판정을 처리한다.
	// Mesh는 추후 외형 교체를 쉽게 하려고 충돌을 완전히 끈 시각 요소로 둔다.
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	PickupCollisionComponent = CreateDefaultSubobject<USphereComponent>(TEXT("PickupCollisionComponent"));
	PickupCollisionComponent->SetupAttachment(SceneRoot);
	PickupCollisionComponent->InitSphereRadius(PickupRadius);
	PickupCollisionComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickupCollisionComponent->SetCollisionObjectType(ECC_WorldDynamic);
	PickupCollisionComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	PickupCollisionComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PickupCollisionComponent->SetGenerateOverlapEvents(true);
	PickupCollisionComponent->OnComponentBeginOverlap.AddDynamic(this, &ABulletHellItemActor::HandlePickupBeginOverlap);

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	MeshComponent->SetupAttachment(SceneRoot);
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	PoolableComponent = CreateDefaultSubobject<UBulletHellPoolableComponent>(TEXT("PoolableComponent"));
}

void ABulletHellItemActor::HandleAcquireFromPool()
{
	if (PickupCollisionComponent)
	{
		PickupCollisionComponent->SetSphereRadius(PickupRadius);
		PickupCollisionComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		PickupCollisionComponent->SetGenerateOverlapEvents(true);
	}

	if (MeshComponent)
	{
		MeshComponent->SetHiddenInGame(false);
	}
}

void ABulletHellItemActor::HandleReturnToPool()
{
	if (PickupCollisionComponent)
	{
		PickupCollisionComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		PickupCollisionComponent->SetGenerateOverlapEvents(false);
	}
}

bool ABulletHellItemActor::Pickup(APlayerFighterjet* Picker)
{
	// 베이스 아이템은 효과 적용 후 풀로 되돌아가는 흐름만 담당한다.
	// 실제 효과는 ItemData 저장 또는 하위 클래스의 ApplyItemEffect에서 결정된다.
	if (!Picker)
	{
		return false;
	}

	if (!ApplyItemEffect(Picker))
	{
		return false;
	}

	if (bDestroyOnPickup)
	{
		bool bReturnedToPool = false;
		if (UWorld* World = GetWorld())
		{
			if (UBulletHellPoolSubsystem* PoolSubsystem = World->GetSubsystem<UBulletHellPoolSubsystem>())
			{
				PoolSubsystem->ReturnActorToPool(this);
				bReturnedToPool = true;
			}
		}

		if (!bReturnedToPool)
		{
			Destroy();
		}
	}

	return true;
}

bool ABulletHellItemActor::ApplyItemEffect_Implementation(APlayerFighterjet* Picker)
{
	if (!Picker || !ItemData)
	{
		return false;
	}

	UBulletHellInventoryComponent* Inventory = Picker->GetInventoryComponent();
	return Inventory && Inventory->AddItem(ItemData, Quantity);
}

void ABulletHellItemActor::HandlePickupBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	APlayerFighterjet* Picker = Cast<APlayerFighterjet>(OtherActor);
	if (!Picker)
	{
		return;
	}

	Pickup(Picker);
}
