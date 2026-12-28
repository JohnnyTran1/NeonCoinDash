#pragma once

#include "CoreMinimal.h"

class ANeonExitDoor;
class ANeonStormWall;
class UWorld;

struct NEONCOINDASH_API FNeonLevelConfig
{
	int32 LevelNumber = 1;
	float TrackLength = 3600.0f;
	int32 TargetCoins = 8;
	int32 HazardCount = 5;
	float HazardSpeed = 1.35f;
	float TimeLimitSeconds = 52.0f;
	int32 GapCount = 0;
	bool bEnableVerticalHazards = false;
	bool bEnableDoubleHazards = false;
	bool bEnableElevatedPaths = false;
	bool bEnableDrones = false;
	bool bEnableFallingPlatforms = false;
	float StormWallSpeed = 175.0f;
};

struct NEONCOINDASH_API FNeonGeneratedLevelSummary
{
	int32 Seed = 0;
	int32 CoinsSpawned = 0;
	int32 HazardsSpawned = 0;
	FVector StartSpawnLocation = FVector::ZeroVector;
	FVector DoorLocation = FVector::ZeroVector;
	TArray<FVector> CoinPositions;
	TArray<FVector> HazardPositions;
	TObjectPtr<ANeonExitDoor> ExitDoor = nullptr;
	TObjectPtr<ANeonStormWall> StormWall = nullptr;
};

class NEONCOINDASH_API FNeonLevelGenerator
{
public:
	static FNeonLevelConfig BuildConfigForLevel(int32 LevelNumber);
	static void BuildLayoutPoints(const FNeonLevelConfig& Config, int32 Seed, TArray<FVector>& OutCoins, TArray<FVector>& OutHazards);
	static FNeonGeneratedLevelSummary GenerateWorld(UWorld* World, const FNeonLevelConfig& Config, int32 Seed);
};
