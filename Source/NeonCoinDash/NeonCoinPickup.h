#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeonCoinPickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;

UCLASS()
class NEONCOINDASH_API ANeonCoinPickup : public AActor
{
	GENERATED_BODY()

public:
	ANeonCoinPickup();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	bool TryCollect(AActor* Collector);

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	bool IsCollected() const { return bCollected; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash", meta = (ClampMin = "1"))
	int32 PointValue = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float SpinSpeedDegPerSec = 140.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float BobAmplitude = 14.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float BobFrequency = 2.6f;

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
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CoinMesh;

private:
	FVector BaseLocation = FVector::ZeroVector;
	float ElapsedTime = 0.0f;
	bool bCollected = false;
};
