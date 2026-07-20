# Build and run the CordPlusPlus tests from any PowerShell prompt.
#
# It sets up the Visual Studio build environment itself (so you do NOT need the
# "Developer PowerShell"), configures + builds the `msvc` preset, then runs
# ctest. Any arguments you pass are forwarded straight to ctest.
#
# Usage:
#   .\test.ps1                  # configure, build, run all tests
#   .\test.ps1 -R snowflake     # only tests matching "snowflake"
#   .\test.ps1 -V               # verbose (see output of passing tests too)
#   .\test.ps1 --output-on-failure   # (already the preset default)
#
# If PowerShell blocks the script, run it once as:
#   powershell -ExecutionPolicy Bypass -File .\test.ps1

$ErrorActionPreference = "Stop"

# Locate Visual Studio.
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -property installationPath
if (-not $vs) { throw "Visual Studio not found (vswhere returned nothing)." }

# Enter the VS dev environment (puts cl.exe on PATH) for x64.
Import-Module "$vs\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation `
    -DevCmdArguments "-arch=x64 -host_arch=x64" | Out-Null

# Prepend the VS-bundled CMake + Ninja.
$cmakeBin = "$vs\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin"
$ninjaBin = "$vs\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja"
$env:PATH = "$cmakeBin;$ninjaBin;$env:PATH"

Set-Location $PSScriptRoot

cmake --preset msvc
cmake --build --preset msvc
ctest --preset msvc @args
exit $LASTEXITCODE
