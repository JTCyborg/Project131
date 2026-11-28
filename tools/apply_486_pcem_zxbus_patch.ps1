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

$deviceSource = Join-Path $source "src/devices/project131_zxbus.c"
$deviceCmake = Join-Path $source "src/devices/devices.cmake"
$modelSource = Join-Path $source "src/models/model.c"
$configXrc = Join-Path $source "src/wx-ui/wx-config.xrc"
$configUi = Join-Path $source "src/wx-ui/wx-config.cc"
foreach ($path in @($deviceCmake, $modelSource, $configXrc, $configUi)) {
    if (-not (Test-Path $path)) { throw "Unexpected PCem source layout ($path); refusing to patch." }
}

$cmakeText = [System.IO.File]::ReadAllText($deviceCmake)
$modelText = [System.IO.File]::ReadAllText($modelSource)
$xrcText = [System.IO.File]::ReadAllText($configXrc)
$uiText = [System.IO.File]::ReadAllText($configUi)

# Upgrade an already-patched older wrench control in-place; do not leave stale UI in the PCem submodule.
$xrcText = $xrcText.Replace('<object class="wxBitmapButton" name="IDC_CONFIGUREP131ZXBUS">', '<object class="wxButton" name="IDC_CONFIGUREP131ZXBUS">')
$xrcText = [regex]::Replace($xrcText, '(?s)<object class="wxButton" name="IDC_CONFIGUREP131ZXBUS">.*?</object>', '<object class="wxButton" name="IDC_CONFIGUREP131ZXBUS"><label>Configure...</label><tooltip>Configure Project131 ZXBus bridge</tooltip></object>')
$uiText = $uiText.Replace('Ctrl<wxWindow>("IDC_CONFIGUREP131ZXBUS")', 'Ctrl<wxButton>("IDC_CONFIGUREP131ZXBUS")')

$adapterCmakeApplied = $cmakeText.Contains("devices/project131_zxbus.c")
$adapterModelApplied = $modelText.Contains("device_add(&project131_zxbus_device);")
$adapterSourceExists = Test-Path $deviceSource
$uiXrcApplied = $xrcText.Contains("IDC_CONFIGUREP131ZXBUS")
$uiCodeApplied = $uiText.Contains("IDC_CONFIGUREP131ZXBUS")

if ($adapterCmakeApplied -and $adapterModelApplied -and $adapterSourceExists -and $uiXrcApplied -and $uiCodeApplied -and $xrcText.Contains("Project131 ZXBus bridge:") -and $xrcText.Contains("<label>Configure...</label>") -and $uiText.Contains("Ctrl<wxButton>(\"IDC_CONFIGUREP131ZXBUS\")")) {
    Write-Host "[486/PCem] Project131 ZXBus adapter and Configuration UI already applied"
    exit 0
}

if (($adapterCmakeApplied -or $adapterModelApplied) -and
    -not ($adapterCmakeApplied -and $adapterModelApplied -and $adapterSourceExists)) {
    throw "Partial Project131 ISA adapter patch detected; inspect the submodule before rebuilding."
}
if (($uiXrcApplied -or $uiCodeApplied) -and -not ($uiXrcApplied -and $uiCodeApplied -and $xrcText.Contains("Project131 ZXBus bridge:") -and $uiText.Contains("DeviceConfigDialog::Open(this, &project131_zxbus_device)"))) {
    throw "Partial Project131 Configuration UI patch detected; inspect the submodule before rebuilding."
}

$cmakeAnchor = "        devices/ps2_nvr.c"
$modelAnchor = "        device_add(&sis496_device);"
$xrcAnchor = @'
											<object class="sizeritem">
												<option>0</option>
												<flag>wxALL</flag>
												<border>5</border>
												<object class="wxBitmapButton" name="IDC_CONFIGURELPT1">
													<bitmap>icons/16x16/setting_tools.png</bitmap>
													<default>0</default>
												</object>
											</object>
'@
$uiAnchor = @'
        btn_lpt1_cfg->Bind(wxEVT_BUTTON, [this](wxCommandEvent &) {
                DeviceConfigDialog::Open(this, (device_t *)lpt_get_device(SelectedIndex(cb_lpt1)));
        });
'@
if (-not $adapterCmakeApplied -and ([regex]::Matches($cmakeText, [regex]::Escape($cmakeAnchor))).Count -ne 1) { throw "PCem devices.cmake anchor changed; refusing to patch." }
if (-not $adapterModelApplied -and ([regex]::Matches($modelText, [regex]::Escape($modelAnchor))).Count -ne 1) { throw "PCem model.c SiS 496 anchor changed; refusing to patch." }
if (-not $uiXrcApplied -and -not $xrcText.Contains($xrcAnchor)) { throw "PCem Port Devices XRC anchor changed; refusing to patch." }
if (-not $uiCodeApplied -and -not $uiText.Contains($uiAnchor)) { throw "PCem Port Devices event anchor changed; refusing to patch." }

$adapterSource = Join-Path $PSScriptRoot "pcem-patches/project131_zxbus.c"
if (-not (Test-Path $adapterSource)) { throw "Missing Project131 PCem adapter source." }
Copy-Item -Force $adapterSource $deviceSource

$xrcRow = $xrcAnchor + @'
											<object class="sizeritem">
												<option>0</option>
												<flag>wxALL | wxALIGN_CENTER_VERTICAL</flag>
												<border>5</border>
												<object class="wxStaticText">
													<size>150,-1</size>
													<label>Project131 ZXBus bridge:</label>
													<wrap>-1</wrap>
												</object>
											</object>
											<object class="sizeritem">
												<option>1</option>
												<flag>wxEXPAND</flag>
												<border>5</border>
												<object class="wxStaticText">
													<label>Configure bridge and enable/disable it</label>
													<wrap>-1</wrap>
												</object>
											</object>
											<object class="sizeritem">
												<option>0</option>
												<flag>wxALL</flag>
												<border>5</border>
												<object class="wxButton" name="IDC_CONFIGUREP131ZXBUS">
													<label>Configure...</label>
													<tooltip>Configure Project131 ZXBus bridge</tooltip>
												</object>
											</object>
'@
if (-not $uiXrcApplied) { $xrcText = $xrcText.Replace($xrcAnchor, $xrcRow) }
$uiInsert = $uiAnchor + @'

        Ctrl<wxButton>("IDC_CONFIGUREP131ZXBUS")->Bind(wxEVT_BUTTON, [this](wxCommandEvent &) {
                DeviceConfigDialog::Open(this, &project131_zxbus_device);
        });
'@
if (-not $uiCodeApplied) {
    $uiText = $uiText.Replace($uiAnchor, $uiInsert)
    $uiText = $uiText.Replace('#include "vid_voodoo.h"', "#include `"vid_voodoo.h`"`r`nextern device_t project131_zxbus_device;")
}

if (-not $adapterCmakeApplied) {
    $cmakeText = $cmakeText.Replace($cmakeAnchor, $cmakeAnchor + "`r`n        devices/project131_zxbus.c")
}
if (-not $adapterModelApplied) {
    $modelText = $modelText.Replace($modelAnchor, $modelAnchor + "`r`n        device_add(&project131_zxbus_device);")
    $modelText = $modelText.Replace("#include <pcem/devices.h>", "#include <pcem/devices.h>`r`n`r`nextern device_t project131_zxbus_device;")
}

[System.IO.File]::WriteAllText($deviceCmake, $cmakeText, [System.Text.UTF8Encoding]::new($false))
[System.IO.File]::WriteAllText($modelSource, $modelText, [System.Text.UTF8Encoding]::new($false))
[System.IO.File]::WriteAllText($configXrc, $xrcText, [System.Text.UTF8Encoding]::new($false))
[System.IO.File]::WriteAllText($configUi, $uiText, [System.Text.UTF8Encoding]::new($false))
if (-not $xrcText.Contains("IDC_CONFIGUREP131ZXBUS") -or -not $xrcText.Contains("Project131 ZXBus bridge:") -or -not $uiText.Contains("DeviceConfigDialog::Open(this, &project131_zxbus_device)")) { throw "Project131 Configuration UI post-check failed; refusing to continue." }
[xml]$validatedXrc = $xrcText
Write-Host "[486/PCem] Applied Project131 ZXBus ISA adapter and visible Port Devices configuration button"
