# AlgoQuest build script for PowerShell.  Usage:   .\build.ps1
Set-Location -Path $PSScriptRoot
$bin = "C:\msys64\ucrt64\bin"

if (-not (Test-Path "$bin\gcc.exe")) {
    Write-Host "gcc not found. In the MSYS2 UCRT64 terminal run:" -ForegroundColor Red
    Write-Host "  pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-raylib"
    exit 1
}

$env:Path = "$bin;" + $env:Path
Get-Process AlgoQuest -ErrorAction SilentlyContinue | Stop-Process -Force

$src = @("main.c") + (Get-ChildItem graphics\*.c, structures\*.c).FullName
gcc -g -std=c11 -Wall -Wextra -O1 @src -o AlgoQuest.exe -lraylib -lopengl32 -lgdi32 -lwinmm

if ($LASTEXITCODE -eq 0) {
    Write-Host "Build OK - starting AlgoQuest..." -ForegroundColor Green
    .\AlgoQuest.exe
} else {
    Write-Host "Build FAILED - see the errors above." -ForegroundColor Red
}
