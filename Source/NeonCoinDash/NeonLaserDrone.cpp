#include "NeonLaserDrone.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "NeonCoinDashGameMode.h"
#include "NeonRunnerCharacter.h"
#include "UObject/ConstructorHelpers.h"

ANeonLaserDrone::ANeonLaserDrone()
{
	PrimaryActorTick.bCanEverTick = true;

	DroneBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DroneBody"));
	DroneBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DroneBody->SetRelativeScale3D(FVector(0.9f, 1.3f, 0.55f));
	SetRootComponent(DroneBody);

	BeamMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeamMesh"));
	BeamMesh->SetupAttachment(DroneBody);
	BeamMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BeamMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -260.0f));
	BeamMesh->SetRelativeScale3D(FVector(0.28f, 0.28f, 5.2f));
	BeamMesh->SetVisibility(false);

	BeamTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("BeamTrigger"));
	BeamTrigger->SetupAttachment(DroneBody);
	BeamTrigger->SetBoxExtent(FVector(28.0f, 28.0f, 250.0f));
	BeamTrigger->SetRelativeLocation(FVector(0.0f, 0.0f, -250.0f));
	BeamTrigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	BeamTrigger->SetGenerateOverlapEvents(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (SphereMesh.Succeeded())
	{
		DroneBody->SetStaticMesh(SphereMesh.Object);
	}
	if (CylMesh.Succeeded())
	{
		BeamMesh->SetStaticMesh(CylMesh.Object);
	}
}

void ANeonLaserDrone::BeginPlay()
{
	Super::BeginPlay();
	BaseLocation = GetActorLocation();
	StateTimer = IdleDuration;
	BeamTrigger->OnComponentBeginOverlap.AddDynamic(this, &ANeonLaserDrone::HandleBeamOverlap);

	if (UMaterialInterface* BodyMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/Synthwave/M_Synth_NeonViolet.M_Synth_NeonViolet")))
	{
		DroneBody->SetMaterial(0, BodyMat);
	}
}

void ANeonLaserDrone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Elapsed += DeltaSeconds;
	const float Y = FMath::Sin(Elapsed * PatrolSpeed + PhaseOffset) * PatrolAmplitudeY;
	const float Z = FMath::Sin(Elapsed * 2.5f + PhaseOffset) * 18.0f;
	SetActorLocation(BaseLocation + FVector(0.0f, Y, Z));

	StateTimer -= DeltaSeconds;
	if (State == EDroneState::Idle && StateTimer <= 0.0f)
	{
		State = EDroneState::Telegraph;
		StateTimer = TelegraphDuration;
		BeamMesh->SetVisibility(true);
		BeamMesh->SetRelativeScale3D(FVector(0.10f, 0.10f, 5.2f));
		if (UMaterialInterface* WarnMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/Synthwave/M_Synth_NeonGold.M_Synth_NeonGold")))
		{
			BeamMesh->SetMaterial(0, WarnMat);
		}
		BeamTrigger->SetGenerateOverlapEvents(false);
	}
	else if (State == EDroneState::Telegraph && StateTimer <= 0.0f)
	{
		State = EDroneState::Firing;
		StateTimer = FireDuration;
		BeamMesh->SetRelativeScale3D(FVector(0.42f, 0.42f, 5.2f));
		if (UMaterialInterface* FireMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/Synthwave/M_Synth_NeonMagenta.M_Synth_NeonMagenta")))
		{
			BeamMesh->SetMaterial(0, FireMat);
		}
		BeamTrigger->SetGenerateOverlapEvents(true);
	}
	else if (State == EDroneState::Firing && StateTimer <= 0.0f)
	{
		State = EDroneState::Idle;
		StateTimer = IdleDuration;
		BeamMesh->SetVisibility(false);
		BeamTrigger->SetGenerateOverlapEvents(false);
	}
}

void ANeonLaserDrone::HandleBeamOverlap(
	UPrimitiveComponent* /*OverlappedComponent*/,
	AActor* OtherActor,
	UPrimitiveComponent* /*OtherComp*/,
	int32 /*OtherBodyIndex*/,
	bool /*bFromSweep*/,
	const FHitResult& /*SweepResult*/)
{
	if (State != EDroneState::Firing)
	{
		return;
	}
	if (ANeonRunnerCharacter* Runner = Cast<ANeonRunnerCharacter>(OtherActor))
	{
		if (UWorld* World = GetWorld())
		{
			if (ANeonCoinDashGameMode* GM = World->GetAuthGameMode<ANeonCoinDashGameMode>())
			{
				if (GM->TryConsumeShield())
				{
					return;
				}
				if (Runner->TriggerHazardRespawn())
				{
					GM->ApplyHazardPenalty(TimePenaltySeconds);
				}
			}
		}
	}
}
