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
#include "NeonDashComponent.h"
#include "UObject/ConstructorHelpers.h"

ANeonRunnerCharacter::ANeonRunnerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;

	GetCapsuleComponent()->InitCapsuleSize(42.0f, StandingHalfHeight);
	CurrentCapsuleHalfHeight = StandingHalfHeight;

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.0f, 680.0f, 0.0f);
	Move->JumpZVelocity = 650.0f;
	Move->AirControl = 0.52f;
	Move->MaxWalkSpeed = WalkSpeed;
	Move->NavAgentProps.bCanCrouch = true;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 460.0f;
	CameraBoom->SocketOffset = FVector(0.0f, 0.0f, 55.0f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bDoCollisionTest = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -StandingHalfHeight));
	GetMesh()->SetRelativeRotation(BaseMeshRotation);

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

	DashComponent = CreateDefaultSubobject<UNeonDashComponent>(TEXT("DashComponent"));
}

void ANeonRunnerCharacter::BeginPlay()
{
	Super::BeginPlay();
	SpawnTransform = GetActorTransform();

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

void ANeonRunnerCharacter::TriggerBoost(const FVector& Direction, float BoostSpeed, float UpwardKick)
{
	const FVector Dir = Direction.IsNearlyZero() ? GetActorForwardVector().GetSafeNormal2D() : Direction.GetSafeNormal2D();
	BoostTimeRemaining = 0.75f;
	LaunchCharacter(Dir * BoostSpeed + FVector(0.0f, 0.0f, UpwardKick), true, false);
}

void ANeonRunnerCharacter::GrantBriefInvulnerability(float Seconds)
{
	HitCooldownRemaining = FMath::Max(HitCooldownRemaining, Seconds);
}

void ANeonRunnerCharacter::StartSlide(const FVector& Direction)
{
	if (SlideCooldownRemaining > 0.0f || CurrentStance == ENeonRunnerStance::Sliding || CurrentStance == ENeonRunnerStance::DodgeRolling)
	{
		return;
	}
	ActionDirection = Direction.GetSafeNormal2D();
	if (ActionDirection.IsNearlyZero())
	{
		ActionDirection = GetActorForwardVector().GetSafeNormal2D();
	}
	CurrentStance = ENeonRunnerStance::Sliding;
	SlideTimeRemaining = SlideDuration;
	SlideCooldownRemaining = SlideDuration + SlideCooldown;

	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->MaxWalkSpeed = SlideInitialSpeed;
		LaunchCharacter(ActionDirection * SlideInitialSpeed + FVector(0.0f, 0.0f, 40.0f), true, false);
	}
}

void ANeonRunnerCharacter::StartDodgeRoll(const FVector& Direction)
{
	if (RollCooldownRemaining > 0.0f || CurrentStance == ENeonRunnerStance::DodgeRolling)
	{
		return;
	}
	ActionDirection = Direction.GetSafeNormal2D();
	if (ActionDirection.IsNearlyZero())
	{
		ActionDirection = GetActorForwardVector().GetSafeNormal2D();
	}
	CurrentStance = ENeonRunnerStance::DodgeRolling;
	RollTimeRemaining = DodgeRollDuration;
	RollCooldownRemaining = DodgeRollDuration + DodgeRollCooldown;
	SlideTimeRemaining = 0.0f;

	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->MaxWalkSpeed = DodgeRollSpeed;
		LaunchCharacter(ActionDirection * DodgeRollSpeed + FVector(0.0f, 0.0f, 90.0f), true, false);
	}
}

void ANeonRunnerCharacter::SetCapsuleHalfHeightSmooth(float TargetHalfHeight, float DeltaSeconds)
{
	const float NewHalfHeight = FMath::FInterpTo(CurrentCapsuleHalfHeight, TargetHalfHeight, DeltaSeconds, 14.0f);
	const float Delta = NewHalfHeight - CurrentCapsuleHalfHeight;
	if (!FMath::IsNearlyZero(Delta, 0.05f))
	{
		GetCapsuleComponent()->SetCapsuleHalfHeight(NewHalfHeight, true);
		CurrentCapsuleHalfHeight = NewHalfHeight;
		GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -CurrentCapsuleHalfHeight));
	}
}

void ANeonRunnerCharacter::UpdateStanceTimers(float DeltaSeconds, bool bWantsCrouch)
{
	SlideCooldownRemaining = FMath::Max(0.0f, SlideCooldownRemaining - DeltaSeconds);
	RollCooldownRemaining = FMath::Max(0.0f, RollCooldownRemaining - DeltaSeconds);

	if (CurrentStance == ENeonRunnerStance::DodgeRolling)
	{
		RollTimeRemaining -= DeltaSeconds;
		AddMovementInput(ActionDirection, 1.0f);
		if (RollTimeRemaining <= 0.0f)
		{
			CurrentStance = bWantsCrouch ? ENeonRunnerStance::Crouching : ENeonRunnerStance::Standing;
		}
	}
	else if (CurrentStance == ENeonRunnerStance::Sliding)
	{
		SlideTimeRemaining -= DeltaSeconds;
		const float SlideAlpha = FMath::Clamp(SlideTimeRemaining / FMath::Max(0.01f, SlideDuration), 0.0f, 1.0f);
		const float SlideSpeedNow = FMath::Lerp(CrouchSpeed, SlideInitialSpeed, SlideAlpha);
		GetCharacterMovement()->MaxWalkSpeed = SlideSpeedNow;
		AddMovementInput(ActionDirection, SlideAlpha);
		if (SlideTimeRemaining <= 0.0f)
		{
			CurrentStance = bWantsCrouch ? ENeonRunnerStance::Crouching : ENeonRunnerStance::Standing;
		}
	}
	else
	{
		CurrentStance = bWantsCrouch ? ENeonRunnerStance::Crouching : ENeonRunnerStance::Standing;
	}

	const float TargetHeight = (CurrentStance == ENeonRunnerStance::Standing) ? StandingHalfHeight : CrouchedHalfHeight;
	SetCapsuleHalfHeightSmooth(TargetHeight, DeltaSeconds);

	const float TargetBoomZ = (CurrentStance == ENeonRunnerStance::Standing) ? 55.0f : 22.0f;
	CameraBoom->SocketOffset.Z = FMath::FInterpTo(CameraBoom->SocketOffset.Z, TargetBoomZ, DeltaSeconds, 10.0f);
}

void ANeonRunnerCharacter::ApplyVisualPose(float DeltaSeconds)
{
	FRotator TargetRot = BaseMeshRotation;
	FVector TargetScale(1.0f, 1.0f, 1.0f);

	if (CurrentStance == ENeonRunnerStance::DodgeRolling)
	{
		const float Progress = 1.0f - FMath::Clamp(RollTimeRemaining / FMath::Max(0.01f, DodgeRollDuration), 0.0f, 1.0f);
		TargetRot.Roll = Progress * 360.0f;
		TargetScale = FVector(1.0f, 1.0f, 0.72f);
	}
	else if (CurrentStance == ENeonRunnerStance::Sliding)
	{
		TargetRot.Roll = -58.0f;
		TargetScale = FVector(1.0f, 1.0f, 0.78f);
	}
	else if (CurrentStance == ENeonRunnerStance::Crouching)
	{
		TargetScale = FVector(1.0f, 1.0f, 0.68f);
	}

	const FRotator CurrentRot = GetMesh()->GetRelativeRotation();
	if (CurrentStance == ENeonRunnerStance::DodgeRolling)
	{
		GetMesh()->SetRelativeRotation(TargetRot);
	}
	else
	{
		GetMesh()->SetRelativeRotation(FMath::RInterpTo(CurrentRot, TargetRot, DeltaSeconds, 14.0f));
	}
	GetMesh()->SetRelativeScale3D(FMath::VInterpTo(GetMesh()->GetRelativeScale3D(), TargetScale, DeltaSeconds, 12.0f));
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
	if (BoostTimeRemaining > 0.0f)
	{
		BoostTimeRemaining = FMath::Max(0.0f, BoostTimeRemaining - DeltaSeconds);
	}

	// Dynamic FOV kick when boosting, dashing, rolling, or sliding!
	const bool bFastAction = (BoostTimeRemaining > 0.0f)
		|| (CurrentStance == ENeonRunnerStance::Sliding)
		|| (CurrentStance == ENeonRunnerStance::DodgeRolling)
		|| (DashComponent && DashComponent->IsDashing());
	const float TargetFOV = bFastAction ? 105.0f : 90.0f;
	FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, DeltaSeconds, 9.0f));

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
	const float SensScale = GameMode->GetMouseSensitivity();
	if (!FMath::IsNearlyZero(MouseDX))
	{
		AddControllerYawInput(MouseDX * MouseYawSensitivity * SensScale);
	}
	if (!FMath::IsNearlyZero(MouseDY))
	{
		AddControllerPitchInput(-MouseDY * MousePitchSensitivity * SensScale);
	}

	// Read directional movement input
	float Forward = 0.0f;
	if (PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up)) { Forward += 1.0f; }
	if (PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::Down)) { Forward -= 1.0f; }

	float Right = 0.0f;
	if (PC->IsInputKeyDown(EKeys::D) || PC->IsInputKeyDown(EKeys::Right)) { Right += 1.0f; }
	if (PC->IsInputKeyDown(EKeys::A) || PC->IsInputKeyDown(EKeys::Left)) { Right -= 1.0f; }

	const FRotator YawRot(0.0f, PC->GetControlRotation().Yaw, 0.0f);
	const FVector ForwardDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
	const FVector RightDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
	const FVector InputDir = (ForwardDir * Forward + RightDir * Right).GetSafeNormal2D();

	const bool bDashDown = PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);
	const bool bWantsCrouch = PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::RightControl) || PC->IsInputKeyDown(EKeys::C);
	const bool bRollDown = PC->IsInputKeyDown(EKeys::Q) || PC->IsInputKeyDown(EKeys::LeftAlt);

	// Stamina-gated Dash (Shift) — grants brief speed burst + invulnerability frames
	if (bDashDown && !bWasDashDown && DashComponent && CurrentStance != ENeonRunnerStance::DodgeRolling)
	{
		if (DashComponent->TryTriggerDash())
		{
			const FVector DashDir = InputDir.IsNearlyZero() ? GetActorForwardVector().GetSafeNormal2D() : InputDir;
			LaunchCharacter(DashDir * DashSpeed + FVector(0.0f, 0.0f, 25.0f), true, false);
		}
	}
	bWasDashDown = bDashDown;

	// Dodge Roll (Q / Alt) — grants brief invulnerability through lasers!
	if (bRollDown && !bWasRollDown)
	{
		StartDodgeRoll(InputDir.IsNearlyZero() ? ForwardDir : InputDir);
	}
	bWasRollDown = bRollDown;

	// Slide when pressing Crouch (Ctrl / C) while moving fast; otherwise crouch
	const float CurrentHorizSpeed = GetVelocity().Size2D();
	if (bWantsCrouch && !bWasCrouchDown && CurrentHorizSpeed > 320.0f && GetCharacterMovement()->IsMovingOnGround())
	{
		StartSlide(InputDir.IsNearlyZero() ? GetActorForwardVector().GetSafeNormal2D() : InputDir);
	}
	bWasCrouchDown = bWantsCrouch;

	UpdateStanceTimers(DeltaSeconds, bWantsCrouch);
	ApplyVisualPose(DeltaSeconds);

	// Standard walking/dashing/crouching movement when not locked into a roll or slide
	if (CurrentStance == ENeonRunnerStance::Standing || CurrentStance == ENeonRunnerStance::Crouching)
	{
		if (CurrentStance == ENeonRunnerStance::Crouching)
		{
			GetCharacterMovement()->MaxWalkSpeed = CrouchSpeed;
		}
		else
		{
			const bool bIsDashing = DashComponent && DashComponent->IsDashing();
			GetCharacterMovement()->MaxWalkSpeed = bIsDashing ? DashSpeed : WalkSpeed;
		}

		if (!FMath::IsNearlyZero(Forward) || !FMath::IsNearlyZero(Right))
		{
			AddMovementInput(ForwardDir, Forward);
			AddMovementInput(RightDir, Right);
		}
	}

	const bool bJumpDown = PC->IsInputKeyDown(EKeys::SpaceBar);
	if (bJumpDown && !bWasJumpDown)
	{
		if (CurrentStance == ENeonRunnerStance::Sliding || CurrentStance == ENeonRunnerStance::Crouching)
		{
			CurrentStance = ENeonRunnerStance::Standing;
			SlideTimeRemaining = 0.0f;
		}
		if (GetCharacterMovement()->IsMovingOnGround())
		{
			GameMode->PlaySynthSfx(TEXT("Jump"));
		}
		Jump();
	}
	else if (!bJumpDown && bWasJumpDown)
	{
		StopJumping();
	}
	bWasJumpDown = bJumpDown;
}

bool ANeonRunnerCharacter::IsInvulnerable() const
{
	return CurrentStance == ENeonRunnerStance::DodgeRolling
		|| HitCooldownRemaining > 0.0f
		|| (DashComponent && DashComponent->IsInvulnerable());
}

bool ANeonRunnerCharacter::TriggerHazardRespawn()
{
	if (IsInvulnerable())
	{
		return false;
	}

	HitCooldownRemaining = 0.85f;
	CurrentStance = ENeonRunnerStance::Standing;
	SlideTimeRemaining = 0.0f;
	RollTimeRemaining = 0.0f;
	if (DashComponent)
	{
		DashComponent->ResetDashState();
	}
	SetActorTransform(SpawnTransform, false, nullptr, ETeleportType::TeleportPhysics);
	GetCharacterMovement()->StopMovementImmediately();
	return true;
}
