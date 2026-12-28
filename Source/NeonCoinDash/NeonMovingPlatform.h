#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeonMovingPlatform.generated.h"

class UStaticMeshComponent;

UCLASS()
class NEONCOINDASH_API ANeonMovingPlatform : public AActor
{
	GENERATED_BODY()

public:
	ANeonMovingPlatform();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	FVector MoveOffset = FVector(0.0f, 240.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float MoveSpeed = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float PhaseOffset = 0.0f;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PlatformMesh;

private:
	FVector BaseLocation = FVector::ZeroVector;
	float Elapsed = 0.0f;
};
