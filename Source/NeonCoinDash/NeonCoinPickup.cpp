#include "NeonCoinPickup.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "NeonCoinDashGameMode.h"

ANeonCoinPickup::ANeonCoinPickup()
{
	PrimaryActorTick.bCanEverTick = true;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->InitSphereRadius(60.0f);
	CollisionSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	SetRootComponent(CollisionSphere);

	CoinMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CoinMesh"));
	CoinMesh->SetupAttachment(CollisionSphere);
	CoinMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ANeonCoinPickup::BeginPlay()
{
	Super::BeginPlay();
	CollisionSphere->OnComponentBeginOverlap.AddDynamic(this, &ANeonCoinPickup::HandleOverlapBegin);
}

void ANeonCoinPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bCollected)
	{
		AddActorLocalRotation(FRotator(0.0f, SpinSpeedDegPerSec * DeltaSeconds, 0.0f));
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
	TryCollect(OtherActor);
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
