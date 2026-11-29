param(
    [string]$Sjasmplus = "C:\Temp\trdos\131\tools\sjasmplus.exe"
)
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$Asm = Join-Path $Root "tools\z80\ZXBUS_XFER.asm"
$Bin = Join-Path $Root "tools\z80\ZXBUS_XFER.bin"
$Packer = Join-Path $Root "tools\z80\make_scl.py"
$Out = Join-Path $Root "ZXBUS_XFER.SCL"

if (-not (Test-Path $Sjasmplus)) { throw "SjASMPlus not found: $Sjasmplus" }
if (-not (Test-Path $Asm)) { throw "Assembly source not found: $Asm" }
if (-not (Get-Command python -ErrorAction SilentlyContinue)) {
    throw "Python 3 is required to pack the SCL image."
}

Push-Location $Root
try {
    & $Sjasmplus "--raw=$Bin" $Asm
    if ($LASTEXITCODE -ne 0) { throw "SjASMPlus failed: exit code $LASTEXITCODE" }
    if (-not (Test-Path $Bin)) { throw "SjASMPlus did not create $Bin" }

    & python $Packer $Bin $Out
    if ($LASTEXITCODE -ne 0) { throw "SCL packer failed: exit code $LASTEXITCODE" }
    Write-Host "[OK] Created $Out"
}
finally {
    Pop-Location
}
