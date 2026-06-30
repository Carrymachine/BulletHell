param(
    [string]$EpicGamesRoot = "C:\Program Files\Epic Games",
    [string]$OutputRoot = "D:\",
    [string[]]$Versions = @("5.5", "5.6", "5.7"),
    [switch]$RequireAll
)

$ErrorActionPreference = "Stop"

$pluginPath = Join-Path $PSScriptRoot "AutoMannyRig.uplugin"
if (-not (Test-Path -LiteralPath $pluginPath)) {
    throw "Plugin descriptor not found: $pluginPath"
}

$built = @()
$missing = @()

foreach ($version in $Versions) {
    $engineDir = Join-Path $EpicGamesRoot "UE_$version"
    $runUat = Join-Path $engineDir "Engine\Build\BatchFiles\RunUAT.bat"
    $packageDir = Join-Path $OutputRoot "AutoMannyRigMVP_Package_UE$version"

    if (-not (Test-Path -LiteralPath $runUat)) {
        $missing += $version
        Write-Warning "UE $version was not found at $engineDir. Skipping."
        continue
    }

    Write-Host "Building AutoMannyRig for UE $version..."
    & $runUat BuildPlugin `
        -Plugin="$pluginPath" `
        -Package="$packageDir" `
        -TargetPlatforms=Win64

    if ($LASTEXITCODE -ne 0) {
        throw "BuildPlugin failed for UE $version with exit code $LASTEXITCODE"
    }

    $built += $packageDir
}

if ($RequireAll -and $missing.Count -gt 0) {
    throw "Missing required Unreal Engine versions: $($missing -join ', ')"
}

if ($built.Count -eq 0) {
    throw "No supported Unreal Engine versions were found."
}

Write-Host ""
Write-Host "Built packages:"
$built | ForEach-Object { Write-Host " - $_" }

if ($missing.Count -gt 0) {
    Write-Host ""
    Write-Host "Skipped missing versions: $($missing -join ', ')"
}
