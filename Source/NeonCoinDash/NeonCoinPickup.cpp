#include "NeonCoinPickup.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NeonCoinDashGameMode.h"
#include "UObject/ConstructorHelpers.h"

ANeonCoinPickup::ANeonCoinPickup()
{
	PrimaryActorTick.bCanEverTick = true;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->InitSphereRadius(68.0f);
	CollisionSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	CollisionSphere->SetGenerateOverlapEvents(true);
	SetRootComponent(CollisionSphere);

	CoinMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CoinMesh"));
	CoinMesh->SetupAttachment(CollisionSphere);
	CoinMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CoinMesh->SetRelativeRotation(FRotator(0.0f, 0.0f, 90.0f));
	CoinMesh->SetRelativeScale3D(FVector(0.82f, 0.82f, 0.16f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		CoinMesh->SetStaticMesh(CylinderMesh.Object);
	}
}

void ANeonCoinPickup::BeginPlay()
{
	Super::BeginPlay();
	BaseLocation = GetActorLocation();
	CollisionSphere->OnComponentBeginOverlap.AddDynamic(this, &ANeonCoinPickup::HandleOverlapBegin);

	if (UMaterialInterface* GoldMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/Synthwave/M_Synth_NeonGold.M_Synth_NeonGold")))
	{
		CoinMesh->SetMaterial(0, GoldMat);
	}
	else if (UMaterialInstanceDynamic* Mat = CoinMesh->CreateDynamicMaterialInstance(0))
	{
		Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.0f, 0.78f, 0.05f, 1.0f));
	}
}

void ANeonCoinPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bCollected)
	{
		ElapsedTime += DeltaSeconds;
		AddActorLocalRotation(FRotator(0.0f, SpinSpeedDegPerSec * DeltaSeconds, 0.0f));
		FVector NewLocation = BaseLocation;
		NewLocation.Z += FMath::Sin(ElapsedTime * BobFrequency) * BobAmplitude;
		SetActorLocation(NewLocation);
	}
}

void ANeonCoinPickup::HandleOverlapBegin(
	UPrimitiveComponent* /*OverlappedComponent*/,
	AActor* OtherActor,
	UPrimitiveComponent* /*OtherComp*/,
	int32 /*OtherBodyIndex*/,
	bool /*bFromSweep*/,
	const FHitResult& /*SweepResult*/)
{
	if (Cast<APawn>(OtherActor))
	{
		TryCollect(OtherActor);
	}
}

bool ANeonCoinPickup::TryCollect(AActor* Collector)
{
	if (bCollected || !Collector || Collector == this)
	{
		return false;
	}

	bCollected = true;
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);

	if (UWorld* World = GetWorld())
	{
		if (ANeonCoinDashGameMode* GameMode = World->GetAuthGameMode<ANeonCoinDashGameMode>())
		{
			GameMode->AddCoinScore(PointValue);
		}
	}

	return true;
}
