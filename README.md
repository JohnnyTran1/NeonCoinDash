# Neon Coin Dash

First Unreal Engine 5.9 + AI vibe-coded game project.

- **Engine:** Unreal Engine `5.9.0` (`E:\EpicGames\Engines\UE_5.9`)
- **Compiler:** Visual Studio Community 2026 (`MSVC 14.50`)
- **Assets & 3D:** Blender `5.3.1` + `mcp-for-blender`
- **MCP:** Built-in UE 5.9 `unreal-mcp` (`http://127.0.0.1:8000/mcp`) + `blender-mcp`
- **Core gameplay classes:**
  - `ANeonCoinDashGameMode` — score, coin count, match timer, win/loss states
  - `ANeonCoinPickup` — spinning collectible coin pickup trigger
- **Automated tests:** `NeonCoinDash.*` (`ScoreAndWin`, `TimerLoss`, `CollectOnce`)
