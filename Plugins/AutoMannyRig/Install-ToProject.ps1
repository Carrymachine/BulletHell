param(
    [Parameter(Mandatory = $true)]
    [string]$ProjectPath,

    [switch]$Force
)

$ErrorActionPreference = "Stop"

$source = Split-Path -Parent $MyInvocation.MyCommand.Path
$resolvedProject = Resolve-Path -LiteralPath $ProjectPath
$projectDir = Split-Path -Parent $resolvedProject
$pluginRoot = Join-Path $projectDir "Plugins"
$destination = Join-Path $pluginRoot "AutoMannyRig"

if (-not (Test-Path -LiteralPath $pluginRoot)) {
    New-Item -ItemType Directory -Path $pluginRoot | Out-Null
}

if (Test-Path -LiteralPath $destination) {
    if (-not $Force) {
        throw "Destination already exists: $destination. Re-run with -Force to replace it."
    }
    Remove-Item -LiteralPath $destination -Recurse -Force
}

$exclude = @(".git", "Intermediate", "Saved")
New-Item -ItemType Directory -Path $destination | Out-Null

Get-ChildItem -LiteralPath $source -Force | Where-Object {
    $exclude -notcontains $_.Name
} | ForEach-Object {
    Copy-Item -LiteralPath $_.FullName -Destination $destination -Recurse -Force
}

Write-Host "Installed AutoMannyRig plugin to: $destination"
Write-Host "Open the project, enable the plugin, then restart Unreal Editor."
