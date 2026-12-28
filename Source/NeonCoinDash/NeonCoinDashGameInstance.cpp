#include "NeonCoinDashGameInstance.h"

#include "HAL/PlatformTime.h"
#include "Misc/ConfigCacheIni.h"

namespace
{
	const TCHAR* SettingsSection = TEXT("/Script/NeonCoinDash.NeonCoinDashSettings");
}

void FNeonVisualSettings::Clamp()
{
	Brightness = FMath::Clamp(Brightness, 0.30f, 1.40f);
	BloomIntensity = FMath::Clamp(BloomIntensity, 0.00f, 1.20f);
	ReflectionGlare = FMath::Clamp(ReflectionGlare, 0.00f, 1.00f);
	MouseSensitivity = FMath::Clamp(MouseSensitivity, 0.40f, 2.20f);
}

void UNeonCoinDashGameInstance::Init()
{
	Super::Init();
	LoadSettings();
}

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

void UNeonCoinDashGameInstance::LoadSettings()
{
	if (GConfig)
	{
		GConfig->GetFloat(SettingsSection, TEXT("Brightness"), VisualSettings.Brightness, GGameUserSettingsIni);
		GConfig->GetFloat(SettingsSection, TEXT("BloomIntensity"), VisualSettings.BloomIntensity, GGameUserSettingsIni);
		GConfig->GetFloat(SettingsSection, TEXT("ReflectionGlare"), VisualSettings.ReflectionGlare, GGameUserSettingsIni);
		GConfig->GetFloat(SettingsSection, TEXT("MouseSensitivity"), VisualSettings.MouseSensitivity, GGameUserSettingsIni);
	}
	VisualSettings.Clamp();
}

void UNeonCoinDashGameInstance::SaveSettings() const
{
	if (GConfig)
	{
		GConfig->SetFloat(SettingsSection, TEXT("Brightness"), VisualSettings.Brightness, GGameUserSettingsIni);
		GConfig->SetFloat(SettingsSection, TEXT("BloomIntensity"), VisualSettings.BloomIntensity, GGameUserSettingsIni);
		GConfig->SetFloat(SettingsSection, TEXT("ReflectionGlare"), VisualSettings.ReflectionGlare, GGameUserSettingsIni);
		GConfig->SetFloat(SettingsSection, TEXT("MouseSensitivity"), VisualSettings.MouseSensitivity, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

void UNeonCoinDashGameInstance::ResetVisualSettings()
{
	VisualSettings = FNeonVisualSettings();
	SaveSettings();
}
