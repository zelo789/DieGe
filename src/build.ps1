param([switch]$Test,[string]$Zig="zig")
$ErrorActionPreference='Stop'
$Zig = (Get-Command $Zig -CommandType Application -ErrorAction Stop).Source
$oldCache = $env:ZIG_GLOBAL_CACHE_DIR
Push-Location $PSScriptRoot
try {
    $env:ZIG_GLOBAL_CACHE_DIR=(Join-Path $PSScriptRoot '..\cache')
    & $Zig rc /fo ..\diege.res diege.rc
    if($LASTEXITCODE -ne 0) {throw 'Resource compilation failed'}
    $flags=@('-std=c++17','-Os','-fno-exceptions','-fno-rtti','-s','-Wall','-Wextra','-Wno-missing-field-initializers','-Wno-sign-compare','-Wno-unused-parameter')
    if ($Test) { $flags+=@('-DDIEGE_TEST','-o','..\Verify.exe') }
    else { $flags+=@('-Wl,--subsystem,windows','-o','..\DieGe.exe') }
    & $Zig c++ @flags main.cpp '..\diege.res' -lshell32 -lshlwapi -lgdi32 -luser32 -lole32 -luuid -lcomctl32 -lgdiplus -ldwmapi
    if($LASTEXITCODE -ne 0) { throw 'Build failed' }
} finally {
    $env:ZIG_GLOBAL_CACHE_DIR = $oldCache
    Pop-Location
}
