#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeonStormWall.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

UCLASS()
class NEONCOINDASH_API ANeonStormWall : public AActor
{
	GENERATED_BODY()

public:
	ANeonStormWall();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void PushBackBehind(float CheckpointX);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float AdvanceSpeed = 190.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float TimePenaltySeconds = 4.0f;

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
	TObjectPtr<UBoxComponent> KillBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> WallMesh;

private:
	float HitCooldown = 0.0f;
};
