#include "NeonBurstRing.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ANeonBurstRing::ANeonBurstRing()
{
	PrimaryActorTick.bCanEverTick = true;

	RingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RingMesh"));
	RingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RingMesh->SetCastShadow(false);
	RingMesh->SetRelativeScale3D(FVector(0.35f, 0.35f, 0.06f));
	SetRootComponent(RingMesh);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylMesh.Succeeded())
	{
		RingMesh->SetStaticMesh(CylMesh.Object);
	}
}

void ANeonBurstRing::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Elapsed += DeltaSeconds;
	const float Alpha = FMath::Clamp(Elapsed / FMath::Max(0.05f, LifeSeconds), 0.0f, 1.0f);
	const float XY = FMath::Lerp(0.35f, TargetScale, Alpha);
	const float Z = FMath::Lerp(0.14f, 0.01f, Alpha);
	RingMesh->SetRelativeScale3D(FVector(XY, XY, Z));
	if (Alpha >= 1.0f)
	{
		Destroy();
	}
}

void ANeonBurstRing::SpawnBurst(UWorld* World, const FVector& Location, const TCHAR* MaterialPath, float EndScale, float Duration)
{
	if (!World)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ANeonBurstRing* Ring = World->SpawnActor<ANeonBurstRing>(Location, FRotator::ZeroRotator, Params))
	{
		Ring->LifeSeconds = Duration;
		Ring->TargetScale = EndScale;
		if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, MaterialPath))
		{
			Ring->RingMesh->SetMaterial(0, Mat);
		}
	}
}
