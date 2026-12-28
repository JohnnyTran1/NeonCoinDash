#include "NeonCoinDashGameInstance.h"

#include "HAL/PlatformTime.h"

void UNeonCoinDashGameInstance::StartNewRun()
{
	CurrentLevel = 1;
	TotalScore = 0;
	GenerateNextSeed();
}

void UNeonCoinDashGameInstance::AdvanceToNextLevel(int32 LevelScore)
{
	TotalScore += FMath::Max(0, LevelScore);
	++CurrentLevel;
	GenerateNextSeed();
}

int32 UNeonCoinDashGameInstance::GenerateNextSeed()
{
	++RunCounter;
	const int64 Cycles = static_cast<int64>(FPlatformTime::Cycles64());
	const int32 Mixed = static_cast<int32>((Cycles ^ (static_cast<int64>(RunCounter) * 2654435761LL) ^ (static_cast<int64>(CurrentLevel) * 97531LL)) & 0x7FFFFFFF);
	LastSeed = (Mixed == LastSeed) ? (Mixed + 17) : Mixed;
	if (LastSeed == 0)
	{
		LastSeed = 1337 + RunCounter;
	}
	return LastSeed;
}
