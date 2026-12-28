#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NeonDashComponent.generated.h"

/**
 * Manages dash stamina, burst dash duration, cooldown, and invulnerability frames (i-frames).
 */
UCLASS(ClassGroup = (NeonCoinDash), meta = (BlueprintSpawnableComponent))
class NEONCOINDASH_API UNeonDashComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNeonDashComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash|Dash")
	bool TryTriggerDash();

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash|Dash")
	void TickDash(float DeltaSeconds);

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash|Dash")
	void ResetDashState();

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash|Dash")
	bool IsDashing() const { return DashTimeRemaining > 0.0f; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash|Dash")
	bool IsInvulnerable() const { return InvulnerabilityTimeRemaining > 0.0f; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash|Dash")
	float GetStamina() const { return Stamina; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash|Dash")
	float GetStaminaRatio() const;

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash|Dash")
	float GetDashCooldownRemaining() const { return CooldownRemaining; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash|Dash")
	float GetInvulnerabilityRemaining() const { return InvulnerabilityTimeRemaining; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Dash", meta = (ClampMin = "1.0"))
	float MaxStamina = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Dash", meta = (ClampMin = "1.0"))
	float DashCost = 35.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Dash", meta = (ClampMin = "0.0"))
	float StaminaRegenPerSecond = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Dash", meta = (ClampMin = "0.05"))
	float DashDuration = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Dash", meta = (ClampMin = "0.0"))
	float DashCooldown = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Dash", meta = (ClampMin = "0.0"))
	float InvulnerabilityDuration = 0.35f;

protected:
	virtual void BeginPlay() override;

private:
	float Stamina = 100.0f;
	float DashTimeRemaining = 0.0f;
	float CooldownRemaining = 0.0f;
	float InvulnerabilityTimeRemaining = 0.0f;
};
