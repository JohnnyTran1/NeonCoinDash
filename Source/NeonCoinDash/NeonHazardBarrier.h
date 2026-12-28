#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeonHazardBarrier.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class ENeonHazardStyle : uint8
{
	EnergySweeper,
	OverheadGate,
	SpinningCross
};

UCLASS()
class NEONCOINDASH_API ANeonHazardBarrier : public AActor
{
	GENERATED_BODY()

public:
	ANeonHazardBarrier();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void SetHazardStyle(ENeonHazardStyle NewStyle, float GateWidth = 1050.0f);

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	ENeonHazardStyle GetHazardStyle() const { return HazardStyle; }

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	static FVector ComputeOscillatingLocation(const FVector& Origin, const FVector& Offset, float Speed, float TimeSeconds, float PhaseOffset = 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	ENeonHazardStyle HazardStyle = ENeonHazardStyle::EnergySweeper;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	FVector MoveOffset = FVector(0.0f, 340.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash", meta = (ClampMin = "0.0"))
	float MoveSpeed = 1.45f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float PhaseOffset = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float SpinSpeedDegPerSec = 95.0f;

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
	TObjectPtr<UBoxComponent> HitBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> VisualRoot;

private:
	void RebuildVisuals(float GateWidth);
	UStaticMeshComponent* AddPart(const FName& Name, const TCHAR* MeshPath, const TCHAR* MatPath, const FVector& Loc, const FRotator& Rot, const FVector& Scale, bool bEnableCollision = false);

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> VisualParts;

	FVector BaseLocation = FVector::ZeroVector;
	float ElapsedTime = 0.0f;
	float CachedGateWidth = 1050.0f;
};
