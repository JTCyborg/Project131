[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$PcemSource)

$ErrorActionPreference = "Stop"
$expectedCommit = "b3d6ab4cd5016e459832a066e1bea5dd78605715"
$source = (Resolve-Path $PcemSource).Path
$actualCommit = (& git -C $source rev-parse HEAD).Trim()
if ($LASTEXITCODE -ne 0) { throw "Cannot read PCem submodule revision." }
$integratedCommit = "21fe08246b127ff1ff3693c251a06357a9be9d8a"
if ($actualCommit -ne $expectedCommit -and $actualCommit -ne $integratedCommit) {
    throw "Unsupported PCem revision $actualCommit. Expected clean base $expectedCommit or Project131 integration $integratedCommit; refusing to patch."
}

$deviceSource = Join-Path $source "src/devices/project131_zxbus.c"
$deviceCmake = Join-Path $source "src/devices/devices.cmake"
$modelSource = Join-Path $source "src/models/model.c"
$configXrc = Join-Path $source "src/wx-ui/wx-config.xrc"
$configUi = Join-Path $source "src/wx-ui/wx-config.cc"
$emuSource = Join-Path $source "src/sdl2/sdl2-emu.c"
$runtimeDir = Join-Path $source "src/devices/project131"
foreach ($path in @($deviceCmake, $modelSource, $configXrc, $configUi, $emuSource)) {
    if (-not (Test-Path $path)) { throw "Unexpected PCem source layout ($path); refusing to patch." }
}

$cmakeText = [System.IO.File]::ReadAllText($deviceCmake)
$modelText = [System.IO.File]::ReadAllText($modelSource)
$xrcText = [System.IO.File]::ReadAllText($configXrc)
$uiText = [System.IO.File]::ReadAllText($configUi)
$emuText = [System.IO.File]::ReadAllText($emuSource)

# Upgrade an already-patched older wrench control in-place; do not leave stale UI in the PCem submodule.
$xrcText = $xrcText.Replace('<object class="wxBitmapButton" name="IDC_CONFIGUREP131ZXBUS">', '<object class="wxButton" name="IDC_CONFIGUREP131ZXBUS">')
$xrcText = [regex]::Replace($xrcText, '(?s)<object class="wxButton" name="IDC_CONFIGUREP131ZXBUS">.*?</object>', '<object class="wxButton" name="IDC_CONFIGUREP131ZXBUS"><label>Configure...</label><tooltip>Configure Project131 ZXBus bridge</tooltip></object>')
$uiText = $uiText.Replace('Ctrl<wxWindow>("IDC_CONFIGUREP131ZXBUS")', 'Ctrl<wxButton>("IDC_CONFIGUREP131ZXBUS")')

$adapterCmakeApplied = $cmakeText.Contains("devices/project131_zxbus.c")
$adapterModelApplied = $modelText.Contains("device_add(&project131_zxbus_device);")
$adapterSourceExists = Test-Path $deviceSource
$uiXrcApplied = $xrcText.Contains("IDC_CONFIGUREP131ZXBUS")
$uiCodeApplied = $uiText.Contains("IDC_CONFIGUREP131ZXBUS")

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

$ipcHeaderPresent = $emuText.Contains('#include "../devices/project131_ipc.h"')
$ipcRuntimeHeaderPresent = $emuText.Contains('#include "../devices/project131_bridge_runtime.h"')
$ipcInfo = $emuText.Contains("static int p131_get_machine_info(")
$ipcService = $emuText.Contains("p131_ipc_service();")
$ipcStartLegacy = $emuText.Contains("p131_ipc_start(p131_get_machine_info)")
$ipcStart = $emuText.Contains("p131_ipc_start(p131_get_machine_info, p131_bridge_command)")
$ipcStop = $emuText.Contains("p131_ipc_stop();")
$ipcLegacyFlags = @($ipcHeaderPresent, $ipcInfo, $ipcService, ($ipcStartLegacy -or $ipcStart), $ipcStop)
if (($ipcLegacyFlags | Where-Object { $_ }).Count -ne 0 -and ($ipcLegacyFlags | Where-Object { -not $_ }).Count -ne 0) {
    throw "Partial Project131 IPC hook detected in sdl2-emu.c; refusing to patch."
}
$ipcLegacyComplete = ($ipcLegacyFlags | Where-Object { -not $_ }).Count -eq 0
$ipcBridgeCallbackPresent = $emuText.Contains("static int p131_bridge_command(")
$ipcBridgeComplete = $ipcLegacyComplete -and $ipcRuntimeHeaderPresent -and $ipcBridgeCallbackPresent -and $ipcStart

$adapterSource = Join-Path $PSScriptRoot "pcem-patches/project131_zxbus.c"
$runtimeHeader = Join-Path $PSScriptRoot "pcem-patches/project131_bridge_runtime.h"
$runtimeImplementation = Join-Path $PSScriptRoot "pcem-patches/project131_bridge_runtime.cpp"
$ipcHeader = Join-Path $PSScriptRoot "pcem-patches/project131_ipc.h"
$ipcImplementation = Join-Path $PSScriptRoot "pcem-patches/project131_ipc.cpp"
$repoRoot = Split-Path -Parent $PSScriptRoot
$portableSources = @(
    @{ Source = (Join-Path $repoRoot "i486/bridge_memory.h"); Name = "bridge_memory.h" },
    @{ Source = (Join-Path $repoRoot "i486/bridge_memory.cpp"); Name = "bridge_memory.cpp" },
    @{ Source = (Join-Path $repoRoot "i486/zxbus.h"); Name = "zxbus.h" },
    @{ Source = (Join-Path $repoRoot "i486/zxbus.cpp"); Name = "zxbus.cpp" },
    @{ Source = (Join-Path $repoRoot "i486/isa_bridge_device.h"); Name = "isa_bridge_device.h" },
    @{ Source = (Join-Path $repoRoot "i486/isa_bridge_device.cpp"); Name = "isa_bridge_device.cpp" },
    @{ Source = (Join-Path $repoRoot "i486/bridge_session.h"); Name = "bridge_session.h" },
    @{ Source = (Join-Path $repoRoot "i486/bridge_session.cpp"); Name = "bridge_session.cpp" }
)
foreach ($path in @($adapterSource, $runtimeHeader, $runtimeImplementation, $ipcHeader, $ipcImplementation) + @($portableSources | ForEach-Object { $_.Source })) {
    if (-not (Test-Path $path)) { throw "Missing Project131 runtime source: $path" }
}
New-Item -ItemType Directory -Force $runtimeDir | Out-Null
Copy-Item -Force $adapterSource $deviceSource
Copy-Item -Force $runtimeHeader (Join-Path $source "src/devices/project131_bridge_runtime.h")
Copy-Item -Force $runtimeImplementation (Join-Path $source "src/devices/project131_bridge_runtime.cpp")
Copy-Item -Force $ipcHeader (Join-Path $source "src/devices/project131_ipc.h")
Copy-Item -Force $ipcImplementation (Join-Path $source "src/devices/project131_ipc.cpp")
foreach ($item in $portableSources) {
    Copy-Item -Force $item.Source (Join-Path $runtimeDir $item.Name)
    if ($item.Name -like "*.h") {
        Copy-Item -Force $item.Source (Join-Path $source ("src/devices/" + $item.Name))
    }
}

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
$runtimeCmakeSources = @(
    "devices/project131/bridge_memory.cpp",
    "devices/project131/zxbus.cpp",
    "devices/project131/isa_bridge_device.cpp",
    "devices/project131/bridge_session.cpp",
    "devices/project131_bridge_runtime.cpp",
    "devices/project131_ipc.cpp"
)
foreach ($runtimeSource in $runtimeCmakeSources) {
    if (-not $cmakeText.Contains($runtimeSource)) {
        if (-not $cmakeText.Contains("devices/project131_zxbus.c")) {
            throw "Project131 adapter CMake entry is missing; refusing to add runtime sources."
        }
        $cmakeText = $cmakeText.Replace("        devices/project131_zxbus.c", "        devices/project131_zxbus.c`r`n        $runtimeSource")
    }
}
if (-not $adapterModelApplied) {
    $modelText = $modelText.Replace($modelAnchor, $modelAnchor + "`r`n        device_add(&project131_zxbus_device);")
    $modelText = $modelText.Replace("#include <pcem/devices.h>", "#include <pcem/devices.h>" + "`r`n`r`n" + "extern device_t project131_zxbus_device;")
}

if (-not $ipcLegacyComplete) {
    $emuText = $emuText.Replace('#include "sdl2-host.h"', '#include "sdl2-host.h"' + "`r`n#include `"../devices/project131_ipc.h`"`r`n#include `"../devices/project131_bridge_runtime.h`"")
    $infoCode = @'
extern int mem_size;

static int p131_get_machine_info(uint8_t *response, uint16_t *response_length) {
        uint32_t ram_bytes;
        uint16_t machine_id;

        if (!response || !response_length || !cpu_s)
                return 0x08;

        ram_bytes = (mem_size > 0) ? ((uint32_t)mem_size * 1024U) : 0;
        machine_id = (uint16_t)model_getromset();

        response[0] = (uint8_t)cpu_s->cpu_type;
        response[1] = (uint8_t)(CPUID & 0xff);
        response[2] = (uint8_t)ram_bytes;
        response[3] = (uint8_t)(ram_bytes >> 8);
        response[4] = (uint8_t)(ram_bytes >> 16);
        response[5] = (uint8_t)(ram_bytes >> 24);
        response[6] = (uint8_t)machine_id;
        response[7] = (uint8_t)(machine_id >> 8);
        *response_length = 8;
        return 0;
}

'@
    $infoCode += @'
static int p131_bridge_command(uint8_t opcode, const uint8_t *request,
                                 uint16_t request_length, uint8_t *response,
                                 uint16_t *response_length) {
        return p131_bridge_runtime_ipc_command(opcode, request, request_length,
                                                response, response_length);
}

'@
    $emuText = $emuText.Replace('int mainthread(void *param) {', $infoCode + 'int mainthread(void *param) {')
    $emuText = $emuText.Replace('        while (running) {', '        while (running) {' + "`r`n                p131_ipc_service();`r`n                p131_bridge_runtime_service();")
    $emuText = $emuText.Replace('        resetpchard();' + "`r`n        midi_init();", '        resetpchard();' + "`r`n        midi_init();" + "`r`n        if (!p131_ipc_start(p131_get_machine_info, p131_bridge_command))" + "`r`n                pclog(`"Project131 IPC: failed to start endpoint`\\n`");" + "`r`n        else" + "`r`n                pclog(`"Project131 IPC: named-pipe endpoint started`\\n`");")
    $emuText = $emuText.Replace('        SDL_UnlockMutex(mainMutex);' + "`r`n`r`n        SDL_DestroyCond(mainCond);", '        SDL_UnlockMutex(mainMutex);' + "`r`n`r`n        p131_ipc_stop();" + "`r`n`r`n        SDL_DestroyCond(mainCond);")
}
elseif (-not $ipcBridgeComplete) {
    if (-not $ipcRuntimeHeaderPresent) {
        $emuText = $emuText.Replace('#include "../devices/project131_ipc.h"', '#include "../devices/project131_ipc.h"' + "`r`n#include `"../devices/project131_bridge_runtime.h`"")
    }
    if (-not $ipcBridgeCallbackPresent) {
        $bridgeCallback = @'
static int p131_bridge_command(uint8_t opcode, const uint8_t *request,
                                 uint16_t request_length, uint8_t *response,
                                 uint16_t *response_length) {
        return p131_bridge_runtime_ipc_command(opcode, request, request_length,
                                                response, response_length);
}

'@
        $emuText = $emuText.Replace('int mainthread(void *param) {', $bridgeCallback + 'int mainthread(void *param) {')
    }
    if (-not $ipcStart) {
        $emuText = $emuText.Replace('p131_ipc_start(p131_get_machine_info)', 'p131_ipc_start(p131_get_machine_info, p131_bridge_command)')
    }
}

if ($emuText.Contains("p131_ipc_service();") -and -not $emuText.Contains("p131_bridge_runtime_service();")) {
    $emuText = $emuText.Replace("p131_ipc_service();", "p131_ipc_service();" + "`r`n                p131_bridge_runtime_service();")
}

[System.IO.File]::WriteAllText($deviceCmake, $cmakeText, [System.Text.UTF8Encoding]::new($false))
[System.IO.File]::WriteAllText($modelSource, $modelText, [System.Text.UTF8Encoding]::new($false))
[System.IO.File]::WriteAllText($configXrc, $xrcText, [System.Text.UTF8Encoding]::new($false))
[System.IO.File]::WriteAllText($configUi, $uiText, [System.Text.UTF8Encoding]::new($false))
[System.IO.File]::WriteAllText($emuSource, $emuText, [System.Text.UTF8Encoding]::new($false))
if (-not $xrcText.Contains("IDC_CONFIGUREP131ZXBUS") -or -not $xrcText.Contains("Project131 ZXBus bridge:") -or -not $uiText.Contains("DeviceConfigDialog::Open(this, &project131_zxbus_device)")) { throw "Project131 Configuration UI post-check failed; refusing to continue." }
foreach ($runtimeSource in $runtimeCmakeSources) {
    if (-not $cmakeText.Contains($runtimeSource)) { throw "Project131 runtime CMake post-check failed for $runtimeSource." }
}
[xml]$validatedXrc = $xrcText
if (-not $cmakeText.Contains("devices/project131_ipc.cpp") -or -not $emuText.Contains("p131_ipc_service();") -or -not $emuText.Contains("p131_bridge_runtime_service();") -or -not $emuText.Contains("p131_ipc_start(p131_get_machine_info, p131_bridge_command)") -or -not $emuText.Contains("p131_ipc_stop();")) { throw "Project131 IPC integration post-check failed." }
Write-Host "[486/PCem] Applied Project131 ISA adapter, portable bridge runtime, IPC endpoint and configuration UI"
