#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "NeonCoinDashGameInstance.h"
#include "NeonPowerUp.h"
#include "NeonCoinDashGameMode.generated.h"

class ANeonExitDoor;
class ANeonStormWall;

UENUM(BlueprintType)
enum class ENeonMatchState : uint8
{
	Playing,
	Won,
	Lost
};

UCLASS()
class NEONCOINDASH_API ANeonCoinDashGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ANeonCoinDashGameMode();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void AddCoinScore(int32 Points = 10);

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void AdvanceMatchTimer(float DeltaSeconds);

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void ApplyHazardPenalty(float PenaltySeconds = 3.0f);

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash|PowerUps")
	void ActivatePowerUp(ENeonPowerUpType Type, float DurationSeconds = 7.0f);

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash|PowerUps")
	bool TryConsumeShield();

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void NotifyCheckpointReached(float CheckpointX);

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash|Audio")
	void PlaySynthSfx(FName Key);

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void ResetMatch();

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void RestartLevel();

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void StartNewRun();

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void CompleteLevelAndAdvance();

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void TogglePause();

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void SetPaused(bool bPaused);

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void QuitGame();

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash|Settings")
	void AdjustVisualSetting(FName SettingName, float Delta);

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash|Settings")
	void ResetVisualSettings();

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash|Settings")
	void ApplyVisualSettingsToWorld();

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash|Settings")
	FNeonVisualSettings GetVisualSettings() const;

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash|Settings")
	float GetMouseSensitivity() const { return GetVisualSettings().MouseSensitivity; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	int32 GetScore() const { return Score; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	int32 GetTotalScore() const { return TotalScoreBeforeLevel + Score; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	int32 GetBestScore() const;

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	float GetBestTimeForCurrentLevel() const;

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	int32 GetComboMultiplier() const { return ComboMultiplier; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	float GetComboTimeRemaining() const { return ComboTimeRemaining; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash|PowerUps")
	int32 GetShieldCharges() const { return ShieldCharges; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash|PowerUps")
	bool IsMagnetActive() const { return MagnetTimeRemaining > 0.0f; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash|PowerUps")
	float GetMagnetTimeRemaining() const { return MagnetTimeRemaining; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash|PowerUps")
	bool IsSlowMoActive() const { return SlowMoTimeRemaining > 0.0f; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash|PowerUps")
	float GetSlowMoTimeRemaining() const { return SlowMoTimeRemaining; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	FString GetToastMessage() const { return ToastTimeRemaining > 0.0f ? ToastMessage : FString(); }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	int32 GetCurrentLevel() const { return CurrentLevel; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	int32 GetCurrentSeed() const { return CurrentSeed; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	int32 GetCoinsCollected() const { return CoinsCollected; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	int32 GetTargetCoins() const { return TargetCoins; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	float GetTimeRemaining() const { return TimeRemaining; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	bool IsDoorOpen() const { return bDoorUnlocked; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	bool HasAllCoinsBonus() const { return bAllCoinsBonusAwarded; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	bool IsGamePaused() const { return bIsPaused; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	ENeonMatchState GetMatchState() const { return MatchState; }

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "NeonCoinDash|Rules", meta = (ClampMin = "1"))
	int32 TargetCoins = 10;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "NeonCoinDash|Rules", meta = (ClampMin = "0"))
	int32 AllCoinsBonusPoints = 100;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "NeonCoinDash|Rules", meta = (ClampMin = "1.0"))
	float MatchDurationSeconds = 60.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "NeonCoinDash|Rules")
	float ComboWindowSeconds = 3.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "NeonCoinDash|Rules")
	int32 MaxComboMultiplier = 5;

private:
	void ApplyInputModeForPauseState();
	void ShowToast(const FString& Message, float Duration = 1.6f);

	UPROPERTY(VisibleInstanceOnly, Category = "NeonCoinDash|State")
	int32 CurrentLevel = 1;

	UPROPERTY(VisibleInstanceOnly, Category = "NeonCoinDash|State")
	int32 TotalScoreBeforeLevel = 0;

	UPROPERTY(VisibleInstanceOnly, Category = "NeonCoinDash|State")
	int32 CurrentSeed = 0;

	UPROPERTY(VisibleInstanceOnly, Category = "NeonCoinDash|State")
	int32 Score = 0;

	UPROPERTY(VisibleInstanceOnly, Category = "NeonCoinDash|State")
	int32 CoinsCollected = 0;

	UPROPERTY(VisibleInstanceOnly, Category = "NeonCoinDash|State")
	int32 ComboMultiplier = 1;

	UPROPERTY(VisibleInstanceOnly, Category = "NeonCoinDash|State")
	float ComboTimeRemaining = 0.0f;

	UPROPERTY(VisibleInstanceOnly, Category = "NeonCoinDash|State")
	int32 ShieldCharges = 0;

	UPROPERTY(VisibleInstanceOnly, Category = "NeonCoinDash|State")
	float MagnetTimeRemaining = 0.0f;

	UPROPERTY(VisibleInstanceOnly, Category = "NeonCoinDash|State")
	float SlowMoTimeRemaining = 0.0f;

	UPROPERTY(VisibleInstanceOnly, Category = "NeonCoinDash|State")
	float TimeRemaining = 60.0f;

	UPROPERTY(VisibleInstanceOnly, Category = "NeonCoinDash|State")
	float ElapsedRunSeconds = 0.0f;

	UPROPERTY(VisibleInstanceOnly, Category = "NeonCoinDash|State")
	bool bDoorUnlocked = true;

	UPROPERTY(VisibleInstanceOnly, Category = "NeonCoinDash|State")
	bool bAllCoinsBonusAwarded = false;

	UPROPERTY(VisibleInstanceOnly, Category = "NeonCoinDash|State")
	bool bIsPaused = false;

	UPROPERTY(VisibleInstanceOnly, Category = "NeonCoinDash|State")
	ENeonMatchState MatchState = ENeonMatchState::Playing;

	UPROPERTY()
	TObjectPtr<ANeonExitDoor> ActiveExitDoor;

	UPROPERTY()
	TObjectPtr<ANeonStormWall> ActiveStormWall;

	FString ToastMessage;
	float ToastTimeRemaining = 0.0f;
	FNeonVisualSettings FallbackSettings;
};
