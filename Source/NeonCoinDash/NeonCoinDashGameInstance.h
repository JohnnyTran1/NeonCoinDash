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
	void AdvanceToNextLevel(int32 LevelScore);

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	int32 GenerateNextSeed();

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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Settings")
	FNeonVisualSettings VisualSettings;

private:
	int32 RunCounter = 0;
};
