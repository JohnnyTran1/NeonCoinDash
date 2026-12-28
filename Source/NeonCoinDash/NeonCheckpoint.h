#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeonCheckpoint.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

UCLASS()
class NEONCOINDASH_API ANeonCheckpoint : public AActor
{
	GENERATED_BODY()

public:
	ANeonCheckpoint();

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	bool IsActivated() const { return bActivated; }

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
	TObjectPtr<UStaticMeshComponent> PostLeft;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PostRight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> TopBar;

private:
	void ApplyMaterial();

	bool bActivated = false;
};
