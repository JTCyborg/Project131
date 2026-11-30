param(
    [string]$Sjasmplus = "C:\Temp\trdos\131\tools\sjasmplus.exe"
)
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$Asm = Join-Path $Root "tools\z80\ZXBUS_LINKTEST.asm"
$Bin = Join-Path $Root "build\ZXBUS_LINKTEST.bin"
$Sna = Join-Path $Root "ZXBUS_LINKTEST.SNA"
$Maker = Join-Path $Root "tools\z80\make_sna.py"
if (-not (Test-Path $Sjasmplus)) { throw "SjASMPlus not found: $Sjasmplus" }
if (-not (Test-Path $Asm)) { throw "ATM assembly source not found: $Asm" }
if (-not (Test-Path $Maker)) { throw "SNA generator not found: $Maker" }
$Python = Get-Command python -ErrorAction SilentlyContinue
if (-not $Python) { throw "Python 3 was not found in PATH." }
$BuildDir = Split-Path -Parent $Bin
if (-not (Test-Path $BuildDir)) { New-Item -ItemType Directory -Path $BuildDir | Out-Null }
Remove-Item $Bin, $Sna -Force -ErrorAction SilentlyContinue
Push-Location $Root
try {
    & $Sjasmplus "--raw=$Bin" $Asm
    if ($LASTEXITCODE -ne 0) { throw "SjASMPlus failed: exit code $LASTEXITCODE" }
    if (-not (Test-Path $Bin)) { throw "SjASMPlus did not create $Bin" }
    & $Python.Source $Maker $Bin $Sna
    if ($LASTEXITCODE -ne 0) { throw "SNA generation failed: exit code $LASTEXITCODE" }
    if (-not (Test-Path $Sna)) { throw "SNA image was not created: $Sna" }
    Write-Host "[SUCCESS] ATM710 autostart snapshot created."
    Write-Host "[OUTPUT]  $Sna"
}
finally { Pop-Location }
