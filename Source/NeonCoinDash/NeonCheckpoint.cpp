#include "NeonCheckpoint.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "NeonBurstRing.h"
#include "NeonCoinDashGameMode.h"
#include "NeonRunnerCharacter.h"
#include "UObject/ConstructorHelpers.h"

ANeonCheckpoint::ANeonCheckpoint()
{
	PrimaryActorTick.bCanEverTick = false;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetBoxExtent(FVector(55.0f, 520.0f, 180.0f));
	TriggerBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	TriggerBox->SetGenerateOverlapEvents(true);
	SetRootComponent(TriggerBox);

	PostLeft = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PostLeft"));
	PostLeft->SetupAttachment(TriggerBox);
	PostLeft->SetRelativeLocation(FVector(0.0f, -520.0f, 0.0f));
	PostLeft->SetRelativeScale3D(FVector(0.28f, 0.28f, 3.6f));
	PostLeft->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	PostRight = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PostRight"));
	PostRight->SetupAttachment(TriggerBox);
	PostRight->SetRelativeLocation(FVector(0.0f, 520.0f, 0.0f));
	PostRight->SetRelativeScale3D(FVector(0.28f, 0.28f, 3.6f));
	PostRight->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	TopBar = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TopBar"));
	TopBar->SetupAttachment(TriggerBox);
	TopBar->SetRelativeLocation(FVector(0.0f, 0.0f, 185.0f));
	TopBar->SetRelativeScale3D(FVector(0.26f, 10.6f, 0.24f));
	TopBar->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		PostLeft->SetStaticMesh(CubeMesh.Object);
		PostRight->SetStaticMesh(CubeMesh.Object);
		TopBar->SetStaticMesh(CubeMesh.Object);
	}
}

void ANeonCheckpoint::BeginPlay()
{
	Super::BeginPlay();
	TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &ANeonCheckpoint::HandleOverlapBegin);
	ApplyMaterial();
}

void ANeonCheckpoint::ApplyMaterial()
{
	const TCHAR* MatPath = bActivated
		? TEXT("/Game/Materials/Synthwave/M_Synth_NeonGreen.M_Synth_NeonGreen")
		: TEXT("/Game/Materials/Synthwave/M_Synth_NeonViolet.M_Synth_NeonViolet");
	if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, MatPath))
	{
		for (UStaticMeshComponent* M : { PostLeft.Get(), PostRight.Get(), TopBar.Get() })
		{
			M->SetMaterial(0, Mat);
		}
	}
}

void ANeonCheckpoint::HandleOverlapBegin(
	UPrimitiveComponent* /*OverlappedComponent*/,
	AActor* OtherActor,
	UPrimitiveComponent* /*OtherComp*/,
	int32 /*OtherBodyIndex*/,
	bool /*bFromSweep*/,
	const FHitResult& /*SweepResult*/)
{
	if (bActivated)
	{
		return;
	}
	if (ANeonRunnerCharacter* Runner = Cast<ANeonRunnerCharacter>(OtherActor))
	{
		bActivated = true;
		ApplyMaterial();
		Runner->SetSpawnPoint(GetActorLocation() + FVector(0.0f, 0.0f, 40.0f), FRotator::ZeroRotator);
		if (UWorld* World = GetWorld())
		{
			ANeonBurstRing::SpawnBurst(World, GetActorLocation() + FVector(0.0f, 0.0f, -60.0f), TEXT("/Game/Materials/Synthwave/M_Synth_NeonGreen.M_Synth_NeonGreen"), 4.2f, 0.45f);
			if (ANeonCoinDashGameMode* GameMode = World->GetAuthGameMode<ANeonCoinDashGameMode>())
			{
				GameMode->NotifyCheckpointReached(GetActorLocation().X);
			}
		}
	}
}
