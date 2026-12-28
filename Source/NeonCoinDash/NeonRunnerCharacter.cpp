#include "NeonRunnerCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NeonCoinDashGameMode.h"
#include "UObject/ConstructorHelpers.h"

ANeonRunnerCharacter::ANeonRunnerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 88.0f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.0f, 640.0f, 0.0f);
	Move->JumpZVelocity = 620.0f;
	Move->AirControl = 0.45f;
	Move->MaxWalkSpeed = WalkSpeed;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 540.0f;
	CameraBoom->SetRelativeRotation(FRotator(-28.0f, 0.0f, 0.0f));
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bDoCollisionTest = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(RootComponent);
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -10.0f));
	BodyMesh->SetRelativeScale3D(FVector(0.75f, 0.75f, 1.55f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CapsuleMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CapsuleMesh.Succeeded())
	{
		BodyMesh->SetStaticMesh(CapsuleMesh.Object);
	}
}

void ANeonRunnerCharacter::BeginPlay()
{
	Super::BeginPlay();
	SpawnTransform = GetActorTransform();

	if (UMaterialInstanceDynamic* Mat = BodyMesh->CreateDynamicMaterialInstance(0))
	{
		Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.05f, 0.9f, 1.0f, 1.0f));
	}
}

void ANeonRunnerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (HitCooldownRemaining > 0.0f)
	{
		HitCooldownRemaining = FMath::Max(0.0f, HitCooldownRemaining - DeltaSeconds);
	}

	if (GetActorLocation().Z < FallRespawnZ)
	{
		TriggerHazardRespawn();
	}

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		return;
	}

	const bool bRestartDown = PC->IsInputKeyDown(EKeys::R);
	if (bRestartDown && !bWasRestartDown)
	{
		if (UWorld* World = GetWorld())
		{
			if (ANeonCoinDashGameMode* GameMode = World->GetAuthGameMode<ANeonCoinDashGameMode>())
			{
				GameMode->RestartLevel();
				return;
			}
		}
	}
	bWasRestartDown = bRestartDown;

	// Simple mouse-yaw steering while playing
	float MouseDX = 0.0f;
	float MouseDY = 0.0f;
	PC->GetInputMouseDelta(MouseDX, MouseDY);
	if (!FMath::IsNearlyZero(MouseDX))
	{
		AddControllerYawInput(MouseDX * 0.35f);
	}

	float Forward = 0.0f;
	if (PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up)) { Forward += 1.0f; }
	if (PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::Down)) { Forward -= 1.0f; }

	float Right = 0.0f;
	if (PC->IsInputKeyDown(EKeys::D) || PC->IsInputKeyDown(EKeys::Right)) { Right += 1.0f; }
	if (PC->IsInputKeyDown(EKeys::A) || PC->IsInputKeyDown(EKeys::Left)) { Right -= 1.0f; }

	const bool bDash = PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);
	GetCharacterMovement()->MaxWalkSpeed = bDash ? DashSpeed : WalkSpeed;

	if (!FMath::IsNearlyZero(Forward) || !FMath::IsNearlyZero(Right))
	{
		const FRotator YawRot(0.0f, PC->GetControlRotation().Yaw, 0.0f);
		const FVector ForwardDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
		const FVector RightDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
		AddMovementInput(ForwardDir, Forward);
		AddMovementInput(RightDir, Right);
	}

	const bool bJumpDown = PC->IsInputKeyDown(EKeys::SpaceBar);
	if (bJumpDown && !bWasJumpDown)
	{
		Jump();
	}
	else if (!bJumpDown && bWasJumpDown)
	{
		StopJumping();
	}
	bWasJumpDown = bJumpDown;
}

bool ANeonRunnerCharacter::TriggerHazardRespawn()
{
	if (HitCooldownRemaining > 0.0f)
	{
		return false;
	}

	HitCooldownRemaining = 0.85f;
	SetActorTransform(SpawnTransform, false, nullptr, ETeleportType::TeleportPhysics);
	GetCharacterMovement()->StopMovementImmediately();
	return true;
}
