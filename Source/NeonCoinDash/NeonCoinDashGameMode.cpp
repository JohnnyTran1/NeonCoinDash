#include "NeonCoinDashGameMode.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "NeonCoinDashHUD.h"
#include "NeonCoinPickup.h"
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

	// Count coins placed in the level so the win target always matches the arena.
	int32 LevelCoins = 0;
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ANeonCoinPickup> It(World); It; ++It)
		{
			++LevelCoins;
		}
	}
	if (LevelCoins > 0)
	{
		TargetCoins = LevelCoins;
	}

	ResetMatch();
}

void ANeonCoinDashGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AdvanceMatchTimer(DeltaSeconds);
}

void ANeonCoinDashGameMode::AddCoinScore(int32 Points)
{
	if (MatchState != ENeonMatchState::Playing || Points <= 0)
	{
		return;
	}

	Score += Points;
	++CoinsCollected;

	if (CoinsCollected >= TargetCoins)
	{
		MatchState = ENeonMatchState::Won;
	}
}

void ANeonCoinDashGameMode::AdvanceMatchTimer(float DeltaSeconds)
{
	if (MatchState != ENeonMatchState::Playing || DeltaSeconds <= 0.0f)
	{
		return;
	}

	TimeRemaining = FMath::Max(0.0f, TimeRemaining - DeltaSeconds);
	if (TimeRemaining <= 0.0f && CoinsCollected < TargetCoins)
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
	MatchState = ENeonMatchState::Playing;
}

void ANeonCoinDashGameMode::RestartLevel()
{
	if (UWorld* World = GetWorld())
	{
		const FName CurrentLevel(*UGameplayStatics::GetCurrentLevelName(World, true));
		UGameplayStatics::OpenLevel(World, CurrentLevel);
	}
}
