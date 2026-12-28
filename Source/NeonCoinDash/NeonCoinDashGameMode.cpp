#include "NeonCoinDashGameMode.h"

#include "Engine/PostProcessVolume.h"
#include "Engine/World.h"
#include "EngineUtils.h"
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
#include "NeonStormWall.h"
#include "Sound/SoundBase.h"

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
	ActiveStormWall = Summary.StormWall;
	if (ActiveExitDoor)
	{
		ActiveExitDoor->SetDoorOpen(true);
	}
	if (Summary.CoinsSpawned > 0)
	{
		TargetCoins = Summary.CoinsSpawned;
	}

	UGameplayStatics::SetGlobalTimeDilation(this, 1.0f);
	ApplyVisualSettingsToWorld();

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
	if (bIsPaused)
	{
		return;
	}

	const float UnscaledDelta = FMath::Max(0.0f, DeltaSeconds / FMath::Max(0.1f, UGameplayStatics::GetGlobalTimeDilation(this)));
	if (MatchState == ENeonMatchState::Playing)
	{
		ElapsedRunSeconds += UnscaledDelta;
	}

	if (ComboTimeRemaining > 0.0f)
	{
		ComboTimeRemaining = FMath::Max(0.0f, ComboTimeRemaining - UnscaledDelta);
		if (ComboTimeRemaining <= 0.0f)
		{
			ComboMultiplier = 1;
		}
	}

	if (MagnetTimeRemaining > 0.0f)
	{
		MagnetTimeRemaining = FMath::Max(0.0f, MagnetTimeRemaining - UnscaledDelta);
	}

	if (SlowMoTimeRemaining > 0.0f)
	{
		SlowMoTimeRemaining = FMath::Max(0.0f, SlowMoTimeRemaining - UnscaledDelta);
		if (SlowMoTimeRemaining <= 0.0f)
		{
			UGameplayStatics::SetGlobalTimeDilation(this, 1.0f);
		}
	}

	if (ToastTimeRemaining > 0.0f)
	{
		ToastTimeRemaining = FMath::Max(0.0f, ToastTimeRemaining - UnscaledDelta);
	}

	AdvanceMatchTimer(DeltaSeconds);
}

void ANeonCoinDashGameMode::AddCoinScore(int32 Points)
{
	if (MatchState != ENeonMatchState::Playing || Points <= 0)
	{
		return;
	}

	// Combo climbs on consecutive coin pickups within ComboWindowSeconds
	if (ComboTimeRemaining > 0.0f)
	{
		ComboMultiplier = FMath::Min(MaxComboMultiplier, ComboMultiplier + 1);
	}
	else
	{
		ComboMultiplier = 1;
	}
	ComboTimeRemaining = ComboWindowSeconds;

	Score += Points * ComboMultiplier;
	++CoinsCollected;
	PlaySynthSfx(TEXT("Coin"));

	if (!bAllCoinsBonusAwarded && CoinsCollected >= TargetCoins)
	{
		bAllCoinsBonusAwarded = true;
		Score += AllCoinsBonusPoints;
		ShowToast(FString::Printf(TEXT("ALL COINS BONUS! +%d"), AllCoinsBonusPoints), 2.2f);
		PlaySynthSfx(TEXT("PowerUp"));
	}
}

void ANeonCoinDashGameMode::ActivatePowerUp(ENeonPowerUpType Type, float DurationSeconds)
{
	PlaySynthSfx(TEXT("PowerUp"));
	switch (Type)
	{
	case ENeonPowerUpType::Shield:
		ShieldCharges = FMath::Min(3, ShieldCharges + 1);
		ShowToast(TEXT("SHIELD ACTIVE! (Blocks 1 Hit)"), 1.8f);
		break;
	case ENeonPowerUpType::Magnet:
		MagnetTimeRemaining = FMath::Max(MagnetTimeRemaining, DurationSeconds);
		ShowToast(TEXT("COIN MAGNET ACTIVE!"), 1.8f);
		break;
	case ENeonPowerUpType::SlowMo:
		SlowMoTimeRemaining = FMath::Max(SlowMoTimeRemaining, FMath::Min(DurationSeconds, 5.5f));
		UGameplayStatics::SetGlobalTimeDilation(this, 0.55f);
		ShowToast(TEXT("SLOW-MO ACTIVE!"), 1.8f);
		break;
	}
}

bool ANeonCoinDashGameMode::TryConsumeShield()
{
	if (ShieldCharges > 0)
	{
		--ShieldCharges;
		ShowToast(TEXT("SHIELD BLOCKED HIT!"), 1.4f);
		PlaySynthSfx(TEXT("Checkpoint"));
		return true;
	}
	return false;
}

void ANeonCoinDashGameMode::NotifyCheckpointReached(float CheckpointX)
{
	ShowToast(TEXT("CHECKPOINT SAVED!"), 1.5f);
	PlaySynthSfx(TEXT("Checkpoint"));
	if (ActiveStormWall)
	{
		ActiveStormWall->PushBackBehind(CheckpointX);
	}
}

void ANeonCoinDashGameMode::PlaySynthSfx(FName Key)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	const TCHAR* AssetPath = nullptr;
	if (Key == TEXT("Coin"))            { AssetPath = TEXT("/Game/Audio/SFX_Coin.SFX_Coin"); }
	else if (Key == TEXT("PowerUp"))    { AssetPath = TEXT("/Game/Audio/SFX_PowerUp.SFX_PowerUp"); }
	else if (Key == TEXT("Checkpoint")) { AssetPath = TEXT("/Game/Audio/SFX_Checkpoint.SFX_Checkpoint"); }
	else if (Key == TEXT("Boost"))      { AssetPath = TEXT("/Game/Audio/SFX_Boost.SFX_Boost"); }
	else if (Key == TEXT("Jump"))       { AssetPath = TEXT("/Game/Audio/SFX_Jump.SFX_Jump"); }
	else if (Key == TEXT("Hit"))        { AssetPath = TEXT("/Game/Audio/SFX_Hit.SFX_Hit"); }
	else if (Key == TEXT("Win"))        { AssetPath = TEXT("/Game/Audio/SFX_Win.SFX_Win"); }

	if (AssetPath)
	{
		if (USoundBase* Sound = LoadObject<USoundBase>(nullptr, AssetPath))
		{
			UGameplayStatics::PlaySound2D(World, Sound, 0.7f);
		}
	}
}

void ANeonCoinDashGameMode::ShowToast(const FString& Message, float Duration)
{
	ToastMessage = Message;
	ToastTimeRemaining = Duration;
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
	PlaySynthSfx(TEXT("Hit"));
	AdvanceMatchTimer(PenaltySeconds);
}

void ANeonCoinDashGameMode::ResetMatch()
{
	Score = 0;
	CoinsCollected = 0;
	ComboMultiplier = 1;
	ComboTimeRemaining = 0.0f;
	ShieldCharges = 0;
	MagnetTimeRemaining = 0.0f;
	SlowMoTimeRemaining = 0.0f;
	ElapsedRunSeconds = 0.0f;
	ToastTimeRemaining = 0.0f;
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
	UGameplayStatics::SetGlobalTimeDilation(this, 1.0f);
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
	PlaySynthSfx(TEXT("Win"));
	if (UNeonCoinDashGameInstance* GI = GetGameInstance<UNeonCoinDashGameInstance>())
	{
		GI->AdvanceToNextLevel(Score, ElapsedRunSeconds);
	}
	RestartLevel();
}

int32 ANeonCoinDashGameMode::GetBestScore() const
{
	if (const UNeonCoinDashGameInstance* GI = GetGameInstance<UNeonCoinDashGameInstance>())
	{
		return FMath::Max(GI->GetBestScore(), GetTotalScore());
	}
	return GetTotalScore();
}

float ANeonCoinDashGameMode::GetBestTimeForCurrentLevel() const
{
	if (const UNeonCoinDashGameInstance* GI = GetGameInstance<UNeonCoinDashGameInstance>())
	{
		return GI->GetBestTimeForLevel(CurrentLevel);
	}
	return 0.0f;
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

FNeonVisualSettings ANeonCoinDashGameMode::GetVisualSettings() const
{
	if (const UNeonCoinDashGameInstance* GI = GetGameInstance<UNeonCoinDashGameInstance>())
	{
		return GI->VisualSettings;
	}
	return FallbackSettings;
}

void ANeonCoinDashGameMode::AdjustVisualSetting(FName SettingName, float Delta)
{
	FNeonVisualSettings& Target = (GetGameInstance<UNeonCoinDashGameInstance>() != nullptr)
		? GetGameInstance<UNeonCoinDashGameInstance>()->VisualSettings
		: FallbackSettings;

	if (SettingName == TEXT("Brightness"))       { Target.Brightness += Delta; }
	else if (SettingName == TEXT("Bloom"))       { Target.BloomIntensity += Delta; }
	else if (SettingName == TEXT("Reflections")) { Target.ReflectionGlare += Delta; }
	else if (SettingName == TEXT("Sensitivity")) { Target.MouseSensitivity += Delta; }
	Target.Clamp();

	if (UNeonCoinDashGameInstance* GI = GetGameInstance<UNeonCoinDashGameInstance>())
	{
		GI->SaveSettings();
	}
	ApplyVisualSettingsToWorld();
}

void ANeonCoinDashGameMode::ResetVisualSettings()
{
	if (UNeonCoinDashGameInstance* GI = GetGameInstance<UNeonCoinDashGameInstance>())
	{
		GI->ResetVisualSettings();
	}
	else
	{
		FallbackSettings = FNeonVisualSettings();
	}
	ApplyVisualSettingsToWorld();
}

void ANeonCoinDashGameMode::ApplyVisualSettingsToWorld()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FNeonVisualSettings S = GetVisualSettings();
	for (TActorIterator<APostProcessVolume> It(World); It; ++It)
	{
		APostProcessVolume* PPV = *It;
		if (!PPV || !PPV->bUnbound) { continue; }
		FPostProcessSettings& P = PPV->Settings;

		P.bOverride_ColorGain = true;
		P.ColorGain = FVector4(S.Brightness, S.Brightness, S.Brightness, 1.0f);
		P.bOverride_AutoExposureBias = true;
		P.AutoExposureBias = FMath::Lerp(-0.7f, 0.3f, (S.Brightness - 0.30f) / 1.10f);
		P.bOverride_AutoExposureMinBrightness = true;
		P.AutoExposureMinBrightness = 0.85f;
		P.bOverride_AutoExposureMaxBrightness = true;
		P.AutoExposureMaxBrightness = 1.15f;

		P.bOverride_BloomIntensity = true;
		P.BloomIntensity = S.BloomIntensity;
		P.bOverride_BloomThreshold = true;
		P.BloomThreshold = 1.25f;

		P.bOverride_ScreenSpaceReflectionIntensity = true;
		P.ScreenSpaceReflectionIntensity = S.ReflectionGlare * 100.0f;
		P.bOverride_LumenReflectionQuality = true;
		P.LumenReflectionQuality = FMath::Clamp(S.ReflectionGlare, 0.1f, 1.0f);

		P.bOverride_ColorSaturation = true;
		P.ColorSaturation = FVector4(1.06f, 1.04f, 1.08f, 1.0f);
	}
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
