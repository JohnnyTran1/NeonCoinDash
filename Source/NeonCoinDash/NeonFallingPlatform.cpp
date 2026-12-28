#include "NeonFallingPlatform.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "NeonRunnerCharacter.h"
#include "UObject/ConstructorHelpers.h"

ANeonFallingPlatform::ANeonFallingPlatform()
{
	PrimaryActorTick.bCanEverTick = true;

	TileMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TileMesh"));
	TileMesh->SetMobility(EComponentMobility::Movable);
	TileMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	TileMesh->SetRelativeScale3D(FVector(3.2f, 3.0f, 0.35f));
	SetRootComponent(TileMesh);

	StepTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("StepTrigger"));
	StepTrigger->SetupAttachment(TileMesh);
	StepTrigger->SetBoxExtent(FVector(52.0f, 52.0f, 35.0f));
	StepTrigger->SetRelativeLocation(FVector(0.0f, 0.0f, 65.0f));
	StepTrigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	StepTrigger->SetGenerateOverlapEvents(true);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		TileMesh->SetStaticMesh(CubeMesh.Object);
	}
}

void ANeonFallingPlatform::BeginPlay()
{
	Super::BeginPlay();
	BaseLocation = GetActorLocation();
	StepTrigger->OnComponentBeginOverlap.AddDynamic(this, &ANeonFallingPlatform::HandleStepBegin);
	if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/Synthwave/M_Synth_NeonViolet.M_Synth_NeonViolet")))
	{
		TileMesh->SetMaterial(0, Mat);
	}
}

void ANeonFallingPlatform::HandleStepBegin(
	UPrimitiveComponent* /*OverlappedComponent*/,
	AActor* OtherActor,
	UPrimitiveComponent* /*OtherComp*/,
	int32 /*OtherBodyIndex*/,
	bool /*bFromSweep*/,
	const FHitResult& /*SweepResult*/)
{
	if (State == ETileState::Solid && Cast<ANeonRunnerCharacter>(OtherActor))
	{
		State = ETileState::Shaking;
		Timer = CollapseDelay;
		if (UMaterialInterface* WarnMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/Synthwave/M_Synth_NeonGold.M_Synth_NeonGold")))
		{
			TileMesh->SetMaterial(0, WarnMat);
		}
	}
}

void ANeonFallingPlatform::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (State == ETileState::Shaking)
	{
		Timer -= DeltaSeconds;
		const FVector Shake(0.0f, FMath::Sin(Timer * 65.0f) * 6.0f, 0.0f);
		SetActorLocation(BaseLocation + Shake);
		if (Timer <= 0.0f)
		{
			State = ETileState::Dropped;
			Timer = RespawnDelay;
			TileMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			SetActorHiddenInGame(true);
		}
	}
	else if (State == ETileState::Dropped)
	{
		Timer -= DeltaSeconds;
		if (Timer <= 0.0f)
		{
			State = ETileState::Solid;
			SetActorLocation(BaseLocation);
			SetActorHiddenInGame(false);
			TileMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/Synthwave/M_Synth_NeonViolet.M_Synth_NeonViolet")))
			{
				TileMesh->SetMaterial(0, Mat);
			}
		}
	}
}
