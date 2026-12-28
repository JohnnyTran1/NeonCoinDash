#include "NeonCoinDashGameMode.h"

ANeonCoinDashGameMode::ANeonCoinDashGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	TimeRemaining = MatchDurationSeconds;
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

void ANeonCoinDashGameMode::ResetMatch()
{
	Score = 0;
	CoinsCollected = 0;
	TimeRemaining = MatchDurationSeconds;
	MatchState = ENeonMatchState::Playing;
}
