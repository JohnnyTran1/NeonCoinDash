#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "NeonCoinDashHUD.generated.h"

class ANeonCoinDashGameMode;

UCLASS()
class NEONCOINDASH_API ANeonCoinDashHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
	bool HandleMenuClick(float MouseX, float MouseY, ANeonCoinDashGameMode* GameMode);

private:
	struct FMenuButtonRect
	{
		FVector2D Pos;
		FVector2D Size;
		FName Action;
		FString Label;
		FLinearColor Accent;
	};

	TArray<FMenuButtonRect> PauseButtons;
	bool bShowSettingsSubmenu = false;
};
