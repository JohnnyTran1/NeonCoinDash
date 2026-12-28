#include "NeonCoinDashGameMode.h"

#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NeonCoinDashGameInstance.h"
#include "NeonCoinDashHUD.h"
#include "NeonExitDoor.h"
#include "NeonLevelGenerator.h"
#include "NeonRunnerCharacter.h"

ANeonCoinDashGameMode::ANeonCoinDashGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = ANeonRunnerCharacter::StaticClass();
	HUDClass = ANeonCoinDashHUD::StaticClass();
	TimeRemaining = MatchDurationSeconds;
}

void ANeonCoinDashGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (UNeonCoinDashGameInstance* GI = GetGameInstance<UNeonCoinDashGameInstance>())
	{
		CurrentLevel = FMath::Max(1, GI->CurrentLevel);
		TotalScoreBeforeLevel = GI->TotalScore;
		CurrentSeed = GI->GenerateNextSeed();
	}
	else
	{
		CurrentLevel = 1;
		TotalScoreBeforeLevel = 0;
		CurrentSeed = static_cast<int32>(FPlatformTime::Cycles64() & 0x7FFFFFFF);
	}

	const FNeonLevelConfig Config = FNeonLevelGenerator::BuildConfigForLevel(CurrentLevel);
	TargetCoins = Config.TargetCoins;
	MatchDurationSeconds = Config.TimeLimitSeconds;
	bIsPaused = false;
	ResetMatch();

	const FNeonGeneratedLevelSummary Summary = FNeonLevelGenerator::GenerateWorld(GetWorld(), Config, CurrentSeed);
	ActiveExitDoor = Summary.ExitDoor;
	if (ActiveExitDoor)
	{
		// Exit door is always open — coins are bonus score, not a gate!
		ActiveExitDoor->SetDoorOpen(true);
	}
	if (Summary.CoinsSpawned > 0)
	{
		TargetCoins = Summary.CoinsSpawned;
	}

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (APawn* Pawn = PC->GetPawn())
		{
			Pawn->SetActorLocationAndRotation(Summary.StartSpawnLocation, FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
			if (ANeonRunnerCharacter* Runner = Cast<ANeonRunnerCharacter>(Pawn))
			{
				Runner->SetSpawnPoint(Summary.StartSpawnLocation, FRotator::ZeroRotator);
				Runner->GetCharacterMovement()->StopMovementImmediately();
			}
		}
		PC->SetControlRotation(FRotator(-10.0f, 0.0f, 0.0f));
	}

	UGameplayStatics::SetGamePaused(this, false);
	ApplyInputModeForPauseState();
}

void ANeonCoinDashGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bIsPaused)
	{
		AdvanceMatchTimer(DeltaSeconds);
	}
}

void ANeonCoinDashGameMode::AddCoinScore(int32 Points)
{
	if (MatchState != ENeonMatchState::Playing || Points <= 0)
	{
		return;
	}

	Score += Points;
	++CoinsCollected;

	if (!bAllCoinsBonusAwarded && CoinsCollected >= TargetCoins)
	{
		bAllCoinsBonusAwarded = true;
		Score += AllCoinsBonusPoints;
	}
}

void ANeonCoinDashGameMode::AdvanceMatchTimer(float DeltaSeconds)
{
	if (MatchState != ENeonMatchState::Playing || DeltaSeconds <= 0.0f)
	{
		return;
	}

	TimeRemaining = FMath::Max(0.0f, TimeRemaining - DeltaSeconds);
	if (TimeRemaining <= 0.0f)
	{
		MatchState = ENeonMatchState::Lost;
	}
}

void ANeonCoinDashGameMode::ApplyHazardPenalty(float PenaltySeconds)
{
	if (MatchState != ENeonMatchState::Playing || PenaltySeconds <= 0.0f)
	{
		return;
	}

	AdvanceMatchTimer(PenaltySeconds);
}

void ANeonCoinDashGameMode::ResetMatch()
{
	Score = 0;
	CoinsCollected = 0;
	TimeRemaining = MatchDurationSeconds;
	bDoorUnlocked = true;
	bAllCoinsBonusAwarded = false;
	MatchState = ENeonMatchState::Playing;
	if (ActiveExitDoor)
	{
		ActiveExitDoor->SetDoorOpen(true);
	}
}

void ANeonCoinDashGameMode::RestartLevel()
{
	SetPaused(false);
	if (UWorld* World = GetWorld())
	{
		const FName CurrentLevelName(*UGameplayStatics::GetCurrentLevelName(World, true));
		UGameplayStatics::OpenLevel(World, CurrentLevelName);
	}
}

void ANeonCoinDashGameMode::StartNewRun()
{
	if (UNeonCoinDashGameInstance* GI = GetGameInstance<UNeonCoinDashGameInstance>())
	{
		GI->StartNewRun();
	}
	RestartLevel();
}

void ANeonCoinDashGameMode::CompleteLevelAndAdvance()
{
	if (MatchState == ENeonMatchState::Won)
	{
		return;
	}
	MatchState = ENeonMatchState::Won;
	if (UNeonCoinDashGameInstance* GI = GetGameInstance<UNeonCoinDashGameInstance>())
	{
		GI->AdvanceToNextLevel(Score);
	}
	RestartLevel();
}

void ANeonCoinDashGameMode::TogglePause()
{
	SetPaused(!bIsPaused);
}

void ANeonCoinDashGameMode::SetPaused(bool bPaused)
{
	bIsPaused = bPaused;
	UGameplayStatics::SetGamePaused(this, bIsPaused);
	ApplyInputModeForPauseState();
}

void ANeonCoinDashGameMode::ApplyInputModeForPauseState()
{
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (bIsPaused)
		{
			FInputModeGameAndUI Mode;
			Mode.SetHideCursorDuringCapture(false);
			Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			PC->SetInputMode(Mode);
			PC->bShowMouseCursor = true;
		}
		else
		{
			FInputModeGameOnly Mode;
			PC->SetInputMode(Mode);
			PC->bShowMouseCursor = false;
		}
	}
}

void ANeonCoinDashGameMode::QuitGame()
{
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false);
	}
}
