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
