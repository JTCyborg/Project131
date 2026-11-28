[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$ExePath,
    [string]$ToolchainBin
)

$ErrorActionPreference = "Stop"

$exe = (Resolve-Path $ExePath).Path
$exeDirectory = Split-Path $exe -Parent
$windowsDirectory = if ($env:WINDIR) { $env:WINDIR } else { "C:\Windows" }

if (-not $ToolchainBin) {
    $gcc = Get-Command gcc.exe -ErrorAction SilentlyContinue
    if ($gcc -and $gcc.Source) {
        $ToolchainBin = Split-Path $gcc.Source -Parent
    } else {
        $candidates = @(
            "C:\msys64\ucrt64\bin",
            "C:\msys64\mingw64\bin",
            "C:\msys64\clang64\bin",
            "C:\mingw64\bin"
        )
        $ToolchainBin = $candidates | Where-Object { Test-Path (Join-Path $_ "objdump.exe") } | Select-Object -First 1
    }
}
if (-not $ToolchainBin -or -not (Test-Path (Join-Path $ToolchainBin "objdump.exe"))) {
    throw "Cannot find MinGW objdump.exe. Runtime DLL deployment cannot be verified."
}

$objdump = Join-Path $ToolchainBin "objdump.exe"
$queue = [System.Collections.Generic.Queue[string]]::new()
$queued = @{}
$copied = @{}
$queue.Enqueue($exe)
$queued[$exe] = $true

# MSYS2 may provide SDL2.dll as the sdl2-compat wrapper. That wrapper loads
# SDL3.dll dynamically with LoadLibrary, so PE import-table traversal alone
# cannot discover it. Detect the wrapper and stage SDL3 explicitly.
$sdl2Source = Join-Path $ToolchainBin "SDL2.dll"
if (Test-Path $sdl2Source -PathType Leaf) {
    $sdl2Bytes = [System.IO.File]::ReadAllBytes($sdl2Source)
    $sdl2Text = [System.Text.Encoding]::ASCII.GetString($sdl2Bytes)
    if ($sdl2Text.Contains("SDL3.dll")) {
        $sdl3Source = Join-Path $ToolchainBin "SDL3.dll"
        if (-not (Test-Path $sdl3Source -PathType Leaf)) {
            throw "SDL2.dll is the sdl2-compat wrapper and requires SDL3.dll, but SDL3.dll was not found in '$ToolchainBin'. Install the matching MSYS2 SDL3 runtime package (mingw-w64-ucrt-x86_64-SDL3), then rebuild."
        }

        $sdl3Destination = Join-Path $exeDirectory "SDL3.dll"
        Copy-Item -LiteralPath $sdl3Source -Destination $sdl3Destination -Force
        $copied["SDL3.dll"] = $sdl3Destination
        $queue.Enqueue($sdl3Destination)
        $queued[$sdl3Destination] = $true
        Write-Host "[486/PCem] SDL2 compatibility wrapper detected; bundled SDL3.dll"
    }
}

Write-Host "[486/PCem] Collecting runtime DLL dependencies..."

while ($queue.Count -gt 0) {
    $binary = $queue.Dequeue()
    $imports = & $objdump -p $binary 2>$null
    if ($LASTEXITCODE -ne 0) {
        throw "objdump could not inspect PE binary: $binary"
    }

    foreach ($line in $imports) {
        if ($line -match '^\s*DLL Name:\s*(.+?)\s*$') {
            $dllName = $Matches[1].Trim()
            if ($dllName -match '^(?i:api-ms-win-|ext-ms-win-)') {
                continue
            }

            $sourceDll = Join-Path $ToolchainBin $dllName
            if (-not (Test-Path $sourceDll -PathType Leaf)) {
                $systemDll = Join-Path (Join-Path $windowsDirectory "System32") $dllName
                if (Test-Path $systemDll -PathType Leaf) {
                    continue
                }
                throw "Unresolved non-system runtime dependency '$dllName' imported by '$binary'. Expected it in '$ToolchainBin'."
            }

            $destinationDll = Join-Path $exeDirectory $dllName
            if (-not $copied.ContainsKey($dllName)) {
                Copy-Item -LiteralPath $sourceDll -Destination $destinationDll -Force
                $copied[$dllName] = $destinationDll
                Write-Host "[486/PCem] Bundled runtime: $dllName"
            }

            if (-not $queued.ContainsKey($destinationDll)) {
                $queue.Enqueue($destinationDll)
                $queued[$destinationDll] = $true
            }
        }
    }
}

Write-Host "[486/PCem] Runtime DLL deployment complete: $($copied.Count) DLL(s) beside pcem.exe."
