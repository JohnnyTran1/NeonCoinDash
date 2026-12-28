@echo off
set "UE-LocalDataCachePath=E:\Projects\Unreal\DerivedDataCache"
start "" "E:\EpicGames\Engines\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "E:\Projects\Unreal\NeonCoinDash\NeonCoinDash.uproject" /Game/Maps/Lvl_NeonArena -game -windowed -ResX=1280 -ResY=720 -nosplash
