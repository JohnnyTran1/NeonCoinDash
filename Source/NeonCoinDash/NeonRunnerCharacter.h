#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "NeonRunnerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UNeonDashComponent;

UENUM(BlueprintType)
enum class ENeonRunnerStance : uint8
{
	Standing,
	Crouching,
	Sliding,
	DodgeRolling
};

UCLASS()
class NEONCOINDASH_API ANeonRunnerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ANeonRunnerCharacter();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	bool TriggerHazardRespawn();

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void SetSpawnPoint(const FVector& Location, const FRotator& Rotation);

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void TriggerBoost(const FVector& Direction, float BoostSpeed, float UpwardKick = 120.0f);

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void GrantBriefInvulnerability(float Seconds);

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void StartSlide(const FVector& Direction);

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void StartDodgeRoll(const FVector& Direction);

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	ENeonRunnerStance GetRunnerStance() const { return CurrentStance; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	bool IsInvulnerable() const;

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	UNeonDashComponent* GetDashComponent() const { return DashComponent; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	float GetRollCooldownRemaining() const { return RollCooldownRemaining; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Movement")
	float WalkSpeed = 620.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Movement")
	float DashSpeed = 1080.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Movement")
	float CrouchSpeed = 340.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Movement")
	float SlideInitialSpeed = 1140.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Movement")
	float SlideDuration = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Movement")
	float SlideCooldown = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Movement")
	float DodgeRollSpeed = 1220.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Movement")
	float DodgeRollDuration = 0.46f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Movement")
	float DodgeRollCooldown = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Capsule")
	float StandingHalfHeight = 88.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Capsule")
	float CrouchedHalfHeight = 48.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Camera")
	float MouseYawSensitivity = 0.32f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Camera")
	float MousePitchSensitivity = 0.28f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Camera")
	float MinViewPitch = -65.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Camera")
	float MaxViewPitch = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash|Rules")
	float FallRespawnZ = -350.0f;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> FallbackBodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NeonCoinDash")
	TObjectPtr<UNeonDashComponent> DashComponent;

private:
	void UpdateStanceTimers(float DeltaSeconds, bool bWantsCrouch);
	void ApplyVisualPose(float DeltaSeconds);
	void SetCapsuleHalfHeightSmooth(float TargetHalfHeight, float DeltaSeconds);

	FTransform SpawnTransform;
	ENeonRunnerStance CurrentStance = ENeonRunnerStance::Standing;
	FVector ActionDirection = FVector::ForwardVector;
	float SlideTimeRemaining = 0.0f;
	float SlideCooldownRemaining = 0.0f;
	float RollTimeRemaining = 0.0f;
	float RollCooldownRemaining = 0.0f;
	float HitCooldownRemaining = 0.0f;
	float BoostTimeRemaining = 0.0f;
	float CurrentCapsuleHalfHeight = 88.0f;
	FRotator BaseMeshRotation = FRotator(0.0f, -90.0f, 0.0f);

	bool bWasJumpDown = false;
	bool bWasRestartDown = false;
	bool bWasPauseDown = false;
	bool bWasLeftClickDown = false;
	bool bWasCrouchDown = false;
	bool bWasRollDown = false;
	bool bWasDashDown = false;
};
