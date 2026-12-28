#include "NeonStormWall.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "NeonCoinDashGameMode.h"
#include "NeonRunnerCharacter.h"
#include "UObject/ConstructorHelpers.h"

ANeonStormWall::ANeonStormWall()
{
	PrimaryActorTick.bCanEverTick = true;

	KillBox = CreateDefaultSubobject<UBoxComponent>(TEXT("KillBox"));
	KillBox->SetBoxExtent(FVector(55.0f, 800.0f, 450.0f));
	KillBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	KillBox->SetGenerateOverlapEvents(true);
	SetRootComponent(KillBox);

	WallMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WallMesh"));
	WallMesh->SetupAttachment(KillBox);
	WallMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WallMesh->SetRelativeScale3D(FVector(0.9f, 16.0f, 9.0f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		WallMesh->SetStaticMesh(CubeMesh.Object);
	}
}

void ANeonStormWall::BeginPlay()
{
	Super::BeginPlay();
	KillBox->OnComponentBeginOverlap.AddDynamic(this, &ANeonStormWall::HandleOverlapBegin);
	if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/Synthwave/M_Synth_NeonMagenta.M_Synth_NeonMagenta")))
	{
		WallMesh->SetMaterial(0, Mat);
	}
}

void ANeonStormWall::PushBackBehind(float CheckpointX)
{
	FVector Loc = GetActorLocation();
	Loc.X = FMath::Min(Loc.X, CheckpointX - 750.0f);
	SetActorLocation(Loc);
}

void ANeonStormWall::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HitCooldown > 0.0f)
	{
		HitCooldown = FMath::Max(0.0f, HitCooldown - DeltaSeconds);
	}
	UWorld* World = GetWorld();
	ANeonCoinDashGameMode* GM = World ? World->GetAuthGameMode<ANeonCoinDashGameMode>() : nullptr;
	if (!GM || GM->IsGamePaused() || GM->GetMatchState() != ENeonMatchState::Playing)
	{
		return;
	}
	AddActorWorldOffset(FVector(AdvanceSpeed * DeltaSeconds, 0.0f, 0.0f));
}

void ANeonStormWall::HandleOverlapBegin(
	UPrimitiveComponent* /*OverlappedComponent*/,
	AActor* OtherActor,
	UPrimitiveComponent* /*OtherComp*/,
	int32 /*OtherBodyIndex*/,
	bool /*bFromSweep*/,
	const FHitResult& /*SweepResult*/)
{
	if (HitCooldown > 0.0f)
	{
		return;
	}
	if (ANeonRunnerCharacter* Runner = Cast<ANeonRunnerCharacter>(OtherActor))
	{
		HitCooldown = 1.1f;
		if (UWorld* World = GetWorld())
		{
			if (ANeonCoinDashGameMode* GM = World->GetAuthGameMode<ANeonCoinDashGameMode>())
			{
				if (GM->TryConsumeShield())
				{
					PushBackBehind(Runner->GetActorLocation().X);
					return;
				}
				if (Runner->TriggerHazardRespawn())
				{
					GM->ApplyHazardPenalty(TimePenaltySeconds);
					PushBackBehind(Runner->GetActorLocation().X);
				}
			}
		}
	}
}
