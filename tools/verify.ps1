# Rebuild and run the native rule-kernel checks and scripted playthrough.
# Requires a g++ (C++17) on PATH. Run from any directory:
#   pwsh tools/verify.ps1
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

$gxx = Get-Command g++ -ErrorAction Stop
$common = @(
    '-std=c++17', '-O2', '-Wall', '-Wextra', '-Wpedantic',
    '-static', '-static-libgcc', '-static-libstdc++',
    '-I', 'src'
)

Write-Host "Compiler: $($gxx.Source)"
Write-Host 'Building tests...'
& $gxx.Source @common tests/tests.cpp src/rift_core.cpp -o bin/rift_tests.exe
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host 'Building bot...'
& $gxx.Source @common tests/bot.cpp src/rift_core.cpp -o bin/rift_bot.exe
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host 'Running tests...'
& .\bin\rift_tests.exe
$testExit = $LASTEXITCODE
if ($testExit -ne 0) { exit $testExit }

Write-Host 'Running scripted playthrough...'
& .\bin\rift_bot.exe
exit $LASTEXITCODE
