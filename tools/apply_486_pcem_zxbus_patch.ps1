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

if ($cmakeText.Contains("devices/project131_zxbus.c") -and
    $modelText.Contains("device_add(&project131_zxbus_device);") -and
    $xrcText.Contains("IDC_CONFIGUREP131ZXBUS") -and
    $uiText.Contains("IDC_CONFIGUREP131ZXBUS") -and
    (Test-Path $deviceSource)) {
    Write-Host "[486/PCem] Project131 ZXBus adapter and Configuration UI already applied"
    exit 0
}

if ($cmakeText.Contains("devices/project131_zxbus.c") -or
    $modelText.Contains("device_add(&project131_zxbus_device);") -or
    $xrcText.Contains("IDC_CONFIGUREP131ZXBUS") -or
    $uiText.Contains("IDC_CONFIGUREP131ZXBUS")) {
    throw "Partial Project131 PCem patch detected; inspect the submodule before rebuilding."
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
if (([regex]::Matches($cmakeText, [regex]::Escape($cmakeAnchor))).Count -ne 1) { throw "PCem devices.cmake anchor changed; refusing to patch." }
if (([regex]::Matches($modelText, [regex]::Escape($modelAnchor))).Count -ne 1) { throw "PCem model.c SiS 496 anchor changed; refusing to patch." }
if (-not $xrcText.Contains($xrcAnchor)) { throw "PCem Port Devices XRC anchor changed; refusing to patch." }
if (-not $uiText.Contains($uiAnchor)) { throw "PCem Port Devices event anchor changed; refusing to patch." }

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
												<object class="wxBitmapButton" name="IDC_CONFIGUREP131ZXBUS">
													<tooltip>Configure Project131 ZXBus bridge</tooltip>
													<bitmap>icons/16x16/setting_tools.png</bitmap>
													<default>0</default>
												</object>
											</object>
'@
$xrcText = $xrcText.Replace($xrcAnchor, $xrcRow)
$uiInsert = $uiAnchor + @'

        Ctrl<wxWindow>("IDC_CONFIGUREP131ZXBUS")->Bind(wxEVT_BUTTON, [this](wxCommandEvent &) {
                extern device_t project131_zxbus_device;
                DeviceConfigDialog::Open(this, &project131_zxbus_device);
        });
'@
$uiText = $uiText.Replace($uiAnchor, $uiInsert)
$uiText = $uiText.Replace('#include "vid_voodoo.h"', '#include "vid_voodoo.h"`r`nextern device_t project131_zxbus_device;')
$uiText = $uiText.Replace('                extern device_t project131_zxbus_device;`r`n', '')

$cmakeText = $cmakeText.Replace($cmakeAnchor, $cmakeAnchor + "`r`n        devices/project131_zxbus.c")
$modelText = $modelText.Replace($modelAnchor, $modelAnchor + "`r`n        device_add(&project131_zxbus_device);")
$modelText = $modelText.Replace("#include <pcem/devices.h>", "#include <pcem/devices.h>`r`n`r`nextern device_t project131_zxbus_device;")

[System.IO.File]::WriteAllText($deviceCmake, $cmakeText, [System.Text.UTF8Encoding]::new($false))
[System.IO.File]::WriteAllText($modelSource, $modelText, [System.Text.UTF8Encoding]::new($false))
[System.IO.File]::WriteAllText($configXrc, $xrcText, [System.Text.UTF8Encoding]::new($false))
[System.IO.File]::WriteAllText($configUi, $uiText, [System.Text.UTF8Encoding]::new($false))
Write-Host "[486/PCem] Applied Project131 ZXBus ISA adapter and Port Devices configuration UI"
