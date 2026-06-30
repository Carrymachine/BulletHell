// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Pooling/BulletHellPoolable.h"
#include "BulletHellItemActor.generated.h"

class APlayerFighterjet;
class UBulletHellItemData;
class UBulletHellPoolableComponent;
class USceneComponent;
class USphereComponent;
class UStaticMeshComponent;

UCLASS()
class BULLETHELL_API ABulletHellItemActor : public AActor, public IBulletHellPoolable
{
	GENERATED_BODY()

public:
	ABulletHellItemActor();
	virtual void HandleAcquireFromPool() override;
	virtual void HandleReturnToPool() override;

	UFUNCTION(BlueprintCallable, Category = "Bullet Hell|Item")
	bool Pickup(APlayerFighterjet* Picker);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Item")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Item")
	TObjectPtr<USphereComponent> PickupCollisionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Item")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Item")
	TObjectPtr<UBulletHellPoolableComponent> PoolableComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Item")
	TObjectPtr<UBulletHellItemData> ItemData;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Item", meta = (ClampMin = "1"))
	int32 Quantity = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Item")
	bool bDestroyOnPickup = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet Hell|Item", meta = (ClampMin = "1.0"))
	float PickupRadius = 120.0f;

	UFUNCTION(BlueprintNativeEvent, Category = "Bullet Hell|Item")
	bool ApplyItemEffect(APlayerFighterjet* Picker);

	UFUNCTION()
	void HandlePickupBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);
};
