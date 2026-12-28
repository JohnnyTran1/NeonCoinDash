#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "NeonCoinDashGameInstance.generated.h"

UCLASS()
class NEONCOINDASH_API UNeonCoinDashGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void StartNewRun();

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void AdvanceToNextLevel(int32 LevelScore);

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	int32 GenerateNextSeed();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NeonCoinDash")
	int32 CurrentLevel = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NeonCoinDash")
	int32 TotalScore = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NeonCoinDash")
	int32 LastSeed = 0;

private:
	int32 RunCounter = 0;
};
