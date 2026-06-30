// Fill out your copyright notice in the Description page of Project Settings.


#include "Entity/Weapon/Projectile/ProjectileBase.h"

#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/Engine.h"
#include "Entity/Fighterjet/PlayerFighterjet.h"
#include "Entity/Interface/Attackable.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Pooling/BulletHellPoolableComponent.h"
#include "Pooling/BulletHellPoolSubsystem.h"

// Sets default values
AProjectileBase::AProjectileBase()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	CollisionComponent = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComponent"));
	SetRootComponent(CollisionComponent);

	CollisionComponent->InitSphereRadius(12.f);
	CollisionComponent->SetCollisionProfileName(TEXT("Projectile"));
	CollisionComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CollisionComponent->SetNotifyRigidBodyCollision(true);
	CollisionComponent->OnComponentHit.AddDynamic(this, &AProjectileBase::OnProjectileHit);

	VisualMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	VisualMeshComponent->SetupAttachment(CollisionComponent);
	VisualMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	VisualMeshComponent->SetHiddenInGame(true);


	ProjectileMovementComponent = CreateDefaultSubobject<UProjectileMovementComponent>(
		TEXT("ProjectileMovementComponent"));
	ProjectileMovementComponent->InitialSpeed = Speed;
	ProjectileMovementComponent->MaxSpeed = Speed;
	ProjectileMovementComponent->ProjectileGravityScale = 0.f;
	ProjectileMovementComponent->bRotationFollowsVelocity = true;
	ProjectileMovementComponent->bAutoActivate = false;

	PoolableComponent = CreateDefaultSubobject<UBulletHellPoolableComponent>(TEXT("PoolableComponent"));
}

// Called when the game starts or when spawned
void AProjectileBase::BeginPlay()
{
	DeactivateProjectileForPool();
	Super::BeginPlay();

	DeactivateProjectileForPool();
}

void AProjectileBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AProjectileBase::HandleAcquireFromPool()
{
	DeactivateProjectileForPool();
}

void AProjectileBase::HandleReturnToPool()
{
	DeactivateProjectileForPool();
}

void AProjectileBase::DeactivateProjectileForPool()
{
	// 풀에 들어간 Projectile은 BP 자식 컴포넌트의 AutoActivate 여부와 관계없이
	// 발사 초기화 전까지 이동, 충돌, 렌더, Niagara를 모두 끈 상태로 유지한다.
	bIsReturningToPool = true;
	bIsProjectileInitialized = false;
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(LifeTimerHandle);
	}

	if (ProjectileMovementComponent)
	{
		ProjectileMovementComponent->bAutoActivate = false;
		ProjectileMovementComponent->StopMovementImmediately();
		ProjectileMovementComponent->Velocity = FVector::ZeroVector;
		ProjectileMovementComponent->SetUpdatedComponent(nullptr);
		ProjectileMovementComponent->Deactivate();
		ProjectileMovementComponent->SetComponentTickEnabled(false);
	}

	TArray<UPrimitiveComponent*> PrimitiveComponents;
	GetComponents<UPrimitiveComponent>(PrimitiveComponents);
	for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
	{
		if (!PrimitiveComponent)
		{
			continue;
		}

		PrimitiveComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		PrimitiveComponent->SetHiddenInGame(true);
		PrimitiveComponent->SetComponentTickEnabled(false);
	}

	TArray<UNiagaraComponent*> NiagaraComponents;
	GetComponents<UNiagaraComponent>(NiagaraComponents);
	for (UNiagaraComponent* NiagaraComponent : NiagaraComponents)
	{
		if (!NiagaraComponent)
		{
			continue;
		}

		NiagaraComponent->SetAutoActivate(false);
		NiagaraComponent->DeactivateImmediate();
		NiagaraComponent->SetHiddenInGame(true);
		NiagaraComponent->SetComponentTickEnabled(false);
	}
}

void AProjectileBase::InitializeProjectile(
	AActor* InOwnerActor,
	APawn* InInstigatorPawn,
	FVector Direction,
	float InDamage,
	float InSpeed
)
{
	bIsReturningToPool = false;
	bIsProjectileInitialized = true;
	SetOwner(InOwnerActor);
	SetInstigator(InInstigatorPawn);

	Damage = InDamage;
	Speed = InSpeed;

	const FVector SafeDirection = Direction.GetSafeNormal();
	const FVector FireDirection = SafeDirection.IsNearlyZero() ? GetActorForwardVector() : SafeDirection;

	SetActorRotation(FireDirection.Rotation());

	ActivateProjectileForFire(FireDirection);
	StartLifeTimer();
}

void AProjectileBase::ActivateProjectileForFire(const FVector& FireDirection)
{
	// 풀에서 꺼낸 뒤 InitializeProjectile을 통과한 순간에만 발사체 시각 요소와
	// MovementComponent를 다시 켠다. 충돌은 Projectile 루트에만 복구한다.
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);

	TArray<UPrimitiveComponent*> PrimitiveComponents;
	GetComponents<UPrimitiveComponent>(PrimitiveComponents);
	for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
	{
		if (!PrimitiveComponent)
		{
			continue;
		}

		PrimitiveComponent->SetHiddenInGame(false);
		PrimitiveComponent->SetComponentTickEnabled(true);
		if (PrimitiveComponent != CollisionComponent)
		{
			PrimitiveComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}

	if (CollisionComponent)
	{
		CollisionComponent->SetCollisionProfileName(TEXT("Projectile"));
		CollisionComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}

	if (VisualMeshComponent)
	{
		VisualMeshComponent->SetHiddenInGame(false);
	}

	if (ProjectileMovementComponent)
	{
		ProjectileMovementComponent->SetUpdatedComponent(CollisionComponent);
		ProjectileMovementComponent->InitialSpeed = Speed;
		ProjectileMovementComponent->MaxSpeed = Speed;
		ProjectileMovementComponent->Velocity = FireDirection * Speed;
		ProjectileMovementComponent->SetComponentTickEnabled(true);
		ProjectileMovementComponent->Activate(true);
	}

	TArray<UNiagaraComponent*> NiagaraComponents;
	GetComponents<UNiagaraComponent>(NiagaraComponents);
	for (UNiagaraComponent* NiagaraComponent : NiagaraComponents)
	{
		if (!NiagaraComponent)
		{
			continue;
		}

		NiagaraComponent->SetHiddenInGame(false);
		NiagaraComponent->SetComponentTickEnabled(true);
		NiagaraComponent->Activate(true);
	}
}

void AProjectileBase::OnProjectileHit(UPrimitiveComponent* HitComponent, AActor* OtherActor
                                      , UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (bIsReturningToPool || !bIsProjectileInitialized || IsHidden())
	{
		return;
	}

	if (!OtherActor || OtherActor == this || OtherActor == GetOwner())
	{
		return;
	}

	if (Cast<APlayerFighterjet>(GetInstigator()))
	{
		const FString HitMessage = FString::Printf(
			TEXT("PlayerProjectile Hit: %s / Damage: %.1f"),
			*GetNameSafe(OtherActor),
			Damage);

		UE_LOG(LogTemp, Warning, TEXT("%s"), *HitMessage);

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Green, HitMessage);
		}
	}

	if (OtherActor->GetClass()->ImplementsInterface(UAttackable::StaticClass()))
	{
		HitVFXFunction(Hit.ImpactPoint, Hit.ImpactNormal.Rotation());
		IAttackable::Execute_ReceiveAttack(
			OtherActor,
			Damage,
			GetInstigator(),
			this
		);
	}
	else
	{
		HitVFXFunction(Hit.ImpactPoint, Hit.ImpactNormal.Rotation());
		UGameplayStatics::ApplyDamage(
			OtherActor,
			Damage,
			GetInstigatorController(),
			this,
			UDamageType::StaticClass()
		);
	}

	if (bDestoryOnHit)
	{
		ReturnToPoolOrDestroy();
	}
}

void AProjectileBase::StartLifeTimer()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		SetLifeSpan(LifeSeconds);
		return;
	}

	SetLifeSpan(0.0f);
	World->GetTimerManager().ClearTimer(LifeTimerHandle);
	if (LifeSeconds > 0.0f)
	{
		World->GetTimerManager().SetTimer(
			LifeTimerHandle,
			this,
			&AProjectileBase::ReturnToPoolOrDestroy,
			LifeSeconds,
			false);
	}
}

void AProjectileBase::ReturnToPoolOrDestroy()
{
	if (bIsReturningToPool)
	{
		return;
	}

	bIsReturningToPool = true;

	UWorld* World = GetWorld();
	if (!World)
	{
		Destroy();
		return;
	}

	World->GetTimerManager().ClearTimer(LifeTimerHandle);
	if (UBulletHellPoolSubsystem* PoolSubsystem = World->GetSubsystem<UBulletHellPoolSubsystem>())
	{
		PoolSubsystem->ReturnActorToPool(this);
		return;
	}

	Destroy();
}

void AProjectileBase::HitVFXFunction(FVector HitLocation, FRotator HitRotation)
{
	if (!HitVFX)
	{
		return;
	}

	UWorld* World = GetWorld();

	if (!World)
	{
		return;
	}

	UNiagaraComponent* SpawnedHitVFX = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		World,
		HitVFX,
		HitLocation,
		HitRotation,
		FVector(1.f, 1.f, 1.f)
	);

	if (!SpawnedHitVFX || HitVFXLifetime <= 0.f)
	{
		return;
	}

	SpawnedHitVFX->SetAutoDestroy(true);

	FTimerHandle DestroyVFXTimerHandle;

	TWeakObjectPtr<UNiagaraComponent> WeakHitVFX = SpawnedHitVFX;

	World->GetTimerManager().SetTimer(
		DestroyVFXTimerHandle,
		FTimerDelegate::CreateLambda([WeakHitVFX]()
		{
			if (WeakHitVFX.IsValid())
			{
				WeakHitVFX->DestroyComponent();
			}
		}),
		HitVFXLifetime,
		false
	);
}
