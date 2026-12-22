<#
.SYNOPSIS
    Builds the release zip: x3QoL.dll and x3qol.ini, to drag into larp's mods folder.
#>
[CmdletBinding()]
param(
    [string]$Version = "dev",
    [switch]$SkipBuild
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$dist = Join-Path $root "dist"
$stage = Join-Path $dist "stage"
$zip = Join-Path $dist "x3QoL-$Version.zip"

if (-not $SkipBuild) {
    cmake -S $root -B "$root\build" -A x64
    if ($LASTEXITCODE -ne 0) { throw "cmake configure failed" }
    cmake --build "$root\build" --config Release
    if ($LASTEXITCODE -ne 0) { throw "cmake build failed" }
}

Remove-Item $stage, $zip -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Path $stage -Force | Out-Null
Copy-Item "$root\build\Release\x3QoL.dll", "$root\config\x3qol.ini" $stage
Copy-Item "$root\LICENSE" "$stage\x3QoL-LICENSE.txt"
if ((Get-Item "$stage\x3QoL.dll").Length -lt 10KB) { throw "x3QoL.dll is missing or empty" }

Compress-Archive -Path "$stage\*" -DestinationPath $zip -Force
Remove-Item $stage -Recurse -Force
Write-Host "wrote $zip"
