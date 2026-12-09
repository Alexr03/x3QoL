<#
.SYNOPSIS
    Builds build\Release\x3QoL.dll and runs the two tests that need no game: every address against
    the executable on disk, and the DLL loaded in a throwaway process.
#>
param([string]$Exe = 'I:\VI\GTA6\game_scarlett_master.exe')
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$cmake = 'C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
if (-not (Test-Path $cmake)) { $cmake = 'cmake' }
if (-not (Test-Path "$root\build")) { & $cmake -S $root -B "$root\build" -A x64 | Out-Null }
& $cmake --build "$root\build" --config Release
if ($LASTEXITCODE -ne 0) { throw "build failed" }
python "$PSScriptRoot\check-addresses.py" $Exe
if ($LASTEXITCODE -ne 0) { throw "an address does not check" }
python "$PSScriptRoot\load-test.py" "$root\build\Release\x3QoL.dll"
if ($LASTEXITCODE -ne 0) { throw "the DLL does not load" }
