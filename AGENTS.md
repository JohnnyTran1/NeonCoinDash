@../AGENTS.md

## NeonCoinDash Project Commands

- **Build Editor target:**
  ```powershell
  & "E:\EpicGames\Engines\UE_5.9\Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.exe" NeonCoinDashEditor Win64 Development "E:\Projects\Unreal\NeonCoinDash\NeonCoinDash.uproject" -WaitMutex
  ```
- **Run Automation Tests (headless):**
  ```powershell
  powershell -NoProfile -ExecutionPolicy Bypass -File "E:\Projects\Unreal\NeonCoinDash\scripts\test.ps1" -Build
  ```
- **Multi-Agent Board & Worktree Rules (`NEON` on AgentBoard):**
  1. Check `next_task` / `list_tasks` (`projectKey: "NEON"`) and call `claim_task` before editing files.
  2. Run parallel C++ work in isolated worktrees (e.g. `git worktree add ..\NeonCoinDash-wt-feature -b feat/feature`); never run concurrent edits on `.uasset`, `.umap`, or `.blend` files (`singleOwnerLock: true`).
  3. Run `scripts\test.ps1 -Build`, then report via `record_attempt` (`passed: true/false`) so passing work moves to `Review` for cross-model inspection and failing runs stop at `maxAttempts`.
