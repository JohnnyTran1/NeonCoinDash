#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeonHazardBarrier.generated.h"

class UStaticMeshComponent;

UCLASS()
class NEONCOINDASH_API ANeonHazardBarrier : public AActor
{
	GENERATED_BODY()

public:
	ANeonHazardBarrier();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	static FVector ComputeOscillatingLocation(const FVector& Origin, const FVector& Offset, float Speed, float TimeSeconds, float PhaseOffset = 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	FVector MoveOffset = FVector(0.0f, 380.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash", meta = (ClampMin = "0.0"))
	float MoveSpeed = 1.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float PhaseOffset = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash", meta = (ClampMin = "0.0"))
	float TimePenaltySeconds = 3.0f;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleOverlapBegin(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BarrierMesh;

private:
	FVector BaseLocation = FVector::ZeroVector;
	float ElapsedTime = 0.0f;
};
