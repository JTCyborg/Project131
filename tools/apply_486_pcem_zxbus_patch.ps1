[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$PcemSource)

$ErrorActionPreference = "Stop"
$expectedCommit = "b3d6ab4cd5016e459832a066e1bea5dd78605715"
$source = (Resolve-Path $PcemSource).Path
$actualCommit = (& git -C $source rev-parse HEAD).Trim()
if ($LASTEXITCODE -ne 0) { throw "Cannot read PCem submodule revision." }
if ($actualCommit -ne $expectedCommit) {
    throw "Unsupported PCem revision $actualCommit. Expected $expectedCommit; refusing to patch."
}

$marker = "Project131 ZXBus ISA adapter"
$deviceSource = Join-Path $source "src/devices/project131_zxbus.c"
$deviceCmake = Join-Path $source "src/devices/devices.cmake"
$modelSource = Join-Path $source "src/models/model.c"

if (-not (Test-Path $deviceCmake) -or -not (Test-Path $modelSource)) {
    throw "Unexpected PCem source layout; refusing to patch."
}

$cmakeText = [System.IO.File]::ReadAllText($deviceCmake)
$modelText = [System.IO.File]::ReadAllText($modelSource)
if ($cmakeText.Contains("devices/project131_zxbus.c") -and
    $modelText.Contains("device_add(&project131_zxbus_device);") -and
    (Test-Path $deviceSource)) {
    Write-Host "[486/PCem] Project131 ZXBus adapter already applied"
    exit 0
}

if ($cmakeText.Contains("devices/project131_zxbus.c") -or
    $modelText.Contains("device_add(&project131_zxbus_device);")) {
    throw "Partial Project131 PCem patch detected; inspect the submodule before rebuilding."
}

$cmakeAnchor = "        devices/ps2_nvr.c"
$modelAnchor = "        device_add(&sis496_device);"
if (([regex]::Matches($cmakeText, [regex]::Escape($cmakeAnchor))).Count -ne 1) {
    throw "PCem devices.cmake anchor changed; refusing to patch."
}
if (([regex]::Matches($modelText, [regex]::Escape($modelAnchor))).Count -ne 1) {
    throw "PCem model.c SiS 496 anchor changed; refusing to patch."
}

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$adapterSource = Join-Path $PSScriptRoot "pcem-patches/project131_zxbus.c"
if (-not (Test-Path $adapterSource)) { throw "Missing Project131 PCem adapter source." }
Copy-Item -Force $adapterSource $deviceSource

$cmakeText = $cmakeText.Replace($cmakeAnchor, $cmakeAnchor + "`r`n        devices/project131_zxbus.c")
$modelText = $modelText.Replace($modelAnchor, $modelAnchor + "`r`n        device_add(&project131_zxbus_device);")
$modelText = $modelText.Replace("#include <pcem/devices.h>", "#include <pcem/devices.h>`r`n`r
extern device_t project131_zxbus_device;")

[System.IO.File]::WriteAllText($deviceCmake, $cmakeText, [System.Text.UTF8Encoding]::new($false))
[System.IO.File]::WriteAllText($modelSource, $modelText, [System.Text.UTF8Encoding]::new($false))
Write-Host "[486/PCem] Applied Project131 ZXBus ISA adapter to pinned PCem source"
