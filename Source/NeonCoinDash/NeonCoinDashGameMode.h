#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "NeonCoinDashGameMode.generated.h"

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

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void ResetMatch();

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void RestartLevel();

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	int32 GetScore() const { return Score; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	int32 GetCoinsCollected() const { return CoinsCollected; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	int32 GetTargetCoins() const { return TargetCoins; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	float GetTimeRemaining() const { return TimeRemaining; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	ENeonMatchState GetMatchState() const { return MatchState; }

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "NeonCoinDash|Rules", meta = (ClampMin = "1"))
	int32 TargetCoins = 10;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "NeonCoinDash|Rules", meta = (ClampMin = "1.0"))
	float MatchDurationSeconds = 60.0f;

private:
	UPROPERTY(VisibleInstanceOnly, Category = "NeonCoinDash|State")
	int32 Score = 0;

	UPROPERTY(VisibleInstanceOnly, Category = "NeonCoinDash|State")
	int32 CoinsCollected = 0;

	UPROPERTY(VisibleInstanceOnly, Category = "NeonCoinDash|State")
	float TimeRemaining = 60.0f;

	UPROPERTY(VisibleInstanceOnly, Category = "NeonCoinDash|State")
	ENeonMatchState MatchState = ENeonMatchState::Playing;
};
