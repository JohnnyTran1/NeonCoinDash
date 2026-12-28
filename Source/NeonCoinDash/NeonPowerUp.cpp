#include "NeonPowerUp.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "NeonBurstRing.h"
#include "NeonCoinDashGameMode.h"
#include "NeonRunnerCharacter.h"
#include "UObject/ConstructorHelpers.h"

ANeonPowerUp::ANeonPowerUp()
{
	PrimaryActorTick.bCanEverTick = true;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->InitSphereRadius(74.0f);
	CollisionSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	CollisionSphere->SetGenerateOverlapEvents(true);
	SetRootComponent(CollisionSphere);

	OrbMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("OrbMesh"));
	OrbMesh->SetupAttachment(CollisionSphere);
	OrbMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	OrbMesh->SetRelativeScale3D(FVector(0.75f, 0.75f, 0.75f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		OrbMesh->SetStaticMesh(SphereMesh.Object);
	}
}

void ANeonPowerUp::BeginPlay()
{
	Super::BeginPlay();
	BaseLocation = GetActorLocation();
	CollisionSphere->OnComponentBeginOverlap.AddDynamic(this, &ANeonPowerUp::HandleOverlapBegin);
	ApplyMaterial();
}

void ANeonPowerUp::SetPowerUpType(ENeonPowerUpType NewType)
{
	PowerUpType = NewType;
	ApplyMaterial();
}

void ANeonPowerUp::ApplyMaterial()
{
	const TCHAR* MatPath = TEXT("/Game/Materials/Synthwave/M_Synth_NeonCyan.M_Synth_NeonCyan");
	if (PowerUpType == ENeonPowerUpType::Magnet)
	{
		MatPath = TEXT("/Game/Materials/Synthwave/M_Synth_NeonGold.M_Synth_NeonGold");
	}
	else if (PowerUpType == ENeonPowerUpType::SlowMo)
	{
		MatPath = TEXT("/Game/Materials/Synthwave/M_Synth_NeonViolet.M_Synth_NeonViolet");
	}
	if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, MatPath))
	{
		OrbMesh->SetMaterial(0, Mat);
	}
}

void ANeonPowerUp::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bCollected)
	{
		return;
	}
	Elapsed += DeltaSeconds;
	FVector Loc = BaseLocation;
	Loc.Z += FMath::Sin(Elapsed * 3.0f) * 18.0f;
	SetActorLocation(Loc);
	AddActorLocalRotation(FRotator(0.0f, 110.0f * DeltaSeconds, 0.0f));
}

void ANeonPowerUp::HandleOverlapBegin(
	UPrimitiveComponent* /*OverlappedComponent*/,
	AActor* OtherActor,
	UPrimitiveComponent* /*OtherComp*/,
	int32 /*OtherBodyIndex*/,
	bool /*bFromSweep*/,
	const FHitResult& /*SweepResult*/)
{
	if (bCollected || !Cast<ANeonRunnerCharacter>(OtherActor))
	{
		return;
	}

	bCollected = true;
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);

	if (UWorld* World = GetWorld())
	{
		const TCHAR* BurstMat = (PowerUpType == ENeonPowerUpType::Magnet)
			? TEXT("/Game/Materials/Synthwave/M_Synth_NeonGold.M_Synth_NeonGold")
			: (PowerUpType == ENeonPowerUpType::SlowMo
				? TEXT("/Game/Materials/Synthwave/M_Synth_NeonViolet.M_Synth_NeonViolet")
				: TEXT("/Game/Materials/Synthwave/M_Synth_NeonCyan.M_Synth_NeonCyan"));
		ANeonBurstRing::SpawnBurst(World, GetActorLocation(), BurstMat, 3.2f, 0.42f);

		if (ANeonCoinDashGameMode* GameMode = World->GetAuthGameMode<ANeonCoinDashGameMode>())
		{
			GameMode->ActivatePowerUp(PowerUpType, DurationSeconds);
		}
	}
}
