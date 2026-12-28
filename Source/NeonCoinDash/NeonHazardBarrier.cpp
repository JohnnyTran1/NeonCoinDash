#include "NeonHazardBarrier.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "NeonBurstRing.h"
#include "NeonCoinDashGameMode.h"
#include "NeonRunnerCharacter.h"

ANeonHazardBarrier::ANeonHazardBarrier()
{
	PrimaryActorTick.bCanEverTick = true;

	HitBox = CreateDefaultSubobject<UBoxComponent>(TEXT("HitBox"));
	HitBox->SetBoxExtent(FVector(24.0f, 165.0f, 52.0f));
	HitBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	HitBox->SetGenerateOverlapEvents(true);
	SetRootComponent(HitBox);

	VisualRoot = CreateDefaultSubobject<USceneComponent>(TEXT("VisualRoot"));
	VisualRoot->SetupAttachment(HitBox);
}

void ANeonHazardBarrier::BeginPlay()
{
	Super::BeginPlay();
	BaseLocation = GetActorLocation();
	HitBox->OnComponentBeginOverlap.AddDynamic(this, &ANeonHazardBarrier::HandleOverlapBegin);
	if (VisualParts.Num() == 0)
	{
		RebuildVisuals(CachedGateWidth);
	}
}

UStaticMeshComponent* ANeonHazardBarrier::AddPart(
	const FName& Name,
	const TCHAR* MeshPath,
	const TCHAR* MatPath,
	const FVector& Loc,
	const FRotator& Rot,
	const FVector& Scale,
	bool bEnableCollision)
{
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this, Name);
	if (!Part)
	{
		return nullptr;
	}
	Part->SetupAttachment(VisualRoot);
	Part->SetRelativeLocationAndRotation(Loc, Rot);
	Part->SetRelativeScale3D(Scale);
	Part->SetCollisionEnabled(bEnableCollision ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	if (bEnableCollision)
	{
		Part->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
		Part->SetGenerateOverlapEvents(true);
		Part->OnComponentBeginOverlap.AddDynamic(this, &ANeonHazardBarrier::HandleOverlapBegin);
	}
	Part->SetCastShadow(false);

	if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, MeshPath))
	{
		Part->SetStaticMesh(Mesh);
	}
	if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, MatPath))
	{
		Part->SetMaterial(0, Mat);
	}
	Part->RegisterComponent();
	VisualParts.Add(Part);
	return Part;
}

void ANeonHazardBarrier::SetHazardStyle(ENeonHazardStyle NewStyle, float GateWidth)
{
	HazardStyle = NewStyle;
	CachedGateWidth = GateWidth;
	if (HasActorBegunPlay() || GetWorld())
	{
		RebuildVisuals(GateWidth);
	}
}

void ANeonHazardBarrier::RebuildVisuals(float GateWidth)
{
	for (UStaticMeshComponent* Old : VisualParts)
	{
		if (Old)
		{
			Old->DestroyComponent();
		}
	}
	VisualParts.Reset();

	const TCHAR* CylPath = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	const TCHAR* SphPath = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	const TCHAR* CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");

	const TCHAR* MatCarbon  = TEXT("/Game/Meshes/Obstacles/M_Barrier_DarkCarbon.M_Barrier_DarkCarbon");
	const TCHAR* MatSteel   = TEXT("/Game/Meshes/Obstacles/M_Barrier_SteelTrim.M_Barrier_SteelTrim");
	const TCHAR* MatCyan    = TEXT("/Game/Materials/Synthwave/M_Synth_NeonCyan.M_Synth_NeonCyan");
	const TCHAR* MatMagenta = TEXT("/Game/Materials/Synthwave/M_Synth_NeonMagenta.M_Synth_NeonMagenta");
	const TCHAR* MatGold    = TEXT("/Game/Materials/Synthwave/M_Synth_NeonGold.M_Synth_NeonGold");

	if (HazardStyle == ENeonHazardStyle::EnergySweeper)
	{
		// Armored cyber-emitter pylons + twin glowing cylindrical plasma beams + orb caps
		HitBox->SetBoxExtent(FVector(22.0f, 175.0f, 55.0f));
		HitBox->SetGenerateOverlapEvents(true);

		AddPart(TEXT("BasePodL"),   CubePath, MatCarbon,  FVector(0.0f, -175.0f, -58.0f), FRotator::ZeroRotator, FVector(0.65f, 0.55f, 0.35f));
		AddPart(TEXT("BasePodR"),   CubePath, MatCarbon,  FVector(0.0f,  175.0f, -58.0f), FRotator::ZeroRotator, FVector(0.65f, 0.55f, 0.35f));
		AddPart(TEXT("PylonL"),     CylPath,  MatSteel,   FVector(0.0f, -175.0f,   2.0f), FRotator::ZeroRotator, FVector(0.28f, 0.28f, 1.35f));
		AddPart(TEXT("PylonR"),     CylPath,  MatSteel,   FVector(0.0f,  175.0f,   2.0f), FRotator::ZeroRotator, FVector(0.28f, 0.28f, 1.35f));
		AddPart(TEXT("CapL"),       SphPath,  MatCyan,    FVector(0.0f, -175.0f,  72.0f), FRotator::ZeroRotator, FVector(0.32f, 0.32f, 0.32f));
		AddPart(TEXT("CapR"),       SphPath,  MatCyan,    FVector(0.0f,  175.0f,  72.0f), FRotator::ZeroRotator, FVector(0.32f, 0.32f, 0.32f));
		// Twin round glowing laser tubes (never flat blocks!)
		AddPart(TEXT("BeamTop"),    CylPath,  MatMagenta, FVector(0.0f,    0.0f,  34.0f), FRotator(0.0f, 0.0f, 90.0f), FVector(0.16f, 0.16f, 3.45f));
		AddPart(TEXT("BeamMid"),    CylPath,  MatMagenta, FVector(0.0f,    0.0f, -12.0f), FRotator(0.0f, 0.0f, 90.0f), FVector(0.16f, 0.16f, 3.45f));
		// Floating diamond energy core
		AddPart(TEXT("Core"),       SphPath,  MatGold,    FVector(0.0f,    0.0f,  11.0f), FRotator::ZeroRotator, FVector(0.28f, 0.45f, 0.28f));
	}
	else if (HazardStyle == ENeonHazardStyle::OverheadGate)
	{
		// Flanking armored arch pillars + suspended twin plasma tubes leaving a clean slide/roll gap underneath
		const float HalfW = FMath::Max(360.0f, GateWidth * 0.5f);
		HitBox->SetBoxExtent(FVector(24.0f, HalfW - 20.0f, 36.0f));
		HitBox->SetGenerateOverlapEvents(true);

		AddPart(TEXT("GatePillarL"), CylPath, MatCarbon,  FVector(0.0f, -HalfW, -10.0f), FRotator::ZeroRotator, FVector(0.45f, 0.45f, 2.8f));
		AddPart(TEXT("GatePillarR"), CylPath, MatCarbon,  FVector(0.0f,  HalfW, -10.0f), FRotator::ZeroRotator, FVector(0.45f, 0.45f, 2.8f));
		AddPart(TEXT("GateRingL"),   SphPath, MatCyan,    FVector(0.0f, -HalfW,  96.0f), FRotator::ZeroRotator, FVector(0.46f, 0.46f, 0.46f));
		AddPart(TEXT("GateRingR"),   SphPath, MatCyan,    FVector(0.0f,  HalfW,  96.0f), FRotator::ZeroRotator, FVector(0.46f, 0.46f, 0.46f));
		AddPart(TEXT("ArchBeamTop"), CylPath, MatSteel,   FVector(0.0f,   0.0f,  96.0f), FRotator(0.0f, 0.0f, 90.0f), FVector(0.20f, 0.20f, (GateWidth / 100.0f)));
		AddPart(TEXT("LaserLow"),    CylPath, MatMagenta, FVector(0.0f,   0.0f,  -8.0f), FRotator(0.0f, 0.0f, 90.0f), FVector(0.18f, 0.18f, (GateWidth / 100.0f) - 0.15f));
		AddPart(TEXT("LaserHigh"),   CylPath, MatMagenta, FVector(0.0f,   0.0f,  30.0f), FRotator(0.0f, 0.0f, 90.0f), FVector(0.15f, 0.15f, (GateWidth / 100.0f) - 0.15f));
	}
	else // SpinningCross
	{
		// Central armored turret hub + glowing top orb + two rotating intersecting plasma blades
		HitBox->SetBoxExtent(FVector(16.0f, 16.0f, 16.0f));
		HitBox->SetGenerateOverlapEvents(false);

		AddPart(TEXT("HubBase"),    CylPath, MatCarbon,  FVector(0.0f, 0.0f, -40.0f), FRotator::ZeroRotator, FVector(0.85f, 0.85f, 0.90f));
		AddPart(TEXT("HubCore"),    CylPath, MatSteel,   FVector(0.0f, 0.0f,  18.0f), FRotator::ZeroRotator, FVector(0.55f, 0.55f, 0.65f));
		AddPart(TEXT("HubDome"),    SphPath, MatCyan,    FVector(0.0f, 0.0f,  58.0f), FRotator::ZeroRotator, FVector(0.50f, 0.50f, 0.50f));
		AddPart(TEXT("BladeX"),     CylPath, MatMagenta, FVector(0.0f, 0.0f,   6.0f), FRotator(90.0f, 0.0f, 0.0f), FVector(0.18f, 0.18f, 4.6f), true);
		AddPart(TEXT("BladeY"),     CylPath, MatMagenta, FVector(0.0f, 0.0f,   6.0f), FRotator(0.0f, 0.0f, 90.0f), FVector(0.18f, 0.18f, 4.6f), true);
		AddPart(TEXT("Tip1"),       SphPath, MatGold,    FVector( 232.0f, 0.0f, 6.0f), FRotator::ZeroRotator, FVector(0.28f, 0.28f, 0.28f));
		AddPart(TEXT("Tip2"),       SphPath, MatGold,    FVector(-232.0f, 0.0f, 6.0f), FRotator::ZeroRotator, FVector(0.28f, 0.28f, 0.28f));
		AddPart(TEXT("Tip3"),       SphPath, MatGold,    FVector(0.0f,  232.0f, 6.0f), FRotator::ZeroRotator, FVector(0.28f, 0.28f, 0.28f));
		AddPart(TEXT("Tip4"),       SphPath, MatGold,    FVector(0.0f, -232.0f, 6.0f), FRotator::ZeroRotator, FVector(0.28f, 0.28f, 0.28f));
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
	if (HazardStyle == ENeonHazardStyle::SpinningCross)
	{
		VisualRoot->AddLocalRotation(FRotator(0.0f, SpinSpeedDegPerSec * DeltaSeconds, 0.0f));
	}
	else if (!MoveOffset.IsNearlyZero())
	{
		SetActorLocation(ComputeOscillatingLocation(BaseLocation, MoveOffset, MoveSpeed, ElapsedTime, PhaseOffset));
	}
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
