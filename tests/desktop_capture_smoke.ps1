[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$ExecutablePath,
    [Parameter(Mandatory = $true)][string]$CaptureDirectory
)

$ErrorActionPreference = "Stop"
$resolvedExe = (Resolve-Path -LiteralPath $ExecutablePath -ErrorAction Stop).Path
New-Item -ItemType Directory -Force -Path $CaptureDirectory | Out-Null
$resolvedCapture = (Resolve-Path -LiteralPath $CaptureDirectory).Path

$workingDirectory = Split-Path -Parent $resolvedExe

Write-Host "Running native Rift Warden self-test..."
$selfTest = Start-Process -FilePath $resolvedExe -ArgumentList @("--self-test") -WorkingDirectory $workingDirectory -PassThru -Wait
if ($selfTest.ExitCode -ne 0) {
    throw "Rift Warden --self-test failed with process exit code $($selfTest.ExitCode)"
}

Write-Host "Capturing live renderer screens..."
$captureArgument = '"{0}"' -f $resolvedCapture
$captureProcess = Start-Process -FilePath $resolvedExe -ArgumentList @("--capture-all", $captureArgument) -WorkingDirectory $workingDirectory -PassThru -Wait
if ($captureProcess.ExitCode -ne 0) {
    throw "Rift Warden --capture-all failed with process exit code $($captureProcess.ExitCode)"
}

$expected = @(
    "01_main_menu.bmp",
    "02_last_hearth.bmp",
    "03_room_map.bmp",
    "04_combat_arena.bmp",
    "05_pause.bmp",
    "06_inventory.bmp",
    "07_room_clear.bmp",
    "08_campaign_ending.bmp"
)
$hashes = @{}
foreach ($name in $expected) {
    $path = Join-Path $resolvedCapture $name
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) {
        throw "Missing native capture: $name"
    }

    $bytes = [System.IO.File]::ReadAllBytes($path)
    if ($bytes.Length -le 54) {
        throw "Capture is truncated or empty: $name"
    }
    if ([System.Text.Encoding]::ASCII.GetString($bytes, 0, 2) -ne "BM") {
        throw "Capture is not a BMP file: $name"
    }

    $width = [BitConverter]::ToInt32($bytes, 18)
    $height = [Math]::Abs([BitConverter]::ToInt32($bytes, 22))
    $bitsPerPixel = [BitConverter]::ToUInt16($bytes, 28)
    if ($width -ne 1280 -or $height -ne 720 -or $bitsPerPixel -ne 32) {
        throw "Unexpected BMP format for $name ($width x $height, $bitsPerPixel bpp)"
    }

    $hash = (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
    if ($hashes.ContainsKey($hash)) {
        throw "Two screen captures are byte-identical: $name and $($hashes[$hash])"
    }
    $hashes[$hash] = $name
}

$manifestPath = Join-Path $resolvedCapture "capture_manifest.json"
if (-not (Test-Path -LiteralPath $manifestPath -PathType Leaf)) {
    throw "Missing capture_manifest.json"
}
$manifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
if (-not $manifest.build_sha) {
    throw "Capture manifest has no build_sha provenance"
}
if ($env:GITHUB_SHA -and $manifest.build_sha -ne $env:GITHUB_SHA) {
    throw "Capture manifest SHA '$($manifest.build_sha)' does not match GITHUB_SHA '$env:GITHUB_SHA'"
}
$manifestFiles = @($manifest.captures | ForEach-Object { $_.file })
foreach ($name in $expected) {
    if ($manifestFiles -notcontains $name) {
        throw "Capture manifest does not list $name"
    }
}

Write-Host "Verified $($expected.Count) unique 1280x720x32 native frames from build $($manifest.build_sha)."
