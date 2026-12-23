# PowerShell 7 on Windows x64
param([string]$Zig = 'zig')
$ErrorActionPreference = 'Stop'
$compiler = (Get-Command $Zig -CommandType Application -ErrorAction Stop).Source
$root = Split-Path -Parent $PSScriptRoot
$oldCache = $env:ZIG_GLOBAL_CACHE_DIR
Push-Location $root
try {
    $env:ZIG_GLOBAL_CACHE_DIR = Join-Path $root 'cache'
    $out = Join-Path $root 'build'
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    foreach ($suite in @('test_classify', 'test_layout')) {
        $binary = Join-Path $out "$suite.exe"
        & $compiler c++ -std=c++17 -Os -s -fno-exceptions -fno-rtti "$suite.cpp" -o $binary
        if ($LASTEXITCODE -ne 0) { throw "Failed to build $suite" }
        & $binary
        if ($LASTEXITCODE -ne 0) { throw "Failed $suite" }
    }
    & .\src\build.ps1 -Test -Zig $compiler
    $results = Join-Path $out 'test-output'
    New-Item -ItemType Directory -Path $results -Force | Out-Null
    Set-Location -LiteralPath $results
    & (Join-Path $root 'Verify.exe')
    if ($LASTEXITCODE -ne 0) { throw 'Desktop integration tests failed' }
    if (!(Test-Path -LiteralPath 'regions.png' -PathType Leaf)) { throw 'Missing preview' }
    Write-Host "Test output: $results"
} finally {
    $env:ZIG_GLOBAL_CACHE_DIR = $oldCache
    Pop-Location
}
