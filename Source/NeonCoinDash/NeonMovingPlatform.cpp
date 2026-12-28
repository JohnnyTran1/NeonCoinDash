#include "NeonMovingPlatform.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ANeonMovingPlatform::ANeonMovingPlatform()
{
	PrimaryActorTick.bCanEverTick = true;

	PlatformMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlatformMesh"));
	PlatformMesh->SetMobility(EComponentMobility::Movable);
	PlatformMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	PlatformMesh->SetRelativeScale3D(FVector(3.4f, 3.0f, 0.35f));
	SetRootComponent(PlatformMesh);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		PlatformMesh->SetStaticMesh(CubeMesh.Object);
	}
}

void ANeonMovingPlatform::BeginPlay()
{
	Super::BeginPlay();
	BaseLocation = GetActorLocation();
	if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/Synthwave/M_Synth_NeonGrid.M_Synth_NeonGrid")))
	{
		PlatformMesh->SetMaterial(0, Mat);
	}
}

void ANeonMovingPlatform::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Elapsed += DeltaSeconds;
	SetActorLocation(BaseLocation + MoveOffset * FMath::Sin(Elapsed * MoveSpeed + PhaseOffset));
}
