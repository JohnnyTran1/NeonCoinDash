#include "NeonLevelGenerator.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PointLight.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NeonCoinPickup.h"
#include "NeonExitDoor.h"
#include "NeonHazardBarrier.h"

namespace
{
	const FName GeneratedTag(TEXT("NeonGenerated"));

	AStaticMeshActor* SpawnColoredMesh(
		UWorld* World,
		UStaticMesh* Mesh,
		const FVector& Location,
		const FVector& Scale,
		const FLinearColor& Color,
		bool bEnableCollision = true,
		const FRotator& Rotation = FRotator::ZeroRotator)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(Location, Rotation, Params);
		if (!Actor)
		{
			return nullptr;
		}
		Actor->Tags.Add(GeneratedTag);
		UStaticMeshComponent* SMC = Actor->GetStaticMeshComponent();
		SMC->SetMobility(EComponentMobility::Movable);
		if (Mesh)
		{
			SMC->SetStaticMesh(Mesh);
		}
		if (!bEnableCollision)
		{
			SMC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			SMC->SetCastShadow(false);
		}
		Actor->SetActorScale3D(Scale);
		if (UMaterialInstanceDynamic* Mat = SMC->CreateDynamicMaterialInstance(0))
		{
			Mat->SetVectorParameterValue(TEXT("Color"), Color);
		}
		return Actor;
	}

	void SpawnNeonLight(UWorld* World, const FVector& Location, const FLinearColor& Color, float Intensity, float Radius)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (APointLight* Light = World->SpawnActor<APointLight>(Location, FRotator::ZeroRotator, Params))
		{
			Light->Tags.Add(GeneratedTag);
			Light->PointLightComponent->SetIntensity(Intensity);
			Light->PointLightComponent->SetAttenuationRadius(Radius);
			Light->PointLightComponent->SetLightColor(Color);
		}
	}

	void SpawnEnvironmentBackdrop(
		UWorld* World,
		UStaticMesh* CubeMesh,
		UStaticMesh* SphereMesh,
		const FNeonLevelConfig& Config,
		FRandomStream& Rng,
		const FLinearColor& AccentA,
		const FLinearColor& AccentB)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		// Remove duplicate lights/fog from the base map so our themed sky takes over cleanly
		TArray<AActor*> OldEnv;
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			AActor* A = *It;
			if (!A) { continue; }
			if (A->IsA<ADirectionalLight>() || A->IsA<ASkyLight>() || A->IsA<AExponentialHeightFog>() || A->IsA<ASkyAtmosphere>())
			{
				OldEnv.Add(A);
			}
		}
		for (AActor* A : OldEnv)
		{
			A->Destroy();
		}

		// Atmospheric Sky (eliminates the black void with a rich twilight/dusk gradient!)
		if (ASkyAtmosphere* Atmo = World->SpawnActor<ASkyAtmosphere>(FVector::ZeroVector, FRotator::ZeroRotator, Params))
		{
			Atmo->Tags.Add(GeneratedTag);
			if (USkyAtmosphereComponent* Comp = Atmo->GetComponent())
			{
				Comp->SetRayleighScattering(FLinearColor(0.20f, 0.26f, 0.65f, 1.0f));
				Comp->SetMieScatteringScale(0.012f);
			}
		}

		// Low golden-pink dusk sun shining toward the track for dramatic silhouettes
		if (ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-14.0f, 165.0f, 0.0f), Params))
		{
			Sun->Tags.Add(GeneratedTag);
			Sun->GetLightComponent()->SetIntensity(3.4f);
			Sun->GetLightComponent()->SetLightColor(FLinearColor(1.0f, 0.80f, 0.68f, 1.0f));
			if (UDirectionalLightComponent* DLC = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
			{
				DLC->bAtmosphereSunLight = true;
			}
		}

		// SkyLight capturing the dusk sky + cool bounce onto the runway
		if (ASkyLight* Sky = World->SpawnActor<ASkyLight>(FVector(0.0f, 0.0f, 800.0f), FRotator::ZeroRotator, Params))
		{
			Sky->Tags.Add(GeneratedTag);
			Sky->GetLightComponent()->SetIntensity(1.65f);
			Sky->GetLightComponent()->SetLightColor(FLinearColor(0.75f, 0.85f, 1.0f, 1.0f));
			Sky->GetLightComponent()->bRealTimeCapture = true;
		}

		// Colored horizon fog haze so distant skyscrapers fade smoothly into twilight sky
		if (AExponentialHeightFog* Fog = World->SpawnActor<AExponentialHeightFog>(FVector(0.0f, 0.0f, -600.0f), FRotator::ZeroRotator, Params))
		{
			Fog->Tags.Add(GeneratedTag);
			UExponentialHeightFogComponent* FC = Fog->GetComponent();
			FC->SetFogDensity(0.018f);
			FC->SetFogHeightFalloff(0.14f);
			const FLinearColor FogTint = (AccentA * 0.28f + AccentB * 0.18f) + FLinearColor(0.08f, 0.06f, 0.18f, 1.0f);
			FC->SetFogInscatteringColor(FogTint);
			FC->SetStartDistance(600.0f);
		}

		// Giant synthwave horizon sun/moon disc far beyond the Exit Door
		SpawnColoredMesh(
			World,
			SphereMesh,
			FVector(Config.TrackLength + 12500.0f, 0.0f, 2200.0f),
			FVector(58.0f, 58.0f, 58.0f),
			FLinearColor(1.0f, 0.58f, 0.25f, 1.0f),
			false);

		// Cloud-sea floor far below the sky-highway so looking down never shows void
		SpawnColoredMesh(
			World,
			CubeMesh,
			FVector(Config.TrackLength * 0.5f, 0.0f, -2400.0f),
			FVector(420.0f, 420.0f, 1.0f),
			FLinearColor(0.07f, 0.09f, 0.20f, 1.0f),
			false);

		// Distant cyber-city skyline towers flanking both sides of the elevated track
		const float CityEndX = Config.TrackLength + 4500.0f;
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			for (float X = -1800.0f; X <= CityEndX; X += Rng.FRandRange(650.0f, 1050.0f))
			{
				const float DistY = Side * Rng.FRandRange(1800.0f, 5600.0f);
				const float WidthX = Rng.FRandRange(3.5f, 9.0f);
				const float WidthY = Rng.FRandRange(3.5f, 9.0f);
				const float Height = Rng.FRandRange(14.0f, 52.0f);
				const float CenterZ = -2400.0f + Height * 50.0f;

				const FLinearColor TowerColor(
					Rng.FRandRange(0.05f, 0.11f),
					Rng.FRandRange(0.06f, 0.13f),
					Rng.FRandRange(0.14f, 0.24f),
					1.0f);
				SpawnColoredMesh(World, CubeMesh, FVector(X, DistY, CenterZ), FVector(WidthX, WidthY, Height), TowerColor, false);

				// Glowing rooftop crown beacon strip for strong depth and horizon color
				const FLinearColor CrownColor = (Rng.FRand() < 0.5f) ? AccentA : AccentB;
				SpawnColoredMesh(
					World,
					CubeMesh,
					FVector(X, DistY, CenterZ + Height * 50.0f + 16.0f),
					FVector(WidthX * 1.04f, WidthY * 1.04f, 0.35f),
					CrownColor,
					false);
			}
		}

		// Overhead neon gantry arches spanning the runway every ~1000 units for sense of speed
		for (float ArchX = 450.0f; ArchX < Config.TrackLength - 200.0f; ArchX += 1050.0f)
		{
			const FLinearColor ArchColor = (static_cast<int32>(ArchX / 1050.0f) % 2 == 0) ? AccentA : AccentB;
			SpawnColoredMesh(World, CubeMesh, FVector(ArchX, -760.0f, 260.0f), FVector(0.32f, 0.32f, 5.8f), ArchColor, false);
			SpawnColoredMesh(World, CubeMesh, FVector(ArchX, 760.0f, 260.0f), FVector(0.32f, 0.32f, 5.8f), ArchColor, false);
			SpawnColoredMesh(World, CubeMesh, FVector(ArchX, 0.0f, 545.0f), FVector(0.32f, 15.6f, 0.32f), ArchColor, false);
		}
	}
}

FNeonLevelConfig FNeonLevelGenerator::BuildConfigForLevel(int32 LevelNumber)
{
	const int32 Lvl = FMath::Max(1, LevelNumber);
	FNeonLevelConfig Config;
	Config.LevelNumber = Lvl;
	Config.TrackLength = 3600.0f + (Lvl - 1) * 1400.0f;
	Config.TargetCoins = FMath::Clamp(6 + Lvl * 2, 6, 24);
	Config.HazardCount = FMath::Clamp(3 + Lvl * 2, 3, 28);
	Config.HazardSpeed = FMath::Clamp(1.35f + (Lvl - 1) * 0.25f, 1.35f, 3.8f);
	Config.TimeLimitSeconds = FMath::Max(32.0f, 52.0f + (Lvl - 1) * 7.0f);
	Config.GapCount = FMath::Clamp(Lvl - 1, 0, 8);
	Config.bEnableVerticalHazards = (Lvl >= 2);
	Config.bEnableDoubleHazards = (Lvl >= 3);
	Config.bEnableElevatedPaths = (Lvl >= 2);
	return Config;
}

void FNeonLevelGenerator::BuildLayoutPoints(const FNeonLevelConfig& Config, int32 Seed, TArray<FVector>& OutCoins, TArray<FVector>& OutHazards)
{
	OutCoins.Reset();
	OutHazards.Reset();

	FRandomStream Rng(Seed);
	const float StartX = 500.0f;
	const float EndX = Config.TrackLength - 450.0f;
	const float Span = FMath::Max(800.0f, EndX - StartX);

	for (int32 i = 0; i < Config.TargetCoins; ++i)
	{
		const float Alpha = (Config.TargetCoins == 1) ? 0.5f : static_cast<float>(i) / static_cast<float>(Config.TargetCoins - 1);
		const float X = StartX + Span * Alpha + Rng.FRandRange(-70.0f, 70.0f);
		const float Y = Rng.FRandRange(-360.0f, 360.0f);
		const float Z = Config.bEnableElevatedPaths && Rng.FRand() < 0.3f ? 195.0f : 105.0f;
		OutCoins.Add(FVector(X, Y, Z));
	}

	const float HazardStart = 650.0f;
	const float HazardEnd = Config.TrackLength - 600.0f;
	const float HazardSpan = FMath::Max(600.0f, HazardEnd - HazardStart);

	for (int32 i = 0; i < Config.HazardCount; ++i)
	{
		const float Alpha = (Config.HazardCount == 1) ? 0.5f : static_cast<float>(i) / static_cast<float>(Config.HazardCount - 1);
		const float X = HazardStart + HazardSpan * Alpha + Rng.FRandRange(-90.0f, 90.0f);
		const float Y = Rng.FRandRange(-120.0f, 120.0f);
		OutHazards.Add(FVector(X, Y, 85.0f));
	}
}

FNeonGeneratedLevelSummary FNeonLevelGenerator::GenerateWorld(UWorld* World, const FNeonLevelConfig& Config, int32 Seed)
{
	FNeonGeneratedLevelSummary Summary;
	Summary.Seed = Seed;
	if (!World)
	{
		return Summary;
	}

	TArray<AActor*> ToDestroy;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!Actor) { continue; }
		const bool bIsGenerated = Actor->Tags.Contains(GeneratedTag);
		const bool bIsGameplayObj = Actor->IsA<ANeonCoinPickup>() || Actor->IsA<ANeonHazardBarrier>() || Actor->IsA<ANeonExitDoor>();
		const FString Label = Actor->GetActorNameOrLabel();
		const bool bIsStaticPlaceholder = Actor->IsA<AStaticMeshActor>() && (
			Label.Contains(TEXT("Runway")) || Label.Contains(TEXT("Start_Pad")) ||
			Label.Contains(TEXT("JumpPad")) || Label.Contains(TEXT("Finish_")) ||
			Label.Contains(TEXT("Rail_")) || Label.Contains(TEXT("Back_Wall")));
		if (bIsGenerated || bIsGameplayObj || bIsStaticPlaceholder)
		{
			ToDestroy.Add(Actor);
		}
	}
	for (AActor* Actor : ToDestroy)
	{
		Actor->Destroy();
	}

	FRandomStream Rng(Seed);
	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* SphereMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	const FLinearColor Palettes[][2] = {
		{ FLinearColor(0.05f, 0.85f, 1.0f, 1.0f), FLinearColor(1.0f, 0.14f, 0.54f, 1.0f) },
		{ FLinearColor(0.55f, 0.25f, 1.0f, 1.0f), FLinearColor(1.0f, 0.65f, 0.10f, 1.0f) },
		{ FLinearColor(0.10f, 1.0f, 0.55f, 1.0f), FLinearColor(1.0f, 0.22f, 0.35f, 1.0f) },
		{ FLinearColor(0.20f, 0.58f, 1.0f, 1.0f), FLinearColor(1.0f, 0.85f, 0.15f, 1.0f) },
	};
	const int32 PaletteIdx = (Config.LevelNumber - 1) % 4;
	const FLinearColor AccentA = Palettes[PaletteIdx][0];
	const FLinearColor AccentB = Palettes[PaletteIdx][1];
	const FLinearColor FloorColor(0.10f, 0.13f, 0.22f, 1.0f);

	// Full atmospheric sky + dusk sun + skyline city + arches (replaces the black void!)
	SpawnEnvironmentBackdrop(World, CubeMesh, SphereMesh, Config, Rng, AccentA, AccentB);

	// Track segments with optional jump gaps (starting Level 2+)
	const float SegmentCount = static_cast<float>(Config.GapCount + 1);
	const float GapSize = (Config.GapCount > 0) ? FMath::Clamp(210.0f + Config.LevelNumber * 18.0f, 210.0f, 340.0f) : 0.0f;
	const float TotalGapLen = Config.GapCount * GapSize;
	const float PlayableLen = Config.TrackLength - TotalGapLen;
	const float SegLen = PlayableLen / SegmentCount;
	const float TrackWidth = FMath::Clamp(1200.0f - (Config.LevelNumber - 1) * 55.0f, 820.0f, 1200.0f);

	// Start pad
	SpawnColoredMesh(World, CubeMesh, FVector(-140.0f, 0.0f, -25.0f), FVector(5.2f, TrackWidth / 100.0f + 1.0f, 0.5f), FLinearColor(0.11f, 0.16f, 0.28f, 1.0f));
	SpawnColoredMesh(World, CubeMesh, FVector(-400.0f, 0.0f, 90.0f), FVector(0.35f, TrackWidth / 100.0f + 1.0f, 2.2f), AccentA);
	Summary.StartSpawnLocation = FVector(-120.0f, 0.0f, 110.0f);

	float CursorX = 120.0f;
	for (int32 s = 0; s <= Config.GapCount; ++s)
	{
		const float SegCenterX = CursorX + SegLen * 0.5f;
		SpawnColoredMesh(World, CubeMesh, FVector(SegCenterX, 0.0f, -25.0f), FVector(SegLen / 100.0f, TrackWidth / 100.0f, 0.5f), FloorColor);
		SpawnColoredMesh(World, CubeMesh, FVector(SegCenterX, -TrackWidth * 0.5f - 15.0f, 40.0f), FVector(SegLen / 100.0f, 0.25f, 0.8f), AccentA);
		SpawnColoredMesh(World, CubeMesh, FVector(SegCenterX, TrackWidth * 0.5f + 15.0f, 40.0f), FVector(SegLen / 100.0f, 0.25f, 0.8f), AccentA);

		if (s < Config.GapCount)
		{
			const float EdgeX = CursorX + SegLen - 20.0f;
			SpawnColoredMesh(World, CubeMesh, FVector(EdgeX, 0.0f, 6.0f), FVector(0.4f, TrackWidth / 100.0f, 0.12f), AccentB);
		}
		CursorX += SegLen + GapSize;
	}

	// Finish deck + open glowing Exit Door Portal
	const float FinishDeckX = Config.TrackLength + 340.0f;
	SpawnColoredMesh(World, CubeMesh, FVector(FinishDeckX, 0.0f, 0.0f), FVector(7.0f, (TrackWidth + 140.0f) / 100.0f, 0.55f), FLinearColor(0.10f, 0.18f, 0.28f, 1.0f));
	SpawnColoredMesh(World, CubeMesh, FVector(FinishDeckX - 350.0f, 0.0f, 12.0f), FVector(0.5f, (TrackWidth + 140.0f) / 100.0f, 0.14f), FLinearColor(0.12f, 1.0f, 0.45f, 1.0f));

	Summary.DoorLocation = FVector(FinishDeckX + 120.0f, 0.0f, 220.0f);
	FActorSpawnParameters DoorParams;
	DoorParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Summary.ExitDoor = World->SpawnActor<ANeonExitDoor>(Summary.DoorLocation, FRotator::ZeroRotator, DoorParams);
	if (Summary.ExitDoor)
	{
		Summary.ExitDoor->Tags.Add(GeneratedTag);
		Summary.ExitDoor->SetDoorOpen(true);
	}

	BuildLayoutPoints(Config, Seed, Summary.CoinPositions, Summary.HazardPositions);

	for (const FVector& CoinPos : Summary.CoinPositions)
	{
		if (CoinPos.Z > 150.0f)
		{
			SpawnColoredMesh(World, CubeMesh, FVector(CoinPos.X, CoinPos.Y, 95.0f), FVector(2.8f, 2.6f, 0.28f), AccentA);
		}
		FActorSpawnParameters CoinParams;
		CoinParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ANeonCoinPickup* Coin = World->SpawnActor<ANeonCoinPickup>(CoinPos, FRotator::ZeroRotator, CoinParams))
		{
			Coin->Tags.Add(GeneratedTag);
			++Summary.CoinsSpawned;
		}
	}

	// Moving hazard barriers (horizontal, high overhead bars you can slide/crouch under, vertical, and double!)
	const float MaxSweepY = FMath::Max(160.0f, TrackWidth * 0.5f - 180.0f);
	for (int32 i = 0; i < Summary.HazardPositions.Num(); ++i)
	{
		FVector Pos = Summary.HazardPositions[i];
		const bool bVertical = Config.bEnableVerticalHazards && ((i % 3) == 1);
		const bool bLowGate = (i % 4) == 3; // Overhead beam you can slide/crouch/roll right under!
		const float Phase = Rng.FRandRange(0.0f, PI * 2.0f);
		const float Speed = Config.HazardSpeed * Rng.FRandRange(0.85f, 1.25f);

		FActorSpawnParameters HParams;
		HParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ANeonHazardBarrier* H = World->SpawnActor<ANeonHazardBarrier>(Pos, FRotator::ZeroRotator, HParams))
		{
			H->Tags.Add(GeneratedTag);
			H->MoveSpeed = Speed;
			H->PhaseOffset = Phase;
			if (bLowGate)
			{
				// Wide overhead laser bar floating at Z=150 — standing hits it, crouch/slide/roll clears underneath!
				H->SetActorLocation(FVector(Pos.X, 0.0f, 152.0f));
				H->SetActorScale3D(FVector(0.35f, TrackWidth / 100.0f, 0.65f));
				H->MoveOffset = FVector(0.0f, 0.0f, 0.0f);
			}
			else if (bVertical)
			{
				H->MoveOffset = FVector(0.0f, 0.0f, 130.0f);
				H->SetActorLocation(FVector(Pos.X, Rng.FRandRange(-MaxSweepY * 0.4f, MaxSweepY * 0.4f), 165.0f));
			}
			else
			{
				H->MoveOffset = FVector(0.0f, MaxSweepY, 0.0f);
			}
			++Summary.HazardsSpawned;

			if (Config.bEnableDoubleHazards && !bLowGate && (i % 4) == 2)
			{
				if (ANeonHazardBarrier* Twin = World->SpawnActor<ANeonHazardBarrier>(Pos + FVector(120.0f, 0.0f, 0.0f), FRotator::ZeroRotator, HParams))
				{
					Twin->Tags.Add(GeneratedTag);
					Twin->MoveSpeed = Speed * 1.1f;
					Twin->PhaseOffset = Phase + PI;
					Twin->MoveOffset = FVector(0.0f, MaxSweepY, 0.0f);
					++Summary.HazardsSpawned;
				}
			}
		}
	}

	const int32 LightCount = FMath::Clamp(static_cast<int32>(Config.TrackLength / 900.0f) + 1, 4, 10);
	for (int32 i = 0; i < LightCount; ++i)
	{
		const float Alpha = static_cast<float>(i) / static_cast<float>(FMath::Max(1, LightCount - 1));
		const float X = Alpha * Config.TrackLength;
		const FLinearColor LightColor = (i % 2 == 0) ? AccentA : AccentB;
		SpawnNeonLight(World, FVector(X, 0.0f, 360.0f), LightColor, 20000.0f, 1800.0f);
	}

	return Summary;
}
