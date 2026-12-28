#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "NeonRunnerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;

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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float WalkSpeed = 620.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float DashSpeed = 1080.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float MouseYawSensitivity = 0.32f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float MousePitchSensitivity = 0.28f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float MinViewPitch = -65.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float MaxViewPitch = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float FallRespawnZ = -350.0f;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> FallbackBodyMesh;

private:
	FTransform SpawnTransform;
	float HitCooldownRemaining = 0.0f;
	bool bWasJumpDown = false;
	bool bWasRestartDown = false;
	bool bWasPauseDown = false;
	bool bWasLeftClickDown = false;
};
