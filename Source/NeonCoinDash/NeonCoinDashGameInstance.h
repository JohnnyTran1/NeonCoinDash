#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "NeonCoinDashGameInstance.generated.h"

USTRUCT(BlueprintType)
struct NEONCOINDASH_API FNeonVisualSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	float Brightness = 0.68f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	float BloomIntensity = 0.18f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	float ReflectionGlare = 0.20f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	float MouseSensitivity = 1.00f;

	void Clamp();
};

UCLASS()
class NEONCOINDASH_API UNeonCoinDashGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void StartNewRun();

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void AdvanceToNextLevel(int32 LevelScore, float ClearSeconds = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	int32 GenerateNextSeed();

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash|Leaderboard")
	void RecordRunResult(int32 LevelNumber, int32 RunTotalScore, float ClearSeconds);

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash|Leaderboard")
	float GetBestTimeForLevel(int32 LevelNumber) const;

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash|Leaderboard")
	int32 GetBestScore() const { return BestTotalScore; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash|Leaderboard")
	int32 GetHighestLevelReached() const { return HighestLevelReached; }

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash|Settings")
	void LoadSettings();

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash|Settings")
	void SaveSettings() const;

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash|Settings")
	void ResetVisualSettings();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NeonCoinDash")
	int32 CurrentLevel = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NeonCoinDash")
	int32 TotalScore = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NeonCoinDash")
	int32 LastSeed = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NeonCoinDash|Leaderboard")
	int32 BestTotalScore = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NeonCoinDash|Leaderboard")
	int32 HighestLevelReached = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Settings")
	FNeonVisualSettings VisualSettings;

private:
	TMap<int32, float> BestLevelTimes;
	int32 RunCounter = 0;
};
