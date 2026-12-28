#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeonFallingPlatform.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

UCLASS()
class NEONCOINDASH_API ANeonFallingPlatform : public AActor
{
	GENERATED_BODY()

public:
	ANeonFallingPlatform();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float CollapseDelay = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float RespawnDelay = 3.2f;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleStepBegin(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> TileMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> StepTrigger;

private:
	enum class ETileState : uint8 { Solid, Shaking, Dropped };
	ETileState State = ETileState::Solid;
	FVector BaseLocation = FVector::ZeroVector;
	float Timer = 0.0f;
};
