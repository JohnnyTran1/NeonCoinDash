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
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NeonBoostPad.h"
#include "NeonCheckpoint.h"
#include "NeonCoinPickup.h"
#include "NeonExitDoor.h"
#include "NeonFallingPlatform.h"
#include "NeonHazardBarrier.h"
#include "NeonLaserDrone.h"
#include "NeonMovingPlatform.h"
#include "NeonPowerUp.h"
#include "NeonStormWall.h"

namespace
{
	const FName GeneratedTag(TEXT("NeonGenerated"));

	AStaticMeshActor* SpawnStyledMesh(
		UWorld* World,
		UStaticMesh* Mesh,
		UMaterialInterface* Material,
		const FVector& Location,
		const FVector& Scale,
		const FLinearColor& FallbackColor,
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
		if (Material)
		{
			SMC->SetMaterial(0, Material);
		}
		else if (UMaterialInstanceDynamic* Mat = SMC->CreateDynamicMaterialInstance(0))
		{
			Mat->SetVectorParameterValue(TEXT("Color"), FallbackColor);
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
		const FLinearColor& AccentB,
		UMaterialInterface* MatAccentA,
		UMaterialInterface* MatAccentB,
		UMaterialInterface* MatSkyscraper,
		UMaterialInterface* MatCloudSea,
		UMaterialInterface* MatSun)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		TArray<AActor*> OldEnv;
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			AActor* A = *It;
			if (!A) { continue; }
			if (A->IsA<ADirectionalLight>() || A->IsA<ASkyLight>() || A->IsA<AExponentialHeightFog>() || A->IsA<ASkyAtmosphere>() || A->IsA<APostProcessVolume>())
			{
				OldEnv.Add(A);
			}
		}
		for (AActor* A : OldEnv)
		{
			A->Destroy();
		}

		// Eye-friendly default PostProcessVolume (live-adjusted by GameMode::ApplyVisualSettingsToWorld)
		if (APostProcessVolume* PPV = World->SpawnActor<APostProcessVolume>(FVector::ZeroVector, FRotator::ZeroRotator, Params))
		{
			PPV->Tags.Add(GeneratedTag);
			PPV->bUnbound = true;
			FPostProcessSettings& S = PPV->Settings;
			S.bOverride_BloomIntensity = true;
			S.BloomIntensity = 0.18f;
			S.bOverride_BloomThreshold = true;
			S.BloomThreshold = 1.25f;
			S.bOverride_ColorSaturation = true;
			S.ColorSaturation = FVector4(1.06f, 1.04f, 1.08f, 1.0f);
			S.bOverride_VignetteIntensity = true;
			S.VignetteIntensity = 0.22f;
			S.bOverride_ScreenSpaceReflectionIntensity = true;
			S.ScreenSpaceReflectionIntensity = 20.0f;
			S.bOverride_AutoExposureMinBrightness = true;
			S.AutoExposureMinBrightness = 0.85f;
			S.bOverride_AutoExposureMaxBrightness = true;
			S.AutoExposureMaxBrightness = 1.15f;
		}

		if (ASkyAtmosphere* Atmo = World->SpawnActor<ASkyAtmosphere>(FVector::ZeroVector, FRotator::ZeroRotator, Params))
		{
			Atmo->Tags.Add(GeneratedTag);
			if (USkyAtmosphereComponent* Comp = Atmo->GetComponent())
			{
				Comp->SetRayleighScattering(FLinearColor(0.28f, 0.16f, 0.68f, 1.0f));
				Comp->SetMieScatteringScale(0.018f);
			}
		}

		if (ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-11.0f, 172.0f, 0.0f), Params))
		{
			Sun->Tags.Add(GeneratedTag);
			Sun->GetLightComponent()->SetIntensity(1.5f);
			Sun->GetLightComponent()->SetLightColor(FLinearColor(1.0f, 0.72f, 0.65f, 1.0f));
			if (UDirectionalLightComponent* DLC = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
			{
				DLC->bAtmosphereSunLight = true;
			}
		}

		if (ASkyLight* Sky = World->SpawnActor<ASkyLight>(FVector(0.0f, 0.0f, 800.0f), FRotator::ZeroRotator, Params))
		{
			Sky->Tags.Add(GeneratedTag);
			Sky->GetLightComponent()->SetIntensity(0.95f);
			Sky->GetLightComponent()->SetLightColor(FLinearColor(0.75f, 0.78f, 1.0f, 1.0f));
			Sky->GetLightComponent()->bRealTimeCapture = true;
		}

		if (AExponentialHeightFog* Fog = World->SpawnActor<AExponentialHeightFog>(FVector(0.0f, 0.0f, -650.0f), FRotator::ZeroRotator, Params))
		{
			Fog->Tags.Add(GeneratedTag);
			UExponentialHeightFogComponent* FC = Fog->GetComponent();
			FC->SetFogDensity(0.015f);
			FC->SetFogHeightFalloff(0.11f);
			const FLinearColor FogTint = (AccentA * 0.22f + AccentB * 0.30f) + FLinearColor(0.12f, 0.04f, 0.22f, 1.0f);
			FC->SetFogInscatteringColor(FogTint);
			FC->SetStartDistance(900.0f);
		}

		SpawnStyledMesh(World, SphereMesh, MatSun, FVector(Config.TrackLength + 13500.0f, 0.0f, 2400.0f), FVector(76.0f, 76.0f, 76.0f), FLinearColor(1.0f, 0.50f, 0.22f, 1.0f), false);
		SpawnStyledMesh(World, CubeMesh, MatCloudSea, FVector(Config.TrackLength * 0.5f, 0.0f, -2400.0f), FVector(460.0f, 460.0f, 1.0f), FLinearColor(0.08f, 0.03f, 0.16f, 1.0f), false);

		const float CityEndX = Config.TrackLength + 6000.0f;
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			for (float X = -2200.0f; X <= CityEndX; X += Rng.FRandRange(580.0f, 920.0f))
			{
				const float DistY = Side * Rng.FRandRange(1650.0f, 5800.0f);
				const float WidthX = Rng.FRandRange(3.8f, 9.5f);
				const float WidthY = Rng.FRandRange(3.8f, 9.5f);
				const float Height = Rng.FRandRange(16.0f, 58.0f);
				const float CenterZ = -2400.0f + Height * 50.0f;
				const float RoofZ = CenterZ + Height * 50.0f;

				SpawnStyledMesh(World, CubeMesh, MatSkyscraper, FVector(X, DistY, CenterZ), FVector(WidthX, WidthY, Height), FLinearColor(0.04f, 0.05f, 0.12f, 1.0f), false);
				const bool bUseA = Rng.FRand() < 0.5f;
				UMaterialInterface* CrownMat = bUseA ? MatAccentA : MatAccentB;
				const FLinearColor CrownFallback = bUseA ? AccentA : AccentB;
				SpawnStyledMesh(World, CubeMesh, CrownMat, FVector(X, DistY, RoofZ + 18.0f), FVector(WidthX * 1.05f, WidthY * 1.05f, 0.36f), CrownFallback, false);
				if (Height > 30.0f)
				{
					SpawnStyledMesh(World, CubeMesh, CrownMat, FVector(X, DistY - Side * WidthY * 50.0f, CenterZ), FVector(0.22f, 0.22f, Height), CrownFallback, false);
					SpawnStyledMesh(World, CubeMesh, CrownMat, FVector(X, DistY, RoofZ + 220.0f), FVector(0.18f, 0.18f, 4.2f), CrownFallback, false);
				}
			}
		}

		for (int32 i = 0; i < 20; ++i)
		{
			const float Side = (i % 2 == 0) ? -1.0f : 1.0f;
			const float X = Rng.FRandRange(-800.0f, Config.TrackLength + 2000.0f);
			const float Y = Side * Rng.FRandRange(1050.0f, 1750.0f);
			const float Z = Rng.FRandRange(-550.0f, 420.0f);
			const float Len = Rng.FRandRange(4.0f, 11.0f);
			const bool bUseA = Rng.FRand() < 0.5f;
			SpawnStyledMesh(World, CubeMesh, bUseA ? MatAccentA : MatAccentB, FVector(X, Y, Z), FVector(Len, 0.12f, 0.10f), bUseA ? AccentA : AccentB, false);
		}

		for (float ArchX = 450.0f; ArchX < Config.TrackLength - 200.0f; ArchX += 1050.0f)
		{
			const bool bEven = (static_cast<int32>(ArchX / 1050.0f) % 2 == 0);
			UMaterialInterface* ArchMat = bEven ? MatAccentA : MatAccentB;
			const FLinearColor ArchCol = bEven ? AccentA : AccentB;
			SpawnStyledMesh(World, CubeMesh, ArchMat, FVector(ArchX, -760.0f, 260.0f), FVector(0.32f, 0.32f, 5.8f), ArchCol, false);
			SpawnStyledMesh(World, CubeMesh, ArchMat, FVector(ArchX, 760.0f, 260.0f), FVector(0.32f, 0.32f, 5.8f), ArchCol, false);
			SpawnStyledMesh(World, CubeMesh, ArchMat, FVector(ArchX, 0.0f, 545.0f), FVector(0.32f, 15.6f, 0.32f), ArchCol, false);
		}
	}
}

FNeonLevelConfig FNeonLevelGenerator::BuildConfigForLevel(int32 LevelNumber)
{
	const int32 Lvl = FMath::Max(1, LevelNumber);
	FNeonLevelConfig Config;
	Config.LevelNumber = Lvl;
	Config.TrackLength = 3800.0f + (Lvl - 1) * 1400.0f;
	Config.TargetCoins = FMath::Clamp(6 + Lvl * 2, 6, 22);
	Config.HazardCount = FMath::Clamp(2 + Lvl, 3, 12);
	Config.HazardSpeed = FMath::Clamp(1.25f + (Lvl - 1) * 0.22f, 1.25f, 3.2f);
	Config.TimeLimitSeconds = FMath::Max(36.0f, 58.0f + (Lvl - 1) * 8.0f);
	Config.GapCount = FMath::Clamp(Lvl - 1, 0, 6);
	Config.bEnableVerticalHazards = (Lvl >= 2);
	Config.bEnableDoubleHazards = (Lvl >= 4);
	Config.bEnableElevatedPaths = (Lvl >= 2);
	Config.bEnableDrones = (Lvl >= 2);
	Config.bEnableFallingPlatforms = (Lvl >= 2);
	Config.StormWallSpeed = FMath::Clamp(145.0f + (Lvl - 1) * 28.0f, 145.0f, 340.0f);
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

	const float HazardStart = 920.0f;
	const float HazardEnd = Config.TrackLength - 860.0f;
	const float HazardSpan = FMath::Max(700.0f, HazardEnd - HazardStart);

	for (int32 i = 0; i < Config.HazardCount; ++i)
	{
		// Evenly spaced slots with small jitter so obstacles NEVER bunch up
		const float Alpha = (Config.HazardCount == 1) ? 0.5f : static_cast<float>(i) / static_cast<float>(Config.HazardCount - 1);
		const float X = HazardStart + HazardSpan * Alpha + Rng.FRandRange(-45.0f, 45.0f);
		const float Y = 0.0f;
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
		const bool bIsGameplayObj =
			Actor->IsA<ANeonCoinPickup>() || Actor->IsA<ANeonHazardBarrier>() ||
			Actor->IsA<ANeonExitDoor>() || Actor->IsA<ANeonPowerUp>() ||
			Actor->IsA<ANeonBoostPad>() || Actor->IsA<ANeonCheckpoint>() ||
			Actor->IsA<ANeonMovingPlatform>() || Actor->IsA<ANeonFallingPlatform>() ||
			Actor->IsA<ANeonStormWall>() || Actor->IsA<ANeonLaserDrone>();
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

	UMaterialInterface* MatCyan = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/Synthwave/M_Synth_NeonCyan.M_Synth_NeonCyan"));
	UMaterialInterface* MatMagenta = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/Synthwave/M_Synth_NeonMagenta.M_Synth_NeonMagenta"));
	UMaterialInterface* MatViolet = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/Synthwave/M_Synth_NeonViolet.M_Synth_NeonViolet"));
	UMaterialInterface* MatGold = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/Synthwave/M_Synth_NeonGold.M_Synth_NeonGold"));
	UMaterialInterface* MatGreen = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/Synthwave/M_Synth_NeonGreen.M_Synth_NeonGreen"));
	UMaterialInterface* MatGrid = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/Synthwave/M_Synth_NeonGrid.M_Synth_NeonGrid"));
	UMaterialInterface* MatSkyscraper = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/Synthwave/M_Synth_Skyscraper.M_Synth_Skyscraper"));
	UMaterialInterface* MatCloudSea = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/Synthwave/M_Synth_CloudSea.M_Synth_CloudSea"));
	UMaterialInterface* MatSun = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/Synthwave/M_Synth_Sun.M_Synth_Sun"));

	const FLinearColor Palettes[][2] = {
		{ FLinearColor(0.05f, 0.90f, 1.0f, 1.0f), FLinearColor(1.0f, 0.12f, 0.56f, 1.0f) },
		{ FLinearColor(0.62f, 0.25f, 1.0f, 1.0f), FLinearColor(1.0f, 0.72f, 0.10f, 1.0f) },
		{ FLinearColor(0.10f, 1.0f, 0.48f, 1.0f), FLinearColor(1.0f, 0.18f, 0.45f, 1.0f) },
		{ FLinearColor(0.05f, 0.90f, 1.0f, 1.0f), FLinearColor(1.0f, 0.80f, 0.10f, 1.0f) },
	};
	UMaterialInterface* MatPairs[][2] = {
		{ MatCyan, MatMagenta },
		{ MatViolet, MatGold },
		{ MatGreen, MatMagenta },
		{ MatCyan, MatGold },
	};
	const int32 PaletteIdx = (Config.LevelNumber - 1) % 4;
	const FLinearColor AccentA = Palettes[PaletteIdx][0];
	const FLinearColor AccentB = Palettes[PaletteIdx][1];
	UMaterialInterface* MatAccentA = MatPairs[PaletteIdx][0];
	UMaterialInterface* MatAccentB = MatPairs[PaletteIdx][1];

	SpawnEnvironmentBackdrop(World, CubeMesh, SphereMesh, Config, Rng, AccentA, AccentB, MatAccentA, MatAccentB, MatSkyscraper, MatCloudSea, MatSun);

	const float SegmentCount = static_cast<float>(Config.GapCount + 1);
	const float GapSize = (Config.GapCount > 0) ? FMath::Clamp(210.0f + Config.LevelNumber * 18.0f, 210.0f, 340.0f) : 0.0f;
	const float TotalGapLen = Config.GapCount * GapSize;
	const float PlayableLen = Config.TrackLength - TotalGapLen;
	const float SegLen = PlayableLen / SegmentCount;
	const float TrackWidth = FMath::Clamp(1200.0f - (Config.LevelNumber - 1) * 55.0f, 820.0f, 1200.0f);

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// Start pad
	SpawnStyledMesh(World, CubeMesh, MatGrid, FVector(-140.0f, 0.0f, -25.0f), FVector(5.2f, TrackWidth / 100.0f + 1.0f, 0.5f), FLinearColor(0.11f, 0.16f, 0.28f, 1.0f));
	SpawnStyledMesh(World, CubeMesh, MatAccentA, FVector(-400.0f, 0.0f, 90.0f), FVector(0.35f, TrackWidth / 100.0f + 1.0f, 2.2f), AccentA);
	Summary.StartSpawnLocation = FVector(-120.0f, 0.0f, 110.0f);

	// 4. Creeping Synthwave Storm-Wall behind the player!
	Summary.StormWall = World->SpawnActor<ANeonStormWall>(FVector(-920.0f, 0.0f, 220.0f), FRotator::ZeroRotator, SpawnParams);
	if (Summary.StormWall)
	{
		Summary.StormWall->Tags.Add(GeneratedTag);
		Summary.StormWall->AdvanceSpeed = Config.StormWallSpeed;
	}

	float CursorX = 120.0f;
	for (int32 s = 0; s <= Config.GapCount; ++s)
	{
		const float SegCenterX = CursorX + SegLen * 0.5f;
		SpawnStyledMesh(World, CubeMesh, MatGrid, FVector(SegCenterX, 0.0f, -25.0f), FVector(SegLen / 100.0f, TrackWidth / 100.0f, 0.5f), FLinearColor(0.10f, 0.13f, 0.22f, 1.0f));
		SpawnStyledMesh(World, CubeMesh, MatAccentA, FVector(SegCenterX, -TrackWidth * 0.5f - 15.0f, 40.0f), FVector(SegLen / 100.0f, 0.25f, 0.8f), AccentA);
		SpawnStyledMesh(World, CubeMesh, MatAccentA, FVector(SegCenterX, TrackWidth * 0.5f + 15.0f, 40.0f), FVector(SegLen / 100.0f, 0.25f, 0.8f), AccentA);

		// 3. Sliding Moving Platforms / Crumbling Falling Tiles bridging gaps on Level 2+
		if (s < Config.GapCount)
		{
			const float EdgeX = CursorX + SegLen - 20.0f;
			SpawnStyledMesh(World, CubeMesh, MatAccentB, FVector(EdgeX, 0.0f, 6.0f), FVector(0.4f, TrackWidth / 100.0f, 0.12f), AccentB);

			const float GapCenterX = CursorX + SegLen + GapSize * 0.5f;
			if (Config.bEnableFallingPlatforms && (s % 2 == 1))
			{
				if (ANeonFallingPlatform* FP = World->SpawnActor<ANeonFallingPlatform>(FVector(GapCenterX, 0.0f, -10.0f), FRotator::ZeroRotator, SpawnParams))
				{
					FP->Tags.Add(GeneratedTag);
				}
			}
			else if (Config.GapCount > 0)
			{
				if (ANeonMovingPlatform* MP = World->SpawnActor<ANeonMovingPlatform>(FVector(GapCenterX, 0.0f, -10.0f), FRotator::ZeroRotator, SpawnParams))
				{
					MP->Tags.Add(GeneratedTag);
					MP->MoveOffset = FVector(0.0f, FMath::Max(160.0f, TrackWidth * 0.28f), 0.0f);
					MP->MoveSpeed = 1.0f + Config.LevelNumber * 0.15f;
					MP->PhaseOffset = Rng.FRandRange(0.0f, PI * 2.0f);
				}
			}
		}
		CursorX += SegLen + GapSize;
	}

	// 1. Split Lane Upper Sky-Bridge (risk/reward upper route with bonus coins + boost pad!)
	const float BridgeSide = (Rng.FRand() < 0.5f) ? -1.0f : 1.0f;
	const float BridgeY = BridgeSide * (TrackWidth * 0.34f);
	const float BridgeStartX = 950.0f;
	const float BridgeLen = FMath::Min(1500.0f, Config.TrackLength * 0.38f);
	const float BridgeCenterX = BridgeStartX + BridgeLen * 0.5f;
	SpawnStyledMesh(World, CubeMesh, MatAccentA, FVector(BridgeStartX - 180.0f, BridgeY, 55.0f), FVector(2.8f, 2.5f, 0.28f), AccentA); // entry step
	SpawnStyledMesh(World, CubeMesh, MatGrid, FVector(BridgeCenterX, BridgeY, 150.0f), FVector(BridgeLen / 100.0f, 2.6f, 0.28f), FLinearColor(0.14f, 0.2f, 0.34f, 1.0f));
	SpawnStyledMesh(World, CubeMesh, MatAccentB, FVector(BridgeCenterX, BridgeY, 165.0f), FVector(BridgeLen / 100.0f, 0.16f, 0.08f), AccentB, false);
	// Bonus coins on the sky-bridge
	for (int32 bc = 0; bc < 3; ++bc)
	{
		const float CoinX = BridgeStartX + 260.0f + bc * (BridgeLen * 0.32f);
		if (ANeonCoinPickup* BonusCoin = World->SpawnActor<ANeonCoinPickup>(FVector(CoinX, BridgeY, 240.0f), FRotator::ZeroRotator, SpawnParams))
		{
			BonusCoin->Tags.Add(GeneratedTag);
			++Summary.CoinsSpawned;
		}
	}
	if (ANeonBoostPad* SkyBoost = World->SpawnActor<ANeonBoostPad>(FVector(BridgeStartX + BridgeLen - 160.0f, BridgeY, 174.0f), FRotator::ZeroRotator, SpawnParams))
	{
		SkyBoost->Tags.Add(GeneratedTag);
	}

	// Ground Boost Pads spaced along the main lane
	for (float BoostX = 680.0f; BoostX < Config.TrackLength - 500.0f; BoostX += 1550.0f)
	{
		const float BoostY = Rng.FRandRange(-TrackWidth * 0.26f, TrackWidth * 0.26f);
		if (ANeonBoostPad* Pad = World->SpawnActor<ANeonBoostPad>(FVector(BoostX, BoostY, 8.0f), FRotator::ZeroRotator, SpawnParams))
		{
			Pad->Tags.Add(GeneratedTag);
		}
	}

	// Checkpoints removed per player feedback for cleaner, uninterrupted runs.

	// Finish deck + open glowing Exit Door Portal
	const float FinishDeckX = Config.TrackLength + 340.0f;
	SpawnStyledMesh(World, CubeMesh, MatGrid, FVector(FinishDeckX, 0.0f, 0.0f), FVector(7.0f, (TrackWidth + 140.0f) / 100.0f, 0.55f), FLinearColor(0.10f, 0.18f, 0.28f, 1.0f));
	SpawnStyledMesh(World, CubeMesh, MatGreen, FVector(FinishDeckX - 350.0f, 0.0f, 12.0f), FVector(0.5f, (TrackWidth + 140.0f) / 100.0f, 0.14f), FLinearColor(0.12f, 1.0f, 0.45f, 1.0f));

	Summary.DoorLocation = FVector(FinishDeckX + 120.0f, 0.0f, 220.0f);
	Summary.ExitDoor = World->SpawnActor<ANeonExitDoor>(Summary.DoorLocation, FRotator::ZeroRotator, SpawnParams);
	if (Summary.ExitDoor)
	{
		Summary.ExitDoor->Tags.Add(GeneratedTag);
		Summary.ExitDoor->SetDoorOpen(true);
	}

	// Randomized main-lane coins
	BuildLayoutPoints(Config, Seed, Summary.CoinPositions, Summary.HazardPositions);
	for (const FVector& CoinPos : Summary.CoinPositions)
	{
		if (CoinPos.Z > 150.0f)
		{
			SpawnStyledMesh(World, CubeMesh, MatAccentA, FVector(CoinPos.X, CoinPos.Y, 95.0f), FVector(2.8f, 2.6f, 0.28f), AccentA);
		}
		if (ANeonCoinPickup* Coin = World->SpawnActor<ANeonCoinPickup>(CoinPos, FRotator::ZeroRotator, SpawnParams))
		{
			Coin->Tags.Add(GeneratedTag);
			++Summary.CoinsSpawned;
		}
	}

	// 2. Power-Up Orbs (Shield, Magnet, SlowMo) distributed across each level
	const ENeonPowerUpType Types[] = { ENeonPowerUpType::Shield, ENeonPowerUpType::Magnet, ENeonPowerUpType::SlowMo };
	const int32 PowerUpCount = FMath::Clamp(2 + (Config.LevelNumber / 2), 2, 5);
	for (int32 p = 0; p < PowerUpCount; ++p)
	{
		const float Alpha = (static_cast<float>(p) + 0.5f) / static_cast<float>(PowerUpCount);
		const float Px = 480.0f + (Config.TrackLength - 900.0f) * Alpha;
		const float Py = Rng.FRandRange(-TrackWidth * 0.28f, TrackWidth * 0.28f);
		if (ANeonPowerUp* Orb = World->SpawnActor<ANeonPowerUp>(FVector(Px, Py, 115.0f), FRotator::ZeroRotator, SpawnParams))
		{
			Orb->Tags.Add(GeneratedTag);
			Orb->SetPowerUpType(Types[(p + Config.LevelNumber) % 3]);
		}
	}

	// Well-spaced 3D sci-fi obstacles (EnergySweeper, OverheadGate, SpinningCross) — zero flat rectangles!
	const float MaxSweepY = FMath::Max(160.0f, TrackWidth * 0.5f - 210.0f);
	for (int32 i = 0; i < Summary.HazardPositions.Num(); ++i)
	{
		const FVector Pos = Summary.HazardPositions[i];
		const float Phase = Rng.FRandRange(0.0f, PI * 2.0f);
		const float Speed = Config.HazardSpeed * Rng.FRandRange(0.88f, 1.18f);

		ENeonHazardStyle Style = ENeonHazardStyle::EnergySweeper;
		const int32 Mod = (i + Config.LevelNumber) % 3;
		if (Mod == 1)      { Style = ENeonHazardStyle::OverheadGate; }
		else if (Mod == 2) { Style = ENeonHazardStyle::SpinningCross; }

		if (ANeonHazardBarrier* H = World->SpawnActor<ANeonHazardBarrier>(Pos, FRotator::ZeroRotator, SpawnParams))
		{
			H->Tags.Add(GeneratedTag);
			H->MoveSpeed = Speed;
			H->PhaseOffset = Phase;
			if (Style == ENeonHazardStyle::OverheadGate)
			{
				H->SetActorLocation(FVector(Pos.X, 0.0f, 152.0f));
				H->MoveOffset = FVector::ZeroVector;
				H->SetHazardStyle(ENeonHazardStyle::OverheadGate, TrackWidth);
			}
			else if (Style == ENeonHazardStyle::SpinningCross)
			{
				const float LaneY = Rng.FRandRange(-MaxSweepY * 0.45f, MaxSweepY * 0.45f);
				H->SetActorLocation(FVector(Pos.X, LaneY, 85.0f));
				H->MoveOffset = FVector::ZeroVector;
				H->SpinSpeedDegPerSec = (Rng.FRand() < 0.5f ? 1.0f : -1.0f) * (80.0f + Config.LevelNumber * 12.0f);
				H->SetHazardStyle(ENeonHazardStyle::SpinningCross, TrackWidth);
			}
			else
			{
				const bool bVertical = Config.bEnableVerticalHazards && (i % 2 == 1);
				H->SetActorLocation(FVector(Pos.X, 0.0f, bVertical ? 145.0f : 85.0f));
				H->MoveOffset = bVertical
					? FVector(0.0f, 0.0f, 95.0f)
					: FVector(0.0f, MaxSweepY, 0.0f);
				H->SetHazardStyle(ENeonHazardStyle::EnergySweeper, TrackWidth);
			}
			++Summary.HazardsSpawned;
		}
	}

	// Patrolling Telegraphing Laser Drones placed cleanly between ground obstacles (Level 2+)
	if (Config.bEnableDrones && Summary.HazardPositions.Num() >= 2)
	{
		const int32 DroneSlots = FMath::Min(Config.LevelNumber - 1, Summary.HazardPositions.Num() - 1);
		for (int32 d = 0; d < DroneSlots; ++d)
		{
			const float MidX = 0.5f * (Summary.HazardPositions[d].X + Summary.HazardPositions[d + 1].X);
			if (ANeonLaserDrone* Drone = World->SpawnActor<ANeonLaserDrone>(FVector(MidX, 0.0f, 430.0f), FRotator::ZeroRotator, SpawnParams))
			{
				Drone->Tags.Add(GeneratedTag);
				Drone->PatrolAmplitudeY = MaxSweepY * 0.8f;
				Drone->PatrolSpeed = 1.05f + Config.LevelNumber * 0.12f;
				Drone->PhaseOffset = Rng.FRandRange(0.0f, PI * 2.0f);
			}
		}
	}

	const int32 LightCount = FMath::Clamp(static_cast<int32>(Config.TrackLength / 900.0f) + 1, 4, 10);
	for (int32 i = 0; i < LightCount; ++i)
	{
		const float Alpha = static_cast<float>(i) / static_cast<float>(FMath::Max(1, LightCount - 1));
		const float X = Alpha * Config.TrackLength;
		const FLinearColor LightColor = (i % 2 == 0) ? AccentA : AccentB;
		SpawnNeonLight(World, FVector(X, 0.0f, 360.0f), LightColor, 6000.0f, 1600.0f);
	}

	return Summary;
}
