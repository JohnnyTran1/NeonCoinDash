#include "NeonDashComponent.h"

UNeonDashComponent::UNeonDashComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UNeonDashComponent::BeginPlay()
{
	Super::BeginPlay();
	ResetDashState();
}

void UNeonDashComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	TickDash(DeltaTime);
}

bool UNeonDashComponent::TryTriggerDash()
{
	if (IsDashing() || CooldownRemaining > 0.0f || Stamina < DashCost)
	{
		return false;
	}

	Stamina = FMath::Max(0.0f, Stamina - DashCost);
	DashTimeRemaining = FMath::Max(0.01f, DashDuration);
	CooldownRemaining = DashTimeRemaining + FMath::Max(0.0f, DashCooldown);
	InvulnerabilityTimeRemaining = FMath::Max(InvulnerabilityTimeRemaining, FMath::Max(0.0f, InvulnerabilityDuration));
	return true;
}

void UNeonDashComponent::TickDash(float DeltaSeconds)
{
	if (DeltaSeconds <= 0.0f)
	{
		return;
	}

	const float ActiveDashDelta = FMath::Min(DeltaSeconds, DashTimeRemaining);
	const float RegenDelta = FMath::Max(0.0f, DeltaSeconds - ActiveDashDelta);

	DashTimeRemaining = FMath::Max(0.0f, DashTimeRemaining - DeltaSeconds);
	CooldownRemaining = FMath::Max(0.0f, CooldownRemaining - DeltaSeconds);
	InvulnerabilityTimeRemaining = FMath::Max(0.0f, InvulnerabilityTimeRemaining - DeltaSeconds);

	// Stamina regenerates only for time spent outside the active dash burst (frame-rate independent).
	if (RegenDelta > 0.0f && Stamina < MaxStamina && StaminaRegenPerSecond > 0.0f)
	{
		Stamina = FMath::Min(MaxStamina, Stamina + StaminaRegenPerSecond * RegenDelta);
	}
}

void UNeonDashComponent::ResetDashState()
{
	Stamina = FMath::Max(1.0f, MaxStamina);
	DashTimeRemaining = 0.0f;
	CooldownRemaining = 0.0f;
	InvulnerabilityTimeRemaining = 0.0f;
}

float UNeonDashComponent::GetStaminaRatio() const
{
	if (MaxStamina <= 0.0f)
	{
		return 0.0f;
	}
	return FMath::Clamp(Stamina / MaxStamina, 0.0f, 1.0f);
}
