#include "NeonBoostPad.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "NeonBurstRing.h"
#include "NeonCoinDashGameMode.h"
#include "NeonRunnerCharacter.h"
#include "UObject/ConstructorHelpers.h"

ANeonBoostPad::ANeonBoostPad()
{
	PrimaryActorTick.bCanEverTick = false;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetBoxExtent(FVector(140.0f, 110.0f, 45.0f));
	TriggerBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	TriggerBox->SetGenerateOverlapEvents(true);
	SetRootComponent(TriggerBox);

	PadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PadMesh"));
	PadMesh->SetupAttachment(TriggerBox);
	PadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PadMesh->SetRelativeScale3D(FVector(2.8f, 2.2f, 0.14f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		PadMesh->SetStaticMesh(CubeMesh.Object);
	}
}

void ANeonBoostPad::BeginPlay()
{
	Super::BeginPlay();
	TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &ANeonBoostPad::HandleOverlapBegin);
	if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/Synthwave/M_Synth_NeonCyan.M_Synth_NeonCyan")))
	{
		PadMesh->SetMaterial(0, Mat);
	}
}

void ANeonBoostPad::HandleOverlapBegin(
	UPrimitiveComponent* /*OverlappedComponent*/,
	AActor* OtherActor,
	UPrimitiveComponent* /*OtherComp*/,
	int32 /*OtherBodyIndex*/,
	bool /*bFromSweep*/,
	const FHitResult& /*SweepResult*/)
{
	UWorld* World = GetWorld();
	if (!World || World->GetTimeSeconds() < CooldownUntil)
	{
		return;
	}
	if (ANeonRunnerCharacter* Runner = Cast<ANeonRunnerCharacter>(OtherActor))
	{
		CooldownUntil = World->GetTimeSeconds() + 0.5f;
		const FVector BoostDir = GetActorForwardVector().GetSafeNormal2D();
		Runner->TriggerBoost(BoostDir, BoostImpulseSpeed, UpwardKick);
		ANeonBurstRing::SpawnBurst(World, GetActorLocation() + FVector(0.0f, 0.0f, 20.0f), TEXT("/Game/Materials/Synthwave/M_Synth_NeonCyan.M_Synth_NeonCyan"), 3.0f, 0.32f);
		if (ANeonCoinDashGameMode* GameMode = World->GetAuthGameMode<ANeonCoinDashGameMode>())
		{
			GameMode->PlaySynthSfx(TEXT("Boost"));
		}
	}
}
