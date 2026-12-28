#include "NeonCoinDashHUD.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "NeonCoinDashGameMode.h"

void ANeonCoinDashHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas || !GEngine)
	{
		return;
	}

	UWorld* World = GetWorld();
	ANeonCoinDashGameMode* GameMode = World ? World->GetAuthGameMode<ANeonCoinDashGameMode>() : nullptr;
	if (!GameMode)
	{
		return;
	}

	UFont* Font = GEngine->GetLargeFont();
	const float W = Canvas->SizeX;
	const float H = Canvas->SizeY;

	const FString CoinsText = FString::Printf(TEXT("COINS  %d / %d"), GameMode->GetCoinsCollected(), GameMode->GetTargetCoins());
	const FString ScoreText = FString::Printf(TEXT("SCORE  %d"), GameMode->GetScore());
	const FString TimeText = FString::Printf(TEXT("TIME   %.1fs"), GameMode->GetTimeRemaining());

	DrawRect(FLinearColor(0.02f, 0.04f, 0.08f, 0.72f), 20.0f, 20.0f, 280.0f, 76.0f);
	DrawText(CoinsText, FLinearColor(1.0f, 0.85f, 0.1f, 1.0f), 36.0f, 30.0f, Font, 1.35f);
	DrawText(ScoreText, FLinearColor(0.15f, 0.95f, 1.0f, 1.0f), 36.0f, 60.0f, Font, 1.25f);

	DrawRect(FLinearColor(0.02f, 0.04f, 0.08f, 0.72f), W - 250.0f, 20.0f, 230.0f, 48.0f);
	const FLinearColor TimeColor = GameMode->GetTimeRemaining() <= 10.0f
		? FLinearColor(1.0f, 0.2f, 0.35f, 1.0f)
		: FLinearColor(0.95f, 0.98f, 1.0f, 1.0f);
	DrawText(TimeText, TimeColor, W - 232.0f, 30.0f, Font, 1.35f);

	const FString ControlsText = TEXT("WASD / Arrows: Move   |   Space: Jump   |   Shift: Dash   |   R: Restart");
	DrawRect(FLinearColor(0.02f, 0.04f, 0.08f, 0.65f), W * 0.5f - 310.0f, H - 52.0f, 620.0f, 34.0f);
	DrawText(ControlsText, FLinearColor(0.8f, 0.92f, 1.0f, 0.95f), W * 0.5f - 290.0f, H - 45.0f, Font, 1.0f);

	const ENeonMatchState State = GameMode->GetMatchState();
	if (State != ENeonMatchState::Playing)
	{
		DrawRect(FLinearColor(0.01f, 0.02f, 0.05f, 0.8f), W * 0.5f - 270.0f, H * 0.5f - 70.0f, 540.0f, 130.0f);
		if (State == ENeonMatchState::Won)
		{
			DrawText(TEXT("YOU WIN!"), FLinearColor(0.2f, 1.0f, 0.55f, 1.0f), W * 0.5f - 95.0f, H * 0.5f - 50.0f, Font, 2.2f);
			DrawText(FString::Printf(TEXT("Score: %d  |  Time Left: %.1fs  |  Press R to Play Again"), GameMode->GetScore(), GameMode->GetTimeRemaining()),
				FLinearColor::White, W * 0.5f - 245.0f, H * 0.5f + 12.0f, Font, 1.0f);
		}
		else
		{
			DrawText(TEXT("TIME UP!"), FLinearColor(1.0f, 0.2f, 0.4f, 1.0f), W * 0.5f - 95.0f, H * 0.5f - 50.0f, Font, 2.2f);
			DrawText(FString::Printf(TEXT("Coins: %d / %d  |  Press R to Retry"), GameMode->GetCoinsCollected(), GameMode->GetTargetCoins()),
				FLinearColor::White, W * 0.5f - 175.0f, H * 0.5f + 12.0f, Font, 1.0f);
		}
	}
}
