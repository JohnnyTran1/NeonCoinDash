#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NeonPowerUp.generated.h"

class USphereComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class ENeonPowerUpType : uint8
{
	Shield,
	Magnet,
	SlowMo
};

UCLASS()
class NEONCOINDASH_API ANeonPowerUp : public AActor
{
	GENERATED_BODY()

public:
	ANeonPowerUp();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category = "NeonCoinDash")
	void SetPowerUpType(ENeonPowerUpType NewType);

	UFUNCTION(BlueprintPure, Category = "NeonCoinDash")
	ENeonPowerUpType GetPowerUpType() const { return PowerUpType; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	ENeonPowerUpType PowerUpType = ENeonPowerUpType::Shield;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeonCoinDash")
	float DurationSeconds = 7.0f;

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
	TObjectPtr<UStaticMeshComponent> OrbMesh;

private:
	void ApplyMaterial();

	FVector BaseLocation = FVector::ZeroVector;
	float Elapsed = 0.0f;
	bool bCollected = false;
};
