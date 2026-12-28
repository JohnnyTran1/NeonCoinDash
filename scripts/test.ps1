[CmdletBinding()]
param(
	[string]$Filter = 'NeonCoinDash',
	[switch]$Build
)

$ErrorActionPreference = 'Stop'

$ProjectRoot = Split-Path -Parent $PSScriptRoot
$UProject    = Join-Path $ProjectRoot 'NeonCoinDash.uproject'
$EngineRoot  = 'E:\EpicGames\Engines\UE_5.9'
$UBT         = Join-Path $EngineRoot 'Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.exe'
$EditorCmd   = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$ReportDir   = Join-Path $ProjectRoot 'Saved\AutomationReports'
$LogFile     = Join-Path $ProjectRoot 'Saved\Logs\AutomationTest.log'

if ($Build) {
	Write-Host "Building NeonCoinDashEditor..." -ForegroundColor Cyan
	& $UBT NeonCoinDashEditor Win64 Development $UProject -WaitMutex
	if ($LASTEXITCODE -ne 0) {
		throw "UnrealBuildTool failed with exit code $LASTEXITCODE"
	}
}

if (Test-Path $ReportDir) { Remove-Item -LiteralPath $ReportDir -Recurse -Force }
New-Item -ItemType Directory -Path $ReportDir -Force | Out-Null
New-Item -ItemType Directory -Path (Split-Path $LogFile) -Force | Out-Null

Write-Host "Running UE 5.9 automation tests (Filter: $Filter)..." -ForegroundColor Cyan
$args = @(
	$UProject,
	"-ExecCmds=Automation RunTests $Filter; Quit",
	"-ReportExportPath=$ReportDir",
	"-abslog=$LogFile",
	'-unattended',
	'-nopause',
	'-NullRHI',
	'-nosplash',
	'-NoSound',
	'-stdout'
)

& $EditorCmd @args
$ueExit = $LASTEXITCODE

$reportJson = Join-Path $ReportDir 'index.json'
if (-not (Test-Path $reportJson)) {
	Write-Warning "Automation report index.json not found at $reportJson (UE exit code: $ueExit)"
	if (Test-Path $LogFile) {
		Select-String -Path $LogFile -Pattern 'LogAutomationController:|Automation.*Test|Error:' | Select-Object -Last 30 | ForEach-Object { $_.Line }
	}
	exit 1
}

$report = Get-Content -LiteralPath $reportJson -Raw | ConvertFrom-Json
$passed = $report.succeeded + $report.succeededWithWarnings
$failed = $report.failed
$notRun = $report.notRun

Write-Host ""
Write-Host "=== Automation Test Summary ===" -ForegroundColor Cyan
foreach ($t in $report.tests) {
	$status = $t.state
	$color = if ($status -eq 'Success') { 'Green' } elseif ($status -eq 'SuccessWithWarnings') { 'Yellow' } else { 'Red' }
	Write-Host ("  [{0}] {1}" -f $status, $t.fullTestPath) -ForegroundColor $color
}
Write-Host ("Passed: {0} | Failed: {1} | NotRun: {2} | TotalDuration: {3:N2}s" -f $passed, $failed, $notRun, $report.totalDuration)

if ($failed -gt 0 -or $passed -eq 0) {
	exit 1
}
exit 0
