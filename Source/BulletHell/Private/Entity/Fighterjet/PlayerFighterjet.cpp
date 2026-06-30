// Fill out your copyright notice in the Description page of Project Settings.


#include "Entity/Fighterjet/PlayerFighterjet.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Entity/Combat/BulletHellHealthComponent.h"
#include "Entity/Fighterjet/Component/FighterjetAimComponent.h"
#include "Entity/Fighterjet/Component/FighterjetAttackComponent.h"
#include "Entity/Fighterjet/Component/FighterjetMovementComponent.h"
#include "Entity/Item/BulletHellInventoryComponent.h"
#include "Entity/Weapon/ProjectileWeapon.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Entity/Interface/Attacker.h"
#include "InputAction.h"
#include "InputActionValue.h"

// Sets default values
APlayerFighterjet::APlayerFighterjet()
{
	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationYaw = false;

	CollisionComponent = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CollisionComponent"));
	SetRootComponent(CollisionComponent);
	CollisionComponent->InitCapsuleSize(80.0f, 80.0f);
	CollisionComponent->SetCollisionProfileName(TEXT("Pawn"));
	CollisionComponent->SetEnableGravity(false);

	VisualMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VisualMeshComponent"));
	VisualMeshComponent->SetupAttachment(CollisionComponent);
	VisualMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	MuzzleComponent = CreateDefaultSubobject<USceneComponent>(TEXT("MuzzleComponent"));
	MuzzleComponent->SetupAttachment(VisualMeshComponent);
	MuzzleComponent->SetRelativeLocation(FVector(220.0f, 0.0f, 0.0f));

	ShieldCollisionComponent = CreateDefaultSubobject<USphereComponent>(TEXT("ShieldCollisionComponent"));
	ShieldCollisionComponent->SetupAttachment(CollisionComponent);
	ShieldCollisionComponent->InitSphereRadius(ShieldRadius);
	ShieldCollisionComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ShieldCollisionComponent->SetCollisionObjectType(ECC_WorldDynamic);
	ShieldCollisionComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	ShieldCollisionComponent->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	ShieldCollisionComponent->SetGenerateOverlapEvents(false);

	SpringArmComponent = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArmComponent"));
	SpringArmComponent->SetupAttachment(CollisionComponent);
	SpringArmComponent->TargetArmLength = CameraArmLength;
	SpringArmComponent->SocketOffset = BaseCameraSocketOffset;
	SpringArmComponent->SetRelativeRotation(BaseCameraRelativeRotation);
	SpringArmComponent->bUsePawnControlRotation = bCameraUsesPawnControlRotation;
	SpringArmComponent->bInheritPitch = bCameraInheritsPitch;
	SpringArmComponent->bInheritYaw = bCameraInheritsYaw;
	SpringArmComponent->bInheritRoll = bCameraInheritsRoll;
	SpringArmComponent->bEnableCameraLag = true;
	SpringArmComponent->CameraLagSpeed = CameraLagSpeed;
	SpringArmComponent->bEnableCameraRotationLag = true;
	SpringArmComponent->CameraRotationLagSpeed = CameraRotationLagSpeed;

	CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("CameraComponent"));
	CameraComponent->SetupAttachment(SpringArmComponent, USpringArmComponent::SocketName);
	CameraComponent->bUsePawnControlRotation = false;
	CameraComponent->SetFieldOfView(CameraFOV);

	FighterjetMovementComponent = CreateDefaultSubobject<UFighterjetMovementComponent>(
		TEXT("FighterjetMovementComponent"));
	FighterjetMovementComponent->SetUpdatedComponent(CollisionComponent);

	FighterjetAimComponent = CreateDefaultSubobject<UFighterjetAimComponent>(TEXT("FighterjetAimComponent"));
	FighterjetAttackComponent = CreateDefaultSubobject<UFighterjetAttackComponent>(TEXT("FighterjetAttackComponent"));
	HealthComponent = CreateDefaultSubobject<UBulletHellHealthComponent>(TEXT("HealthComponent"));
	InventoryComponent = CreateDefaultSubobject<UBulletHellInventoryComponent>(TEXT("InventoryComponent"));
}

UPawnMovementComponent* APlayerFighterjet::GetMovementComponent() const
{
	return FighterjetMovementComponent;
}

// Called when the game starts or when spawned
void APlayerFighterjet::BeginPlay()
{
	Super::BeginPlay();

	UpdateShieldCollisionState();
}

// Called every frame
void APlayerFighterjet::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateVisualBankAndCamera(DeltaTime);
}

// Called to bind functionality to input
void APlayerFighterjet::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<
				UEnhancedInputLocalPlayerSubsystem>())
			{
				if (FighterjetInputMappingContext)
				{
					Subsystem->AddMappingContext(FighterjetInputMappingContext, InputMappingPriority);
				}
			}
		}
	}

	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EnhancedInputComponent)
	{
		return;
	}

	if (LookInputAction)
	{
		EnhancedInputComponent->BindAction(LookInputAction, ETriggerEvent::Triggered, this
		                                   , &APlayerFighterjet::HandleLookInput);
		EnhancedInputComponent->BindAction(LookInputAction, ETriggerEvent::Completed, this
		                                   , &APlayerFighterjet::ClearLookInput);
		EnhancedInputComponent->BindAction(LookInputAction, ETriggerEvent::Canceled, this
		                                   , &APlayerFighterjet::ClearLookInput);
	}

	if (FireInputAction)
	{
		EnhancedInputComponent->BindAction(FireInputAction, ETriggerEvent::Started, this
		                                   , &APlayerFighterjet::HandleFireStarted);
		EnhancedInputComponent->BindAction(FireInputAction, ETriggerEvent::Completed, this
		                                   , &APlayerFighterjet::HandleFireCompleted);
		EnhancedInputComponent->BindAction(FireInputAction, ETriggerEvent::Canceled, this
		                                   , &APlayerFighterjet::HandleFireCompleted);
	}
}

void APlayerFighterjet::SetMoveInput(FVector2D MoveInput)
{
	SetSteeringInput(MoveInput.Y);
}

void APlayerFighterjet::SetSteeringInput(float Value)
{
	if (FighterjetMovementComponent)
	{
		FighterjetMovementComponent->AddSteeringInput(Value);
	}
}

void APlayerFighterjet::SetLookInput(FVector2D Value)
{
	LookInput = Value;
}

void APlayerFighterjet::SetFlightPitch(float Pitch)
{
	if (FighterjetMovementComponent)
	{
		FighterjetMovementComponent->SetFlightPitch(Pitch);
	}
}

void APlayerFighterjet::SetFlightRotation(FRotator Rotation)
{
	if (FighterjetMovementComponent)
	{
		FighterjetMovementComponent->SetFlightRotation(Rotation);
	}
}

void APlayerFighterjet::SetFlightControlInput(FVector2D Value)
{
	if (FighterjetMovementComponent)
	{
		FighterjetMovementComponent->SetFlightControlInput(Value);
	}
}

void APlayerFighterjet::SetAimFromViewRay(const FVector& RayOrigin, const FVector& RayDirection)
{
	if (FighterjetAimComponent)
	{
		FighterjetAimComponent->SetAimFromViewRay(RayOrigin, RayDirection);
	}
}

void APlayerFighterjet::StartAttack()
{
	if (FighterjetAttackComponent)
	{
		IAttacker::Execute_StartAttack(FighterjetAttackComponent);
	}
}

void APlayerFighterjet::StopAttack()
{
	if (FighterjetAttackComponent)
	{
		IAttacker::Execute_StopAttack(FighterjetAttackComponent);
	}
}

bool APlayerFighterjet::DealDamage(AActor* TargetActor, float DamageAmount)
{
	if (!TargetActor || DamageAmount <= 0.0f)
	{
		return false;
	}

	UGameplayStatics::ApplyDamage(TargetActor, DamageAmount, GetController(), this, UDamageType::StaticClass());
	return true;
}

bool APlayerFighterjet::ApplyProjectilePowerup(const TArray<int32>& ProjectileCountSequence)
{
	// 현재 장착된 무기가 ProjectileWeapon일 때만 발사 갈래 수를 단계적으로 올린다.
	// 아이템은 플레이어에게 요청만 하고, 실제 ProjectileCount 변경 규칙은 무기 클래스가 담당한다.
	if (!FighterjetAttackComponent)
	{
		return false;
	}

	UProjectileWeapon* ProjectileWeapon = Cast<UProjectileWeapon>(FighterjetAttackComponent->GetCurrentWeapon());
	if (!ProjectileWeapon)
	{
		return false;
	}

	ProjectileWeapon->AdvanceProjectileCount(ProjectileCountSequence);
	return true;
}

bool APlayerFighterjet::ActivateShield(int32 HitCount)
{
	ShieldHitsRemaining = FMath::Clamp(HitCount, 1, FMath::Max(MaxShieldHits, 1));
	UpdateShieldCollisionState();
	return true;
}

bool APlayerFighterjet::ConsumeShieldHit(AActor* DamageCauser)
{
	if (ShieldHitsRemaining <= 0)
	{
		return false;
	}

	--ShieldHitsRemaining;
	UpdateShieldCollisionState();
	return true;
}

void APlayerFighterjet::ReceiveAttack_Implementation(float Damage, AActor* DamageInstigator, AActor* DamageCauser)
{
	if (ConsumeShieldHit(DamageCauser ? DamageCauser : DamageInstigator))
	{
		return;
	}

	if (HealthComponent)
	{
		HealthComponent->ApplyDamage(Damage, DamageCauser ? DamageCauser : DamageInstigator);
	}
}

void APlayerFighterjet::IsAlive_Implementation() const
{
}

bool APlayerFighterjet::CanBeAttacked_Implementation() const
{
	return HealthComponent && HealthComponent->IsAlive();
}

void APlayerFighterjet::UpdateVisualBankAndCamera(float DeltaTime)
{
	const float CurrentAimSideAlpha = GetAimSideAlpha();

	if (VisualMeshComponent)
	{
		const FRotator CurrentMeshRotation = VisualMeshComponent->GetRelativeRotation();
		const float TargetRoll = -CurrentAimSideAlpha * MaxBankRoll;
		const float NewRoll = FMath::FInterpTo(CurrentMeshRotation.Roll, TargetRoll, DeltaTime, BankInterpSpeed);
		VisualMeshComponent->SetRelativeRotation(FRotator(CurrentMeshRotation.Pitch, CurrentMeshRotation.Yaw, NewRoll));
	}

	if (SpringArmComponent)
	{
		SpringArmComponent->TargetArmLength = CameraArmLength;
		SpringArmComponent->SetRelativeRotation(BaseCameraRelativeRotation);
		SpringArmComponent->bUsePawnControlRotation = bCameraUsesPawnControlRotation;
		SpringArmComponent->bInheritPitch = bCameraInheritsPitch;
		SpringArmComponent->bInheritYaw = bCameraInheritsYaw;
		SpringArmComponent->bInheritRoll = bCameraInheritsRoll;
		SpringArmComponent->CameraLagSpeed = CameraLagSpeed;
		SpringArmComponent->CameraRotationLagSpeed = CameraRotationLagSpeed;

		FVector TargetSocketOffset = BaseCameraSocketOffset;
		TargetSocketOffset.Y += CurrentAimSideAlpha * AimSideCameraOffset;
		SpringArmComponent->SocketOffset = FMath::VInterpTo(SpringArmComponent->SocketOffset, TargetSocketOffset
		                                                    , DeltaTime, CameraOffsetInterpSpeed);
	}

	if (CameraComponent)
	{
		CameraComponent->SetFieldOfView(CameraFOV);
	}
}

void APlayerFighterjet::MoveHorizontal(float Value)
{
	SetSteeringInput(Value);
}

void APlayerFighterjet::MoveVertical(float Value)
{
	SetSteeringInput(Value);
}

void APlayerFighterjet::HandleLookInput(const FInputActionValue& Value)
{
	SetLookInput(Value.Get<FVector2D>());
}

void APlayerFighterjet::ClearLookInput(const FInputActionValue& Value)
{
	SetLookInput(FVector2D::ZeroVector);
}

void APlayerFighterjet::HandleFireStarted(const FInputActionValue& Value)
{
	StartAttack();
}

void APlayerFighterjet::HandleFireCompleted(const FInputActionValue& Value)
{
	StopAttack();
}

void APlayerFighterjet::UpdateShieldCollisionState()
{
	if (!ShieldCollisionComponent)
	{
		return;
	}

	const bool bShieldActive = ShieldHitsRemaining > 0;
	ShieldCollisionComponent->SetSphereRadius(ShieldRadius);
	ShieldCollisionComponent->SetGenerateOverlapEvents(bShieldActive);
	ShieldCollisionComponent->SetCollisionEnabled(
		bShieldActive ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}
