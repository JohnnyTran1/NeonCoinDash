@../AGENTS.md

## NeonCoinDash Project Commands

- **Build Editor target:**
  ```powershell
  & "E:\EpicGames\Engines\UE_5.9\Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.exe" NeonCoinDashEditor Win64 Development "E:\Projects\Unreal\NeonCoinDash\NeonCoinDash.uproject" -WaitMutex
  ```
- **Run Automation Tests (headless):**
  ```powershell
  & "E:\EpicGames\Engines\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "E:\Projects\Unreal\NeonCoinDash\NeonCoinDash.uproject" -ExecCmds="Automation RunTests NeonCoinDash; Quit" -unattended -nopause -NullRHI -nosplash -log
  ```
