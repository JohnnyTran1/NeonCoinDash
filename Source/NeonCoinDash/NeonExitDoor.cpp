#include "NeonExitDoor.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NeonCoinDashGameMode.h"
#include "NeonRunnerCharacter.h"
#include "UObject/ConstructorHelpers.h"

ANeonExitDoor::ANeonExitDoor()
{
	PrimaryActorTick.bCanEverTick = true;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetBoxExtent(FVector(95.0f, 165.0f, 205.0f));
	TriggerBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	TriggerBox->SetGenerateOverlapEvents(true);
	SetRootComponent(TriggerBox);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));

	FrameLeft = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FrameLeft"));
	FrameLeft->SetupAttachment(TriggerBox);
	FrameLeft->SetRelativeLocation(FVector(0.0f, -165.0f, 0.0f));
	FrameLeft->SetRelativeScale3D(FVector(0.55f, 0.45f, 4.2f));
	FrameLeft->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

	FrameRight = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FrameRight"));
	FrameRight->SetupAttachment(TriggerBox);
	FrameRight->SetRelativeLocation(FVector(0.0f, 165.0f, 0.0f));
	FrameRight->SetRelativeScale3D(FVector(0.55f, 0.45f, 4.2f));
	FrameRight->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

	FrameTop = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FrameTop"));
	FrameTop->SetupAttachment(TriggerBox);
	FrameTop->SetRelativeLocation(FVector(0.0f, 0.0f, 210.0f));
	FrameTop->SetRelativeScale3D(FVector(0.6f, 3.85f, 0.5f));
	FrameTop->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

	PortalPanel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PortalPanel"));
	PortalPanel->SetupAttachment(TriggerBox);
	PortalPanel->SetRelativeScale3D(FVector(0.18f, 2.95f, 3.75f));
	PortalPanel->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (CubeMesh.Succeeded())
	{
		FrameLeft->SetStaticMesh(CubeMesh.Object);
		FrameRight->SetStaticMesh(CubeMesh.Object);
		FrameTop->SetStaticMesh(CubeMesh.Object);
		PortalPanel->SetStaticMesh(CubeMesh.Object);
	}

	PortalLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PortalLight"));
	PortalLight->SetupAttachment(TriggerBox);
	PortalLight->SetRelativeLocation(FVector(-140.0f, 0.0f, 80.0f));
	PortalLight->SetIntensityUnits(ELightUnits::Candelas);
	PortalLight->SetIntensity(3.0f);
	PortalLight->SetAttenuationRadius(1700.0f);
}

void ANeonExitDoor::BeginPlay()
{
	Super::BeginPlay();
	TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &ANeonExitDoor::HandleOverlapBegin);
	ApplyDoorVisuals();
}

void ANeonExitDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	PulseTime += DeltaSeconds;
	if (PortalLight)
	{
		const float BaseIntensity = bDoorOpen ? 6.0f : 3.0f;
		const float Pulse = bDoorOpen ? 0.6f * FMath::Sin(PulseTime * 4.0f) : 0.25f * FMath::Sin(PulseTime * 2.0f);
		PortalLight->SetIntensity(BaseIntensity + Pulse);
	}
}

void ANeonExitDoor::SetDoorOpen(bool bOpen)
{
	if (bDoorOpen == bOpen)
	{
		return;
	}
	bDoorOpen = bOpen;
	ApplyDoorVisuals();
}

void ANeonExitDoor::ApplyDoorVisuals()
{
	const TCHAR* PortalPath = bDoorOpen
		? TEXT("/Game/Materials/Synthwave/M_Synth_NeonGreen.M_Synth_NeonGreen")
		: TEXT("/Game/Materials/Synthwave/M_Synth_NeonMagenta.M_Synth_NeonMagenta");
	const TCHAR* FramePath = TEXT("/Game/Materials/Synthwave/M_Synth_NeonCyan.M_Synth_NeonCyan");

	if (UMaterialInterface* PMat = LoadObject<UMaterialInterface>(nullptr, PortalPath))
	{
		PortalPanel->SetMaterial(0, PMat);
	}
	if (UMaterialInterface* FMat = LoadObject<UMaterialInterface>(nullptr, FramePath))
	{
		for (UStaticMeshComponent* Frame : { FrameLeft.Get(), FrameRight.Get(), FrameTop.Get() })
		{
			Frame->SetMaterial(0, FMat);
		}
	}

	if (PortalLight)
	{
		PortalLight->SetLightColor(bDoorOpen
			? FLinearColor(0.12f, 1.0f, 0.45f, 1.0f)
			: FLinearColor(1.0f, 0.2f, 0.35f, 1.0f));
	}
}

void ANeonExitDoor::HandleOverlapBegin(
	UPrimitiveComponent* /*OverlappedComponent*/,
	AActor* OtherActor,
	UPrimitiveComponent* /*OtherComp*/,
	int32 /*OtherBodyIndex*/,
	bool /*bFromSweep*/,
	const FHitResult& /*SweepResult*/)
{
	if (!bDoorOpen || bTransitionTriggered)
	{
		return;
	}

	if (Cast<ANeonRunnerCharacter>(OtherActor))
	{
		bTransitionTriggered = true;
		if (UWorld* World = GetWorld())
		{
			if (ANeonCoinDashGameMode* GameMode = World->GetAuthGameMode<ANeonCoinDashGameMode>())
			{
				GameMode->CompleteLevelAndAdvance();
			}
		}
	}
}
