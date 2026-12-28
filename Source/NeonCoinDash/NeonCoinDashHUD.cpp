#include "NeonCoinDashHUD.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "NeonCoinDashGameMode.h"
#include "NeonRunnerCharacter.h"

void ANeonCoinDashHUD::DrawHUD()
{
	Super::DrawHUD();
	PauseButtons.Reset();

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

	// Top-left stats panel
	DrawRect(FLinearColor(0.02f, 0.04f, 0.08f, 0.78f), 20.0f, 20.0f, 310.0f, 108.0f);
	DrawText(FString::Printf(TEXT("LEVEL  %d"), GameMode->GetCurrentLevel()), FLinearColor(0.65f, 0.45f, 1.0f, 1.0f), 36.0f, 28.0f, Font, 1.35f);
	DrawText(FString::Printf(TEXT("COINS  %d / %d  (Bonus)"), GameMode->GetCoinsCollected(), GameMode->GetTargetCoins()), FLinearColor(1.0f, 0.85f, 0.1f, 1.0f), 36.0f, 58.0f, Font, 1.15f);
	DrawText(FString::Printf(TEXT("SCORE  %d  (Total %d)"), GameMode->GetScore(), GameMode->GetTotalScore()), FLinearColor(0.15f, 0.95f, 1.0f, 1.0f), 36.0f, 88.0f, Font, 1.1f);

	// Top-right timer + exit door + stance indicator
	DrawRect(FLinearColor(0.02f, 0.04f, 0.08f, 0.78f), W - 280.0f, 20.0f, 260.0f, 108.0f);
	const FLinearColor TimeColor = GameMode->GetTimeRemaining() <= 10.0f
		? FLinearColor(1.0f, 0.2f, 0.35f, 1.0f)
		: FLinearColor(0.95f, 0.98f, 1.0f, 1.0f);
	DrawText(FString::Printf(TEXT("TIME   %.1fs"), GameMode->GetTimeRemaining()), TimeColor, W - 262.0f, 28.0f, Font, 1.3f);
	DrawText(TEXT("EXIT DOOR: OPEN"), FLinearColor(0.15f, 1.0f, 0.48f, 1.0f), W - 262.0f, 60.0f, Font, 1.15f);

	if (APlayerController* PC = GetOwningPlayerController())
	{
		if (ANeonRunnerCharacter* Runner = Cast<ANeonRunnerCharacter>(PC->GetPawn()))
		{
			FString StanceText = TEXT("STANCE: RUN");
			FLinearColor StanceColor(0.75f, 0.9f, 1.0f, 1.0f);
			switch (Runner->GetRunnerStance())
			{
			case ENeonRunnerStance::Crouching:
				StanceText = TEXT("STANCE: CROUCH");
				StanceColor = FLinearColor(0.95f, 0.8f, 0.2f, 1.0f);
				break;
			case ENeonRunnerStance::Sliding:
				StanceText = TEXT("STANCE: SLIDE!");
				StanceColor = FLinearColor(0.2f, 0.95f, 1.0f, 1.0f);
				break;
			case ENeonRunnerStance::DodgeRolling:
				StanceText = TEXT("DODGE ROLL (SAFE)");
				StanceColor = FLinearColor(0.2f, 1.0f, 0.55f, 1.0f);
				break;
			default:
				break;
			}
			DrawText(StanceText, StanceColor, W - 262.0f, 92.0f, Font, 1.0f);
		}
	}

	// All-coins bonus banner
	if (GameMode->HasAllCoinsBonus() && !GameMode->IsGamePaused() && GameMode->GetMatchState() == ENeonMatchState::Playing)
	{
		DrawRect(FLinearColor(0.18f, 0.14f, 0.02f, 0.82f), W * 0.5f - 190.0f, 24.0f, 380.0f, 40.0f);
		DrawText(TEXT("ALL COINS BONUS! +100"), FLinearColor(1.0f, 0.88f, 0.15f, 1.0f), W * 0.5f - 140.0f, 34.0f, Font, 1.15f);
	}

	// Bottom-center controls bar
	const FString ControlsText = TEXT("WASD: Move  |  Mouse: Look  |  Space: Jump  |  Shift: Dash  |  C/Ctrl: Crouch/Slide  |  Q/Alt: Roll  |  Esc: Menu");
	DrawRect(FLinearColor(0.02f, 0.04f, 0.08f, 0.72f), W * 0.5f - 455.0f, H - 52.0f, 910.0f, 34.0f);
	DrawText(ControlsText, FLinearColor(0.84f, 0.93f, 1.0f, 0.96f), W * 0.5f - 436.0f, H - 45.0f, Font, 0.98f);

	// Escape Pause Menu
	if (GameMode->IsGamePaused())
	{
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f), 0.0f, 0.0f, W, H);

		const float PanelW = 360.0f;
		const float PanelH = 340.0f;
		const float PanelX = W * 0.5f - PanelW * 0.5f;
		const float PanelY = H * 0.5f - PanelH * 0.5f;
		DrawRect(FLinearColor(0.03f, 0.05f, 0.11f, 0.94f), PanelX, PanelY, PanelW, PanelH);
		DrawText(TEXT("PAUSED"), FLinearColor(0.15f, 0.95f, 1.0f, 1.0f), PanelX + 122.0f, PanelY + 22.0f, Font, 1.8f);
		DrawText(FString::Printf(TEXT("Level %d  |  Seed %d"), GameMode->GetCurrentLevel(), GameMode->GetCurrentSeed()),
			FLinearColor(0.7f, 0.8f, 0.95f, 1.0f), PanelX + 82.0f, PanelY + 62.0f, Font, 0.95f);

		PauseButtons.Add({ FVector2D(PanelX + 40.0f, PanelY + 98.0f), FVector2D(280.0f, 44.0f), TEXT("Resume"), TEXT("RESUME  (Esc)"), FLinearColor(0.12f, 0.9f, 0.55f, 1.0f) });
		PauseButtons.Add({ FVector2D(PanelX + 40.0f, PanelY + 154.0f), FVector2D(280.0f, 44.0f), TEXT("Restart"), TEXT("RESTART LEVEL (Random)"), FLinearColor(0.15f, 0.8f, 1.0f, 1.0f) });
		PauseButtons.Add({ FVector2D(PanelX + 40.0f, PanelY + 210.0f), FVector2D(280.0f, 44.0f), TEXT("NewRun"), TEXT("NEW RUN  (Level 1)"), FLinearColor(0.72f, 0.45f, 1.0f, 1.0f) });
		PauseButtons.Add({ FVector2D(PanelX + 40.0f, PanelY + 266.0f), FVector2D(280.0f, 44.0f), TEXT("Quit"), TEXT("QUIT GAME"), FLinearColor(1.0f, 0.25f, 0.4f, 1.0f) });

		float MouseX = -1.0f;
		float MouseY = -1.0f;
		if (APlayerController* PC = GetOwningPlayerController())
		{
			PC->GetMousePosition(MouseX, MouseY);
		}

		for (const FMenuButtonRect& Btn : PauseButtons)
		{
			const bool bHovered = (MouseX >= Btn.Pos.X && MouseX <= Btn.Pos.X + Btn.Size.X && MouseY >= Btn.Pos.Y && MouseY <= Btn.Pos.Y + Btn.Size.Y);
			const FLinearColor Bg = bHovered ? Btn.Accent * 0.45f : FLinearColor(0.08f, 0.12f, 0.20f, 0.95f);
			DrawRect(Bg, Btn.Pos.X, Btn.Pos.Y, Btn.Size.X, Btn.Size.Y);
			DrawRect(Btn.Accent, Btn.Pos.X, Btn.Pos.Y, 6.0f, Btn.Size.Y);
			DrawText(Btn.Label, FLinearColor::White, Btn.Pos.X + 26.0f, Btn.Pos.Y + 13.0f, Font, 1.1f);
		}
		return;
	}

	if (GameMode->GetMatchState() == ENeonMatchState::Lost)
	{
		DrawRect(FLinearColor(0.01f, 0.02f, 0.05f, 0.85f), W * 0.5f - 270.0f, H * 0.5f - 70.0f, 540.0f, 130.0f);
		DrawText(TEXT("TIME UP!"), FLinearColor(1.0f, 0.2f, 0.4f, 1.0f), W * 0.5f - 95.0f, H * 0.5f - 50.0f, Font, 2.2f);
		DrawText(FString::Printf(TEXT("Coins: %d / %d  |  Press R for New Layout"), GameMode->GetCoinsCollected(), GameMode->GetTargetCoins()),
			FLinearColor::White, W * 0.5f - 205.0f, H * 0.5f + 12.0f, Font, 1.0f);
	}
}

bool ANeonCoinDashHUD::HandleMenuClick(float MouseX, float MouseY, ANeonCoinDashGameMode* GameMode)
{
	if (!GameMode || !GameMode->IsGamePaused())
	{
		return false;
	}

	for (const FMenuButtonRect& Btn : PauseButtons)
	{
		if (MouseX >= Btn.Pos.X && MouseX <= Btn.Pos.X + Btn.Size.X &&
			MouseY >= Btn.Pos.Y && MouseY <= Btn.Pos.Y + Btn.Size.Y)
		{
			if (Btn.Action == TEXT("Resume"))
			{
				GameMode->SetPaused(false);
			}
			else if (Btn.Action == TEXT("Restart"))
			{
				GameMode->RestartLevel();
			}
			else if (Btn.Action == TEXT("NewRun"))
			{
				GameMode->StartNewRun();
			}
			else if (Btn.Action == TEXT("Quit"))
			{
				GameMode->QuitGame();
			}
			return true;
		}
	}
	return false;
}
