#include "NeonCoinDashHUD.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "NeonCoinDashGameMode.h"
#include "NeonDashComponent.h"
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

	if (!GameMode->IsGamePaused())
	{
		bShowSettingsSubmenu = false;
	}

	UFont* Font = GEngine->GetLargeFont();
	const float W = Canvas->SizeX;
	const float H = Canvas->SizeY;

	// Top-left stats panel (+ Combo + Best Score)
	DrawRect(FLinearColor(0.02f, 0.04f, 0.08f, 0.78f), 20.0f, 20.0f, 330.0f, 138.0f);
	DrawText(FString::Printf(TEXT("LEVEL  %d"), GameMode->GetCurrentLevel()), FLinearColor(0.65f, 0.45f, 1.0f, 1.0f), 36.0f, 28.0f, Font, 1.35f);
	DrawText(FString::Printf(TEXT("COINS  %d / %d  (Bonus)"), GameMode->GetCoinsCollected(), GameMode->GetTargetCoins()), FLinearColor(1.0f, 0.85f, 0.2f, 1.0f), 36.0f, 58.0f, Font, 1.12f);
	DrawText(FString::Printf(TEXT("SCORE  %d  (Total %d)"), GameMode->GetScore(), GameMode->GetTotalScore()), FLinearColor(0.25f, 0.88f, 0.96f, 1.0f), 36.0f, 86.0f, Font, 1.08f);
	DrawText(FString::Printf(TEXT("BEST   %d"), GameMode->GetBestScore()), FLinearColor(0.75f, 0.85f, 0.98f, 0.95f), 36.0f, 114.0f, Font, 0.98f);

	// Top-right timer + exit door + stance + best time
	DrawRect(FLinearColor(0.02f, 0.04f, 0.08f, 0.78f), W - 290.0f, 20.0f, 270.0f, 136.0f);
	const FLinearColor TimeColor = GameMode->GetTimeRemaining() <= 10.0f
		? FLinearColor(1.0f, 0.3f, 0.4f, 1.0f)
		: FLinearColor(0.9f, 0.94f, 0.98f, 1.0f);
	DrawText(FString::Printf(TEXT("TIME   %.1fs"), GameMode->GetTimeRemaining()), TimeColor, W - 272.0f, 28.0f, Font, 1.3f);
	DrawText(TEXT("EXIT DOOR: OPEN"), FLinearColor(0.25f, 0.92f, 0.52f, 1.0f), W - 272.0f, 60.0f, Font, 1.12f);

	const float BestTime = GameMode->GetBestTimeForCurrentLevel();
	DrawText(BestTime > 0.0f ? FString::Printf(TEXT("BEST TIME: %.1fs"), BestTime) : TEXT("BEST TIME: --"),
		FLinearColor(0.75f, 0.85f, 0.98f, 0.92f), W - 272.0f, 88.0f, Font, 0.95f);

	if (APlayerController* PC = GetOwningPlayerController())
	{
		if (ANeonRunnerCharacter* Runner = Cast<ANeonRunnerCharacter>(PC->GetPawn()))
		{
			FString StanceText = TEXT("STANCE: RUN");
			FLinearColor StanceColor(0.75f, 0.88f, 0.98f, 1.0f);
			switch (Runner->GetRunnerStance())
			{
			case ENeonRunnerStance::Crouching:    StanceText = TEXT("STANCE: CROUCH"); StanceColor = FLinearColor(0.95f, 0.8f, 0.25f, 1.0f); break;
			case ENeonRunnerStance::Sliding:      StanceText = TEXT("STANCE: SLIDE!"); StanceColor = FLinearColor(0.25f, 0.9f, 0.98f, 1.0f); break;
			case ENeonRunnerStance::DodgeRolling: StanceText = TEXT("DODGE ROLL (SAFE)"); StanceColor = FLinearColor(0.25f, 0.96f, 0.55f, 1.0f); break;
			default: break;
			}
			DrawText(StanceText, StanceColor, W - 272.0f, 114.0f, Font, 0.98f);
		}
	}

	// Active Combo badge + Power-up badges along top-center
	float BadgeY = 22.0f;
	if (GameMode->GetComboMultiplier() >= 2 && !GameMode->IsGamePaused())
	{
		DrawRect(FLinearColor(0.18f, 0.08f, 0.22f, 0.85f), W * 0.5f - 125.0f, BadgeY, 250.0f, 38.0f);
		DrawText(FString::Printf(TEXT("COMBO x%d  (%.1fs)"), GameMode->GetComboMultiplier(), GameMode->GetComboTimeRemaining()),
			FLinearColor(1.0f, 0.78f, 0.22f, 1.0f), W * 0.5f - 98.0f, BadgeY + 9.0f, Font, 1.15f);
		BadgeY += 44.0f;
	}
	if (GameMode->GetShieldCharges() > 0 && !GameMode->IsGamePaused())
	{
		DrawRect(FLinearColor(0.03f, 0.14f, 0.20f, 0.85f), W * 0.5f - 115.0f, BadgeY, 230.0f, 32.0f);
		DrawText(FString::Printf(TEXT("SHIELD x%d"), GameMode->GetShieldCharges()), FLinearColor(0.25f, 0.92f, 1.0f, 1.0f), W * 0.5f - 54.0f, BadgeY + 7.0f, Font, 1.0f);
		BadgeY += 36.0f;
	}
	if (GameMode->IsMagnetActive() && !GameMode->IsGamePaused())
	{
		DrawRect(FLinearColor(0.20f, 0.15f, 0.02f, 0.85f), W * 0.5f - 115.0f, BadgeY, 230.0f, 32.0f);
		DrawText(FString::Printf(TEXT("MAGNET %.1fs"), GameMode->GetMagnetTimeRemaining()), FLinearColor(1.0f, 0.86f, 0.22f, 1.0f), W * 0.5f - 62.0f, BadgeY + 7.0f, Font, 1.0f);
		BadgeY += 36.0f;
	}
	if (GameMode->IsSlowMoActive() && !GameMode->IsGamePaused())
	{
		DrawRect(FLinearColor(0.14f, 0.05f, 0.24f, 0.85f), W * 0.5f - 115.0f, BadgeY, 230.0f, 32.0f);
		DrawText(FString::Printf(TEXT("SLOW-MO %.1fs"), GameMode->GetSlowMoTimeRemaining()), FLinearColor(0.76f, 0.45f, 1.0f, 1.0f), W * 0.5f - 66.0f, BadgeY + 7.0f, Font, 1.0f);
		BadgeY += 36.0f;
	}

	const FString Toast = GameMode->GetToastMessage();
	if (!Toast.IsEmpty() && !GameMode->IsGamePaused())
	{
		DrawRect(FLinearColor(0.03f, 0.10f, 0.14f, 0.86f), W * 0.5f - 190.0f, H * 0.28f, 380.0f, 40.0f);
		DrawText(Toast, FLinearColor(0.32f, 0.96f, 0.65f, 1.0f), W * 0.5f - 140.0f, H * 0.28f + 10.0f, Font, 1.15f);
	}

	const FString ControlsText = TEXT("WASD: Move  |  Mouse: Look  |  Space: Jump  |  Shift: Dash  |  C/Ctrl: Crouch/Slide  |  Q/Alt: Roll  |  Esc: Menu");
	DrawRect(FLinearColor(0.02f, 0.04f, 0.08f, 0.72f), W * 0.5f - 455.0f, H - 52.0f, 910.0f, 34.0f);
	DrawText(ControlsText, FLinearColor(0.84f, 0.92f, 0.98f, 0.96f), W * 0.5f - 436.0f, H - 45.0f, Font, 0.98f);

	// Dash Stamina bar & i-frame indicator above the bottom controls bar
	if (!GameMode->IsGamePaused())
	{
		if (APlayerController* PC = GetOwningPlayerController())
		{
			if (ANeonRunnerCharacter* Runner = Cast<ANeonRunnerCharacter>(PC->GetPawn()))
			{
				if (UNeonDashComponent* Dash = Runner->GetDashComponent())
				{
					const float Stamina = Dash->GetStamina();
					const float StaminaRatio = Dash->GetStaminaRatio();
					const bool bIsDashing = Dash->IsDashing();
					const bool bIsInvulnerable = Runner->IsInvulnerable();

					const float DashPanelW = 380.0f;
					const float DashPanelH = 56.0f;
					const float DashPanelX = W * 0.5f - DashPanelW * 0.5f;
					const float DashPanelY = H - 118.0f;

					const float BarX = DashPanelX + 14.0f;
					const float BarY = DashPanelY + 32.0f;
					const float MaxBarW = DashPanelW - 28.0f;
					const float BarH = 14.0f;

					FLinearColor BarColor(0.20f, 0.88f, 0.94f, 1.0f); // Cyan/emerald when ready
					if (bIsDashing || bIsInvulnerable)
					{
						BarColor = FLinearColor(0.22f, 0.96f, 0.52f, 1.0f); // Bright green during dash/i-frames
					}
					else if (Stamina < Dash->DashCost)
					{
						BarColor = FLinearColor(0.98f, 0.72f, 0.20f, 1.0f); // Amber while recharging
					}

					DrawRect(FLinearColor(0.02f, 0.04f, 0.08f, 0.80f), DashPanelX, DashPanelY, DashPanelW, DashPanelH);
					DrawRect(FLinearColor(0.08f, 0.12f, 0.20f, 0.92f), BarX, BarY, MaxBarW, BarH);

					const float FillW = ComputeDashBarFillWidth(StaminaRatio, MaxBarW);
					if (FillW > 0.0f)
					{
						DrawRect(BarColor, BarX, BarY, FillW, BarH);
					}

					const int32 StaminaPct = FMath::RoundToInt(FMath::Clamp(StaminaRatio, 0.0f, 1.0f) * 100.0f);
					const FString StaminaLabel = FString::Printf(TEXT("DASH STAMINA: %d%%"), StaminaPct);
					const FString StatusLabel = GetDashHudStatusText(bIsDashing, bIsInvulnerable, Stamina, Dash->DashCost);

					DrawText(StaminaLabel, FLinearColor(0.88f, 0.94f, 0.98f, 1.0f), BarX, DashPanelY + 8.0f, Font, 0.95f);
					DrawText(StatusLabel, BarColor, DashPanelX + 198.0f, DashPanelY + 8.0f, Font, 0.95f);
				}
			}
		}
	}

	// Escape Pause Menu + Settings submenu
	if (GameMode->IsGamePaused())
	{
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.58f), 0.0f, 0.0f, W, H);

		float MouseX = -1.0f;
		float MouseY = -1.0f;
		if (APlayerController* PC = GetOwningPlayerController())
		{
			PC->GetMousePosition(MouseX, MouseY);
		}

		if (bShowSettingsSubmenu)
		{
			const FNeonVisualSettings S = GameMode->GetVisualSettings();
			const float PanelW = 480.0f;
			const float PanelH = 410.0f;
			const float PanelX = W * 0.5f - PanelW * 0.5f;
			const float PanelY = H * 0.5f - PanelH * 0.5f;
			DrawRect(FLinearColor(0.03f, 0.05f, 0.11f, 0.95f), PanelX, PanelY, PanelW, PanelH);
			DrawText(TEXT("DISPLAY & CONTROLS"), FLinearColor(0.28f, 0.88f, 0.96f, 1.0f), PanelX + 104.0f, PanelY + 22.0f, Font, 1.55f);

			auto AddSettingRow = [&](float RowY, const FString& Label, const FString& ValueText, FName DecAction, FName IncAction, const FLinearColor& Accent)
			{
				DrawText(Label, FLinearColor(0.9f, 0.94f, 0.98f, 1.0f), PanelX + 36.0f, RowY + 10.0f, Font, 1.1f);
				DrawRect(FLinearColor(0.07f, 0.10f, 0.17f, 0.95f), PanelX + 275.0f, RowY + 2.0f, 96.0f, 36.0f);
				DrawText(ValueText, Accent, PanelX + 298.0f, RowY + 10.0f, Font, 1.08f);
				PauseButtons.Add({ FVector2D(PanelX + 226.0f, RowY + 2.0f), FVector2D(40.0f, 36.0f), DecAction, TEXT("-"), Accent });
				PauseButtons.Add({ FVector2D(PanelX + 380.0f, RowY + 2.0f), FVector2D(40.0f, 36.0f), IncAction, TEXT("+"), Accent });
			};

			AddSettingRow(PanelY + 80.0f,  TEXT("Brightness"),       FString::Printf(TEXT("%.0f%%"), S.Brightness * 100.0f),      TEXT("BrightDown"), TEXT("BrightUp"), FLinearColor(0.98f, 0.82f, 0.25f, 1.0f));
			AddSettingRow(PanelY + 132.0f, TEXT("Glow / Bloom"),     FString::Printf(TEXT("%.0f%%"), (S.BloomIntensity / 1.20f) * 100.0f), TEXT("BloomDown"), TEXT("BloomUp"), FLinearColor(0.95f, 0.35f, 0.65f, 1.0f));
			AddSettingRow(PanelY + 184.0f, TEXT("Reflection Glare"), FString::Printf(TEXT("%.0f%%"), S.ReflectionGlare * 100.0f), TEXT("ReflDown"),   TEXT("ReflUp"),   FLinearColor(0.28f, 0.88f, 0.96f, 1.0f));
			AddSettingRow(PanelY + 236.0f, TEXT("Mouse Look Speed"), FString::Printf(TEXT("%.2fx"), S.MouseSensitivity),          TEXT("SensDown"),   TEXT("SensUp"),   FLinearColor(0.32f, 0.92f, 0.56f, 1.0f));

			PauseButtons.Add({ FVector2D(PanelX + 36.0f, PanelY + 302.0f), FVector2D(196.0f, 44.0f), TEXT("ResetSettings"), TEXT("RESET DEFAULTS"), FLinearColor(0.95f, 0.55f, 0.2f, 1.0f) });
			PauseButtons.Add({ FVector2D(PanelX + 248.0f, PanelY + 302.0f), FVector2D(196.0f, 44.0f), TEXT("Back"), TEXT("BACK"), FLinearColor(0.28f, 0.88f, 0.96f, 1.0f) });
			DrawText(TEXT("Changes apply live & save automatically"), FLinearColor(0.65f, 0.76f, 0.90f, 1.0f), PanelX + 102.0f, PanelY + 364.0f, Font, 0.92f);
		}
		else
		{
			const float PanelW = 360.0f;
			const float PanelH = 422.0f;
			const float PanelX = W * 0.5f - PanelW * 0.5f;
			const float PanelY = H * 0.5f - PanelH * 0.5f;
			DrawRect(FLinearColor(0.03f, 0.05f, 0.11f, 0.94f), PanelX, PanelY, PanelW, PanelH);
			DrawText(TEXT("PAUSED"), FLinearColor(0.28f, 0.88f, 0.96f, 1.0f), PanelX + 122.0f, PanelY + 22.0f, Font, 1.8f);
			DrawText(FString::Printf(TEXT("Level %d  |  Seed %d"), GameMode->GetCurrentLevel(), GameMode->GetCurrentSeed()),
				FLinearColor(0.7f, 0.8f, 0.95f, 1.0f), PanelX + 82.0f, PanelY + 62.0f, Font, 0.95f);

			PauseButtons.Add({ FVector2D(PanelX + 40.0f, PanelY + 98.0f),  FVector2D(280.0f, 44.0f), TEXT("Resume"),   TEXT("RESUME  (Esc)"),            FLinearColor(0.20f, 0.90f, 0.55f, 1.0f) });
			PauseButtons.Add({ FVector2D(PanelX + 40.0f, PanelY + 154.0f), FVector2D(280.0f, 44.0f), TEXT("Settings"), TEXT("SETTINGS (Brightness/Glow)"), FLinearColor(0.98f, 0.80f, 0.22f, 1.0f) });
			PauseButtons.Add({ FVector2D(PanelX + 40.0f, PanelY + 210.0f), FVector2D(280.0f, 44.0f), TEXT("Restart"),  TEXT("RESTART LEVEL (Random)"),   FLinearColor(0.22f, 0.82f, 0.96f, 1.0f) });
			PauseButtons.Add({ FVector2D(PanelX + 40.0f, PanelY + 266.0f), FVector2D(280.0f, 44.0f), TEXT("NewRun"),   TEXT("NEW RUN  (Level 1)"),       FLinearColor(0.70f, 0.45f, 1.0f, 1.0f) });
			PauseButtons.Add({ FVector2D(PanelX + 40.0f, PanelY + 322.0f), FVector2D(280.0f, 44.0f), TEXT("Quit"),     TEXT("QUIT GAME"),                FLinearColor(0.96f, 0.28f, 0.42f, 1.0f) });

			DrawText(FString::Printf(TEXT("Best Score: %d"), GameMode->GetBestScore()), FLinearColor(0.72f, 0.84f, 0.96f, 0.95f), PanelX + 112.0f, PanelY + 382.0f, Font, 0.95f);
		}

		for (const FMenuButtonRect& Btn : PauseButtons)
		{
			const bool bHovered = (MouseX >= Btn.Pos.X && MouseX <= Btn.Pos.X + Btn.Size.X && MouseY >= Btn.Pos.Y && MouseY <= Btn.Pos.Y + Btn.Size.Y);
			const FLinearColor Bg = bHovered ? Btn.Accent * 0.42f : FLinearColor(0.08f, 0.12f, 0.20f, 0.95f);
			DrawRect(Bg, Btn.Pos.X, Btn.Pos.Y, Btn.Size.X, Btn.Size.Y);
			DrawRect(Btn.Accent, Btn.Pos.X, Btn.Pos.Y, 6.0f, Btn.Size.Y);
			const float TextOffsetX = (Btn.Size.X <= 50.0f) ? 14.0f : 22.0f;
			DrawText(Btn.Label, FLinearColor::White, Btn.Pos.X + TextOffsetX, Btn.Pos.Y + (Btn.Size.Y * 0.5f - 9.0f), Font, 1.08f);
		}
		return;
	}

	if (GameMode->GetMatchState() == ENeonMatchState::Lost)
	{
		DrawRect(FLinearColor(0.01f, 0.02f, 0.05f, 0.85f), W * 0.5f - 270.0f, H * 0.5f - 70.0f, 540.0f, 130.0f);
		DrawText(TEXT("TIME UP!"), FLinearColor(1.0f, 0.25f, 0.4f, 1.0f), W * 0.5f - 95.0f, H * 0.5f - 50.0f, Font, 2.2f);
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
			if (Btn.Action == TEXT("Resume"))            { GameMode->SetPaused(false); }
			else if (Btn.Action == TEXT("Settings"))     { bShowSettingsSubmenu = true; }
			else if (Btn.Action == TEXT("Back"))         { bShowSettingsSubmenu = false; }
			else if (Btn.Action == TEXT("Restart"))      { GameMode->RestartLevel(); }
			else if (Btn.Action == TEXT("NewRun"))       { GameMode->StartNewRun(); }
			else if (Btn.Action == TEXT("Quit"))         { GameMode->QuitGame(); }
			else if (Btn.Action == TEXT("BrightDown"))   { GameMode->AdjustVisualSetting(TEXT("Brightness"), -0.10f); }
			else if (Btn.Action == TEXT("BrightUp"))     { GameMode->AdjustVisualSetting(TEXT("Brightness"),  0.10f); }
			else if (Btn.Action == TEXT("BloomDown"))    { GameMode->AdjustVisualSetting(TEXT("Bloom"),      -0.10f); }
			else if (Btn.Action == TEXT("BloomUp"))      { GameMode->AdjustVisualSetting(TEXT("Bloom"),       0.10f); }
			else if (Btn.Action == TEXT("ReflDown"))     { GameMode->AdjustVisualSetting(TEXT("Reflections"), -0.10f); }
			else if (Btn.Action == TEXT("ReflUp"))       { GameMode->AdjustVisualSetting(TEXT("Reflections"),  0.10f); }
			else if (Btn.Action == TEXT("SensDown"))     { GameMode->AdjustVisualSetting(TEXT("Sensitivity"), -0.15f); }
			else if (Btn.Action == TEXT("SensUp"))       { GameMode->AdjustVisualSetting(TEXT("Sensitivity"),  0.15f); }
			else if (Btn.Action == TEXT("ResetSettings")){ GameMode->ResetVisualSettings(); }
			return true;
		}
	}
	return false;
}

float ANeonCoinDashHUD::ComputeDashBarFillWidth(float StaminaRatio, float MaxBarWidth)
{
	if (MaxBarWidth <= 0.0f)
	{
		return 0.0f;
	}
	return FMath::Clamp(StaminaRatio, 0.0f, 1.0f) * MaxBarWidth;
}

FString ANeonCoinDashHUD::GetDashHudStatusText(bool bIsDashing, bool bIsInvulnerable, float Stamina, float DashCost)
{
	if (bIsDashing && bIsInvulnerable)
	{
		return TEXT("DASHING (I-FRAMES)");
	}
	if (bIsDashing)
	{
		return TEXT("DASHING");
	}
	if (bIsInvulnerable)
	{
		return TEXT("I-FRAMES ACTIVE");
	}
	if (Stamina >= DashCost)
	{
		return TEXT("DASH READY");
	}
	return TEXT("RECHARGING");
}
