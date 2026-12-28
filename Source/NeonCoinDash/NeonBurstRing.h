#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeonBurstRing.generated.h"

class UStaticMeshComponent;

UCLASS()
class NEONCOINDASH_API ANeonBurstRing : public AActor
{
	GENERATED_BODY()

public:
	ANeonBurstRing();

	virtual void Tick(float DeltaSeconds) override;

	static void SpawnBurst(UWorld* World, const FVector& Location, const TCHAR* MaterialPath, float EndScale = 2.6f, float Duration = 0.35f);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> RingMesh;

private:
	float Elapsed = 0.0f;
	float LifeSeconds = 0.35f;
	float TargetScale = 2.6f;
};
