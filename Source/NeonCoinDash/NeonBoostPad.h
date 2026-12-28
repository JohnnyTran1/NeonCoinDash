#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeonBoostPad.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

UCLASS()
class NEONCOINDASH_API ANeonBoostPad : public AActor
{
	GENERATED_BODY()

public:
	ANeonBoostPad();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float BoostImpulseSpeed = 1620.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float UpwardKick = 120.0f;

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
	TObjectPtr<UBoxComponent> TriggerBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PadMesh;

private:
	float CooldownUntil = 0.0f;
};
