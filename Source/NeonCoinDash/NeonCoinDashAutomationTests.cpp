#include "Misc/AutomationTest.h"
#include "NeonCoinDashGameMode.h"
#include "NeonCoinDashHUD.h"
#include "NeonCoinPickup.h"
#include "NeonDashComponent.h"
#include "NeonRunnerCharacter.h"
#include "NeonHazardBarrier.h"
#include "NeonLevelGenerator.h"
#include "NeonRunnerCharacter.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FNeonCoinDashScoreAndBonusTest,
	"NeonCoinDash.GameMode.ScoreAndWin",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FNeonCoinDashScoreAndBonusTest::RunTest(const FString& /*Parameters*/)
{
	ANeonCoinDashGameMode* GameMode = NewObject<ANeonCoinDashGameMode>();
	GameMode->TargetCoins = 3;
	GameMode->AllCoinsBonusPoints = 100;
	GameMode->MatchDurationSeconds = 30.0f;
	GameMode->ResetMatch();

	TestEqual(TEXT("Initial score is zero"), GameMode->GetScore(), 0);
	TestEqual(TEXT("Initial coins is zero"), GameMode->GetCoinsCollected(), 0);
	TestTrue(TEXT("Exit door starts open without needing all coins"), GameMode->IsDoorOpen());
	TestFalse(TEXT("All-coins bonus not yet awarded"), GameMode->HasAllCoinsBonus());
	TestEqual(TEXT("Initial state is Playing"), GameMode->GetMatchState(), ENeonMatchState::Playing);

	GameMode->AddCoinScore(10); // x1 = 10
	GameMode->AddCoinScore(15); // x2 = 30 -> 40
	TestEqual(TEXT("Score accumulates with combo multiplier"), GameMode->GetScore(), 40);
	TestEqual(TEXT("Combo climbs to x2"), GameMode->GetComboMultiplier(), 2);
	TestFalse(TEXT("Bonus waits for last coin"), GameMode->HasAllCoinsBonus());

	GameMode->AddCoinScore(10); // x3 = 30 -> 70 + 100 bonus = 170
	TestTrue(TEXT("Bonus awarded when all coins collected"), GameMode->HasAllCoinsBonus());
	TestEqual(TEXT("All-coins bonus added to combo score"), GameMode->GetScore(), 170);
	TestEqual(TEXT("Match stays Playing until entering exit door"), GameMode->GetMatchState(), ENeonMatchState::Playing);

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FNeonCoinDashLevelScalingTest,
	"NeonCoinDash.LevelScaling.LongerHarderAndComplex",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FNeonCoinDashLevelScalingTest::RunTest(const FString& /*Parameters*/)
{
	const FNeonLevelConfig L1 = FNeonLevelGenerator::BuildConfigForLevel(1);
	const FNeonLevelConfig L2 = FNeonLevelGenerator::BuildConfigForLevel(2);
	const FNeonLevelConfig L3 = FNeonLevelGenerator::BuildConfigForLevel(3);

	TestTrue(TEXT("Track gets longer each level"), L2.TrackLength > L1.TrackLength && L3.TrackLength > L2.TrackLength);
	TestTrue(TEXT("More hazards each level"), L2.HazardCount > L1.HazardCount && L3.HazardCount > L2.HazardCount);
	TestTrue(TEXT("More coins each level"), L2.TargetCoins > L1.TargetCoins && L3.TargetCoins > L2.TargetCoins);
	TestTrue(TEXT("Faster hazards each level"), L2.HazardSpeed > L1.HazardSpeed && L3.HazardSpeed > L2.HazardSpeed);
	TestFalse(TEXT("Level 1 has no gaps"), L1.GapCount > 0);
	TestTrue(TEXT("Level 2 enables gaps & vertical hazards"), L2.GapCount > 0 && L2.bEnableVerticalHazards);
	const FNeonLevelConfig L4 = FNeonLevelGenerator::BuildConfigForLevel(4);
	TestTrue(TEXT("Level 4 enables double hazards"), L4.bEnableDoubleHazards);

	TArray<FVector> Coins1, Hazards1;
	FNeonLevelGenerator::BuildLayoutPoints(L1, 42, Coins1, Hazards1);
	for (int32 i = 1; i < Hazards1.Num(); ++i)
	{
		TestTrue(TEXT("Level 1 obstacles stay well spaced"), (Hazards1[i].X - Hazards1[i - 1].X) >= 500.0f);
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FNeonCoinDashRandomSeedTest,
	"NeonCoinDash.LevelScaling.RandomSeedVariation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FNeonCoinDashRandomSeedTest::RunTest(const FString& /*Parameters*/)
{
	const FNeonLevelConfig Config = FNeonLevelGenerator::BuildConfigForLevel(2);
	TArray<FVector> CoinsA, HazardsA, CoinsB, HazardsB;
	FNeonLevelGenerator::BuildLayoutPoints(Config, 101, CoinsA, HazardsA);
	FNeonLevelGenerator::BuildLayoutPoints(Config, 909, CoinsB, HazardsB);

	TestEqual(TEXT("Coin count matches config"), CoinsA.Num(), Config.TargetCoins);
	TestEqual(TEXT("Hazard count matches config"), HazardsA.Num(), Config.HazardCount);

	bool bAnyDifferent = false;
	for (int32 i = 0; i < CoinsA.Num(); ++i)
	{
		if (!CoinsA[i].Equals(CoinsB[i], 1.0f))
		{
			bAnyDifferent = true;
			break;
		}
	}
	TestTrue(TEXT("Different seeds produce randomized coin layouts"), bAnyDifferent);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FNeonCoinDashRunnerRollTest,
	"NeonCoinDash.Runner.DodgeRollInvulnerability",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FNeonCoinDashRunnerRollTest::RunTest(const FString& /*Parameters*/)
{
	ANeonRunnerCharacter* Runner = NewObject<ANeonRunnerCharacter>();
	TestEqual(TEXT("Starts standing"), Runner->GetRunnerStance(), ENeonRunnerStance::Standing);
	TestFalse(TEXT("Not invulnerable while standing"), Runner->IsInvulnerable());

	Runner->StartDodgeRoll(FVector::ForwardVector);
	TestEqual(TEXT("Enters dodge roll stance"), Runner->GetRunnerStance(), ENeonRunnerStance::DodgeRolling);
	TestTrue(TEXT("Invulnerable during dodge roll"), Runner->IsInvulnerable());
	TestFalse(TEXT("Hazard respawn blocked while rolling"), Runner->TriggerHazardRespawn());

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FNeonCoinDashStaminaAndCooldownTest,
	"NeonCoinDash.Dash.StaminaAndCooldown",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FNeonCoinDashStaminaAndCooldownTest::RunTest(const FString& /*Parameters*/)
{
	UNeonDashComponent* Dash = NewObject<UNeonDashComponent>();
	Dash->MaxStamina = 100.0f;
	Dash->DashCost = 40.0f;
	Dash->StaminaRegenPerSecond = 25.0f;
	Dash->DashDuration = 0.25f;
	Dash->DashCooldown = 0.25f;
	Dash->InvulnerabilityDuration = 0.35f;
	Dash->ResetDashState();

	TestEqual(TEXT("Starts at full stamina"), Dash->GetStamina(), 100.0f);
	TestTrue(TEXT("First dash succeeds"), Dash->TryTriggerDash());
	TestEqual(TEXT("Stamina decreases by DashCost"), Dash->GetStamina(), 60.0f);
	TestTrue(TEXT("Dash is active"), Dash->IsDashing());
	TestFalse(TEXT("Duplicate trigger during active dash/cooldown is rejected"), Dash->TryTriggerDash());

	Dash->TickDash(0.30f);
	TestFalse(TEXT("Dash finished after DashDuration"), Dash->IsDashing());
	Dash->TickDash(0.25f);
	TestEqual(TEXT("Cooldown reaches zero"), Dash->GetDashCooldownRemaining(), 0.0f);

	TestTrue(TEXT("Second dash succeeds once cooldown clears"), Dash->TryTriggerDash());
	Dash->TickDash(0.60f);
	TestFalse(TEXT("Third dash rejected when stamina is below DashCost"), Dash->TryTriggerDash());

	Dash->TickDash(10.0f);
	TestEqual(TEXT("Regenerated stamina clamps at MaxStamina"), Dash->GetStamina(), 100.0f);
	TestEqual(TEXT("Stamina ratio clamps at 1.0"), Dash->GetStaminaRatio(), 1.0f);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FNeonCoinDashInvulnerabilityFramesTest,
	"NeonCoinDash.Dash.InvulnerabilityFrames",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FNeonCoinDashInvulnerabilityFramesTest::RunTest(const FString& /*Parameters*/)
{
	ANeonRunnerCharacter* Runner = NewObject<ANeonRunnerCharacter>();
	UNeonDashComponent* Dash = Runner->GetDashComponent();
	TestNotNull(TEXT("Runner owns a DashComponent"), Dash);
	if (!Dash)
	{
		return false;
	}

	Dash->DashDuration = 0.20f;
	Dash->DashCooldown = 0.10f;
	Dash->InvulnerabilityDuration = 0.35f;
	Dash->ResetDashState();

	TestFalse(TEXT("Runner is not invulnerable before dash"), Runner->IsInvulnerable());
	TestTrue(TEXT("Runner dash triggers"), Dash->TryTriggerDash());
	TestTrue(TEXT("Runner gains i-frames immediately on dash"), Runner->IsInvulnerable());
	TestFalse(TEXT("Hazard respawn is blocked during dash i-frames"), Runner->TriggerHazardRespawn());

	Dash->TickDash(0.25f);
	TestFalse(TEXT("Dash ended at 0.25s"), Dash->IsDashing());
	TestTrue(TEXT("I-frames remain active at 0.25s"), Runner->IsInvulnerable());

	Dash->TickDash(0.15f);
	TestFalse(TEXT("I-frames expire after InvulnerabilityDuration"), Runner->IsInvulnerable());
	TestTrue(TEXT("Hazard respawn succeeds once i-frames expire"), Runner->TriggerHazardRespawn());

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FNeonCoinDashComboAndPowerUpsTest,
	"NeonCoinDash.Gameplay.ComboAndPowerUps",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FNeonCoinDashComboAndPowerUpsTest::RunTest(const FString& /*Parameters*/)
{
	ANeonCoinDashGameMode* GameMode = NewObject<ANeonCoinDashGameMode>();
	GameMode->TargetCoins = 10;
	GameMode->ResetMatch();

	GameMode->ActivatePowerUp(ENeonPowerUpType::Shield, 5.0f);
	TestEqual(TEXT("Shield grants 1 charge"), GameMode->GetShieldCharges(), 1);
	TestTrue(TEXT("Shield absorbs first hit"), GameMode->TryConsumeShield());
	TestEqual(TEXT("Shield charge consumed"), GameMode->GetShieldCharges(), 0);
	TestFalse(TEXT("Second hit without shield is not absorbed"), GameMode->TryConsumeShield());

	GameMode->ActivatePowerUp(ENeonPowerUpType::Magnet, 6.0f);
	TestTrue(TEXT("Magnet becomes active"), GameMode->IsMagnetActive());
	TestEqual(TEXT("Magnet duration set"), GameMode->GetMagnetTimeRemaining(), 6.0f);

	const FNeonLevelConfig L2 = FNeonLevelGenerator::BuildConfigForLevel(2);
	TestTrue(TEXT("Level 2 enables drones & falling platforms"), L2.bEnableDrones && L2.bEnableFallingPlatforms);
	TestTrue(TEXT("Storm wall speeds up each level"), L2.StormWallSpeed > FNeonLevelGenerator::BuildConfigForLevel(1).StormWallSpeed);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FNeonCoinDashLeaderboardTest,
	"NeonCoinDash.Gameplay.LeaderboardRecord",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FNeonCoinDashLeaderboardTest::RunTest(const FString& /*Parameters*/)
{
	UNeonCoinDashGameInstance* GI = NewObject<UNeonCoinDashGameInstance>();
	GI->RecordRunResult(1, 250, 28.5f);
	TestEqual(TEXT("Best score updated"), GI->GetBestScore(), 250);
	TestEqual(TEXT("Best time recorded"), GI->GetBestTimeForLevel(1), 28.5f);

	GI->RecordRunResult(1, 190, 31.0f);
	TestEqual(TEXT("Lower score does not overwrite best"), GI->GetBestScore(), 250);
	TestEqual(TEXT("Slower time does not overwrite best"), GI->GetBestTimeForLevel(1), 28.5f);

	GI->RecordRunResult(1, 410, 22.0f);
	TestEqual(TEXT("Higher score updates best"), GI->GetBestScore(), 410);
	TestEqual(TEXT("Faster time updates best"), GI->GetBestTimeForLevel(1), 22.0f);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FNeonCoinDashHudDashBarTest,
	"NeonCoinDash.HUD.DashBarAndStatus",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FNeonCoinDashHudDashBarTest::RunTest(const FString& /*Parameters*/)
{
	// ComputeDashBarFillWidth clamping & scaling
	TestEqual(TEXT("Negative ratio clamps to 0"), ANeonCoinDashHUD::ComputeDashBarFillWidth(-0.25f, 300.0f), 0.0f);
	TestEqual(TEXT("Zero ratio gives 0 width"), ANeonCoinDashHUD::ComputeDashBarFillWidth(0.0f, 300.0f), 0.0f);
	TestEqual(TEXT("Half ratio gives half width"), ANeonCoinDashHUD::ComputeDashBarFillWidth(0.5f, 300.0f), 150.0f);
	TestEqual(TEXT("Full ratio gives max width"), ANeonCoinDashHUD::ComputeDashBarFillWidth(1.0f, 300.0f), 300.0f);
	TestEqual(TEXT("Over-1 ratio clamps to max width"), ANeonCoinDashHUD::ComputeDashBarFillWidth(1.75f, 300.0f), 300.0f);
	TestEqual(TEXT("Non-positive max width returns 0"), ANeonCoinDashHUD::ComputeDashBarFillWidth(0.5f, -10.0f), 0.0f);

	// GetDashHudStatusText across states
	TestEqual(TEXT("Dashing with i-frames"),
		ANeonCoinDashHUD::GetDashHudStatusText(true, true, 60.0f, 35.0f), TEXT("DASHING (I-FRAMES)"));
	TestEqual(TEXT("Dashing without i-frames"),
		ANeonCoinDashHUD::GetDashHudStatusText(true, false, 60.0f, 35.0f), TEXT("DASHING"));
	TestEqual(TEXT("I-frames active after dash"),
		ANeonCoinDashHUD::GetDashHudStatusText(false, true, 20.0f, 35.0f), TEXT("I-FRAMES ACTIVE"));
	TestEqual(TEXT("Dash ready when stamina >= DashCost"),
		ANeonCoinDashHUD::GetDashHudStatusText(false, false, 35.0f, 35.0f), TEXT("DASH READY"));
	TestEqual(TEXT("Recharging when stamina < DashCost"),
		ANeonCoinDashHUD::GetDashHudStatusText(false, false, 34.9f, 35.0f), TEXT("RECHARGING"));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
