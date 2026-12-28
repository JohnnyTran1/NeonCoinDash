#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "NeonCoinDashHUD.generated.h"

UCLASS()
class NEONCOINDASH_API ANeonCoinDashHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
