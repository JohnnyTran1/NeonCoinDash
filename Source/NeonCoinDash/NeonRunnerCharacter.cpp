#include "NeonRunnerCharacter.h"

#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NeonCoinDashGameMode.h"
#include "NeonCoinDashHUD.h"
#include "UObject/ConstructorHelpers.h"

ANeonRunnerCharacter::ANeonRunnerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	// Must keep ticking while paused so Escape can unpause and menu buttons work reliably.
	PrimaryActorTick.bTickEvenWhenPaused = true;

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 88.0f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.0f, 640.0f, 0.0f);
	Move->JumpZVelocity = 640.0f;
	Move->AirControl = 0.5f;
	Move->MaxWalkSpeed = WalkSpeed;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 460.0f;
	CameraBoom->SocketOffset = FVector(0.0f, 0.0f, 55.0f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bDoCollisionTest = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Align skeletal mesh inside capsule for human Mannequin proportions
	GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -88.0f));
	GetMesh()->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));

	FallbackBodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FallbackBodyMesh"));
	FallbackBodyMesh->SetupAttachment(RootComponent);
	FallbackBodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FallbackBodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -10.0f));
	FallbackBodyMesh->SetRelativeScale3D(FVector(0.65f, 0.65f, 1.5f));
	FallbackBodyMesh->SetVisibility(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		FallbackBodyMesh->SetStaticMesh(CubeMesh.Object);
	}
}

void ANeonRunnerCharacter::BeginPlay()
{
	Super::BeginPlay();
	SpawnTransform = GetActorTransform();

	// Load animated human Mannequin (Manny) mesh + unarmed locomotion AnimBP
	bool bLoadedHuman = false;
	if (USkeletalMesh* HumanMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple")))
	{
		GetMesh()->SetSkeletalMeshAsset(HumanMesh);
		if (UClass* AnimClass = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C")))
		{
			GetMesh()->SetAnimInstanceClass(AnimClass);
		}
		FallbackBodyMesh->SetVisibility(false);
		bLoadedHuman = true;
	}

	if (!bLoadedHuman)
	{
		FallbackBodyMesh->SetVisibility(true);
		if (UMaterialInstanceDynamic* Mat = FallbackBodyMesh->CreateDynamicMaterialInstance(0))
		{
			Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.05f, 0.9f, 1.0f, 1.0f));
		}
	}

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->ViewPitchMin = MinViewPitch;
			PC->PlayerCameraManager->ViewPitchMax = MaxViewPitch;
		}
	}
}

void ANeonRunnerCharacter::SetSpawnPoint(const FVector& Location, const FRotator& Rotation)
{
	SpawnTransform = FTransform(Rotation, Location, FVector::OneVector);
}

void ANeonRunnerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	APlayerController* PC = Cast<APlayerController>(GetController());
	ANeonCoinDashGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<ANeonCoinDashGameMode>() : nullptr;
	if (!PC || !GameMode)
	{
		return;
	}

	// Escape (or P) toggles the pause menu even while paused
	const bool bPauseDown = PC->IsInputKeyDown(EKeys::Escape) || PC->IsInputKeyDown(EKeys::P);
	if (bPauseDown && !bWasPauseDown)
	{
		GameMode->TogglePause();
	}
	bWasPauseDown = bPauseDown;

	// While paused, route left mouse clicks to HUD pause menu buttons and skip movement/camera
	if (GameMode->IsGamePaused())
	{
		const bool bLeftDown = PC->IsInputKeyDown(EKeys::LeftMouseButton);
		if (bLeftDown && !bWasLeftClickDown)
		{
			float MouseX = 0.0f;
			float MouseY = 0.0f;
			if (PC->GetMousePosition(MouseX, MouseY))
			{
				if (ANeonCoinDashHUD* HUD = Cast<ANeonCoinDashHUD>(PC->GetHUD()))
				{
					HUD->HandleMenuClick(MouseX, MouseY, GameMode);
				}
			}
		}
		bWasLeftClickDown = bLeftDown;
		return;
	}
	bWasLeftClickDown = false;

	if (HitCooldownRemaining > 0.0f)
	{
		HitCooldownRemaining = FMath::Max(0.0f, HitCooldownRemaining - DeltaSeconds);
	}

	if (GetActorLocation().Z < FallRespawnZ)
	{
		if (TriggerHazardRespawn())
		{
			GameMode->ApplyHazardPenalty(2.0f);
		}
	}

	const bool bRestartDown = PC->IsInputKeyDown(EKeys::R);
	if (bRestartDown && !bWasRestartDown)
	{
		GameMode->RestartLevel();
		return;
	}
	bWasRestartDown = bRestartDown;

	// Full horizontal (Yaw) AND vertical (Pitch) mouse look
	float MouseDX = 0.0f;
	float MouseDY = 0.0f;
	PC->GetInputMouseDelta(MouseDX, MouseDY);
	if (!FMath::IsNearlyZero(MouseDX))
	{
		AddControllerYawInput(MouseDX * MouseYawSensitivity);
	}
	if (!FMath::IsNearlyZero(MouseDY))
	{
		AddControllerPitchInput(-MouseDY * MousePitchSensitivity);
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
