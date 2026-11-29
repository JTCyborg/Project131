param(
    [string]$Sjasmplus = "C:\Temp\trdos\131\tools\sjasmplus.exe"
)
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$Asm = Join-Path $Root "tools\z80\ZXBUS_XFER.asm"
$Out = Join-Path $Root "ZXBUS_XFER.TRD"
$List = Join-Path $Root "ZXBUS_XFER.lst"
$Symbols = Join-Path $Root "ZXBUS_XFER.map"

if (-not (Test-Path $Sjasmplus)) { throw "SjASMPlus not found: $Sjasmplus" }
if (-not (Test-Path $Asm)) { throw "Assembly source not found: $Asm" }

Push-Location $Root
try {
    Remove-Item $Out, $List, $Symbols -Force -ErrorAction SilentlyContinue

    # As in Project137: EMPTYTRD + SAVETRD are handled by SjASMPlus itself.
    & $Sjasmplus "--dirbol" "--lst=$List" "--sym=$Symbols" $Asm
    if ($LASTEXITCODE -ne 0) { throw "SjASMPlus failed: exit code $LASTEXITCODE" }
    if (-not (Test-Path $Out)) { throw "SjASMPlus did not create $Out" }

    Write-Host ""
    Write-Host "[SUCCESS] Project137-style TR-DOS image created."
    Write-Host "[OUTPUT]  $Out"
    Write-Host "[FILES]   boot.B (BASIC autostart), ZXBUS_XF.C (code at 8000h)"
    Write-Host "[LIST]    $List"
    Write-Host "[SYMBOLS] $Symbols"
}
finally {
    Pop-Location
}
