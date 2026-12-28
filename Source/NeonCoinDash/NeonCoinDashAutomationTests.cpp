#include "Misc/AutomationTest.h"
#include "NeonCoinDashGameMode.h"
#include "NeonCoinPickup.h"
#include "NeonHazardBarrier.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FNeonCoinDashScoreAndWinTest,
	"NeonCoinDash.GameMode.ScoreAndWin",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FNeonCoinDashScoreAndWinTest::RunTest(const FString& /*Parameters*/)
{
	ANeonCoinDashGameMode* GameMode = NewObject<ANeonCoinDashGameMode>();
	GameMode->TargetCoins = 3;
	GameMode->MatchDurationSeconds = 30.0f;
	GameMode->ResetMatch();

	TestEqual(TEXT("Initial score is zero"), GameMode->GetScore(), 0);
	TestEqual(TEXT("Initial coins is zero"), GameMode->GetCoinsCollected(), 0);
	TestEqual(TEXT("Initial state is Playing"), GameMode->GetMatchState(), ENeonMatchState::Playing);

	GameMode->AddCoinScore(10);
	GameMode->AddCoinScore(15);
	TestEqual(TEXT("Score accumulates"), GameMode->GetScore(), 25);
	TestEqual(TEXT("Still playing before target"), GameMode->GetMatchState(), ENeonMatchState::Playing);

	GameMode->AddCoinScore(10);
	TestEqual(TEXT("State flips to Won at target coins"), GameMode->GetMatchState(), ENeonMatchState::Won);

	GameMode->AddCoinScore(50);
	TestEqual(TEXT("Score ignores coins after win"), GameMode->GetScore(), 35);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FNeonCoinDashTimerLossTest,
	"NeonCoinDash.GameMode.TimerLoss",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FNeonCoinDashTimerLossTest::RunTest(const FString& /*Parameters*/)
{
	ANeonCoinDashGameMode* GameMode = NewObject<ANeonCoinDashGameMode>();
	GameMode->TargetCoins = 5;
	GameMode->MatchDurationSeconds = 10.0f;
	GameMode->ResetMatch();

	GameMode->AdvanceMatchTimer(4.0f);
	TestEqual(TEXT("Time decreases correctly"), GameMode->GetTimeRemaining(), 6.0f);
	TestEqual(TEXT("Still playing before timeout"), GameMode->GetMatchState(), ENeonMatchState::Playing);

	GameMode->ApplyHazardPenalty(3.0f);
	TestEqual(TEXT("Hazard penalty deducts time"), GameMode->GetTimeRemaining(), 3.0f);

	GameMode->AdvanceMatchTimer(12.0f);
	TestEqual(TEXT("Time clamps at zero"), GameMode->GetTimeRemaining(), 0.0f);
	TestEqual(TEXT("State flips to Lost on timeout"), GameMode->GetMatchState(), ENeonMatchState::Lost);

	GameMode->AddCoinScore(10);
	TestEqual(TEXT("Score ignores coins after loss"), GameMode->GetScore(), 0);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FNeonCoinDashPickupIdempotencyTest,
	"NeonCoinDash.Pickup.CollectOnce",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FNeonCoinDashPickupIdempotencyTest::RunTest(const FString& /*Parameters*/)
{
	ANeonCoinPickup* Pickup = NewObject<ANeonCoinPickup>();
	AActor* Collector = NewObject<AActor>();

	TestFalse(TEXT("Null collector is rejected"), Pickup->TryCollect(nullptr));
	TestFalse(TEXT("Self collection is rejected"), Pickup->TryCollect(Pickup));
	TestTrue(TEXT("First valid collection succeeds"), Pickup->TryCollect(Collector));
	TestTrue(TEXT("Pickup marks itself collected"), Pickup->IsCollected());
	TestFalse(TEXT("Duplicate collection is rejected"), Pickup->TryCollect(Collector));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FNeonCoinDashHazardOscillationTest,
	"NeonCoinDash.Hazard.Oscillation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FNeonCoinDashHazardOscillationTest::RunTest(const FString& /*Parameters*/)
{
	const FVector Origin(100.0f, 0.0f, 80.0f);
	const FVector Offset(0.0f, 300.0f, 0.0f);

	const FVector AtZero = ANeonHazardBarrier::ComputeOscillatingLocation(Origin, Offset, 1.0f, 0.0f, 0.0f);
	TestTrue(TEXT("At t=0 barrier is at origin"), AtZero.Equals(Origin, 0.01f));

	const FVector AtPeak = ANeonHazardBarrier::ComputeOscillatingLocation(Origin, Offset, 1.0f, PI * 0.5f, 0.0f);
	TestTrue(TEXT("At t=pi/2 barrier reaches +offset"), AtPeak.Equals(Origin + Offset, 0.01f));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
