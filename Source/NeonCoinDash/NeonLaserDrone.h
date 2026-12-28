#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeonLaserDrone.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

UCLASS()
class NEONCOINDASH_API ANeonLaserDrone : public AActor
{
	GENERATED_BODY()

public:
	ANeonLaserDrone();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float PatrolAmplitudeY = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float PatrolSpeed = 1.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float PhaseOffset = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float TelegraphDuration = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float FireDuration = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float IdleDuration = 1.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float TimePenaltySeconds = 3.0f;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleBeamOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> DroneBody;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BeamMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> BeamTrigger;

private:
	enum class EDroneState : uint8 { Idle, Telegraph, Firing };
	EDroneState State = EDroneState::Idle;
	FVector BaseLocation = FVector::ZeroVector;
	float Elapsed = 0.0f;
	float StateTimer = 1.0f;
};
