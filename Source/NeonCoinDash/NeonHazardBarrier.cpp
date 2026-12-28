#include "NeonHazardBarrier.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NeonBurstRing.h"
#include "NeonCoinDashGameMode.h"
#include "NeonRunnerCharacter.h"
#include "UObject/ConstructorHelpers.h"

ANeonHazardBarrier::ANeonHazardBarrier()
{
	PrimaryActorTick.bCanEverTick = true;

	BarrierMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BarrierMesh"));
	BarrierMesh->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	BarrierMesh->SetGenerateOverlapEvents(true);
	BarrierMesh->SetRelativeScale3D(FVector(0.35f, 3.2f, 1.3f));
	SetRootComponent(BarrierMesh);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		BarrierMesh->SetStaticMesh(CubeMesh.Object);
	}
}

void ANeonHazardBarrier::BeginPlay()
{
	Super::BeginPlay();
	BaseLocation = GetActorLocation();
	BarrierMesh->OnComponentBeginOverlap.AddDynamic(this, &ANeonHazardBarrier::HandleOverlapBegin);

	if (UMaterialInterface* NeonMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/Synthwave/M_Synth_NeonMagenta.M_Synth_NeonMagenta")))
	{
		BarrierMesh->SetMaterial(0, NeonMat);
	}
	else if (UMaterialInstanceDynamic* Mat = BarrierMesh->CreateDynamicMaterialInstance(0))
	{
		Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.0f, 0.08f, 0.35f, 1.0f));
	}
}

FVector ANeonHazardBarrier::ComputeOscillatingLocation(const FVector& Origin, const FVector& Offset, float Speed, float TimeSeconds, float PhaseOffset)
{
	return Origin + Offset * FMath::Sin(TimeSeconds * Speed + PhaseOffset);
}

void ANeonHazardBarrier::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ElapsedTime += DeltaSeconds;
	SetActorLocation(ComputeOscillatingLocation(BaseLocation, MoveOffset, MoveSpeed, ElapsedTime, PhaseOffset));
}

void ANeonHazardBarrier::HandleOverlapBegin(
	UPrimitiveComponent* /*OverlappedComponent*/,
	AActor* OtherActor,
	UPrimitiveComponent* /*OtherComp*/,
	int32 /*OtherBodyIndex*/,
	bool /*bFromSweep*/,
	const FHitResult& /*SweepResult*/)
{
	if (ANeonRunnerCharacter* Runner = Cast<ANeonRunnerCharacter>(OtherActor))
	{
		if (Runner->IsInvulnerable())
		{
			return;
		}
		if (UWorld* World = GetWorld())
		{
			if (ANeonCoinDashGameMode* GameMode = World->GetAuthGameMode<ANeonCoinDashGameMode>())
			{
				if (GameMode->TryConsumeShield())
				{
					ANeonBurstRing::SpawnBurst(World, Runner->GetActorLocation(), TEXT("/Game/Materials/Synthwave/M_Synth_NeonCyan.M_Synth_NeonCyan"), 3.2f, 0.35f);
					Runner->GrantBriefInvulnerability(0.75f);
					return;
				}
				if (Runner->TriggerHazardRespawn())
				{
					ANeonBurstRing::SpawnBurst(World, Runner->GetActorLocation(), TEXT("/Game/Materials/Synthwave/M_Synth_NeonMagenta.M_Synth_NeonMagenta"), 3.4f, 0.40f);
					GameMode->ApplyHazardPenalty(TimePenaltySeconds);
				}
			}
		}
	}
}
