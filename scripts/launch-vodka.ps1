# SPDX-License-Identifier: GPL-3.0-or-later
param([switch]$Check, [switch]$Fresh)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
$configFile = Join-Path $env:APPDATA 'app.skuza.vodka\launcher-config.json'
if (!(Test-Path -LiteralPath $configFile -PathType Leaf)) {
    throw 'Run the VODKA 0.6.0 launcher, set your game folder and start Story Mode once first.'
}
$config = Get-Content -LiteralPath $configFile -Raw -Encoding UTF8 | ConvertFrom-Json
$paths = $config.paths
$launch = $config.launch
$game = $paths.gameDir
$consoleMode = $launch.console
if ($consoleMode -notin 'series-s','series-x') { throw 'Select Series S or Series X in VODKA.' }
if (!$game -or !$paths.cacheDir -or !$paths.dataDir) { throw 'Check Game & Paths in VODKA.' }
$title = Join-Path $game 'game_scarlett_master.exe'
$runtime = Join-Path $PSScriptRoot 'runtime'
$profile = Join-Path $PSScriptRoot 'data'
$saveDir = Join-Path $profile '7952987A'
$original = Join-Path $paths.dataDir '7952987A'
$bin = Join-Path $root 'vodka-duo.exe'
foreach ($file in @($bin, $title, "$root\vodka.exe", "$root\D3D12\D3D12Core.dll",
    "$runtime\shvi\shvi_core.dll", "$runtime\shvi\plugins\GTA_VI_DUO.asi",
    "$runtime\shvi\natives\1794606036.json")) {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing $file. Extract the Windows ZIP beside vodka.exe." }
}
if (!(Test-Path -LiteralPath "$root\shader-replace" -PathType Container)) { throw 'Missing VODKA shader-replace folder.' }
if ([IO.Path]::GetFullPath($original) -eq [IO.Path]::GetFullPath($saveDir)) { throw 'Use a different data directory in the normal VODKA launcher.' }
if ($runtime.StartsWith([IO.Path]::GetFullPath($game).TrimEnd('\') + '\', [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Keep the VODKA installation outside the game folder for ScriptHook VI.'
}
$reader = [IO.BinaryReader]::new([IO.File]::OpenRead($title))
try {
    $reader.BaseStream.Position = 60
    $reader.BaseStream.Position = $reader.ReadUInt32() + 8
    if ($reader.ReadUInt32() -ne 1794606036) { throw 'Unsupported game version. Expected Xbox Series 1.0.2.1.' }
} finally { $reader.Dispose() }

$env:LARP_GAME_DIR = $game
$env:LARP_CACHE_DIR = $paths.cacheDir
$env:LARP_DATA_DIR = $profile
$env:LARP_SHADER_REPLACE = "$root\shader-replace"
$env:LARP_DLSS_PATH = "$root\dlss"
$env:LARP_FSR_PATH = "$root\fsr"
$env:LARP_XESS_PATH = "$root\xess"
$env:LARP_STREAMLINE_DIR = "$root\streamline"
$env:LARP_MFG_UNLOCKER = $null
if ($launch.useMfgUnlocker -and (Test-Path -LiteralPath "$root\mfg\MFGUnlocker.dll")) {
    $env:LARP_MFG_UNLOCKER = "$root\mfg\MFGUnlocker.dll"
}
$env:LARP_RESOLUTION = $null
if ($launch.resolution -match '^\d+x\d+$') { $env:LARP_RESOLUTION = $launch.resolution }
$env:LARP_RT = 'hardware'
if ($launch.subrenderWorkers) { $env:LARP_SUBRENDER_WORKERS = [string]$launch.subrenderWorkers }
$env:LARP_LAZY_PIPELINES = [string][int][bool]$launch.lazyPipelines
$env:LARP_PERF_OVERLAY = [string][int][bool]$launch.perfOverlay
$env:LARP_ULTRAWIDE = [string][int][bool]$launch.ultrawide
if ($launch.vsync) { $env:LARP_VSYNC = '1' }
if ($launch.allowTearing -eq $false) { $env:LARP_NO_TEARING = '1' }
if ($launch.asyncCompute -eq $false) { $env:LARP_ASYNC_COMPUTE = '0' }
if ($launch.dsTriggerStrength) { $env:LARP_DS_TRIGGER_STRENGTH = $launch.dsTriggerStrength }
if ($launch.dsTriggers -eq $false) { $env:LARP_DS_TRIGGERS = '0' }
if ($launch.dsHaptics -eq $false) { $env:LARP_DS_HAPTICS = '0' }
$env:LARP_NO_MODS = '1'
$env:LARP_LOG = 'info'
$env:NO_COLOR = '1'
$env:VICTORY_SCRIPTHOOK = '1'
$env:VICTORY_SCRIPTHOOK_DIR = $runtime
$env:LARP_MNK_BINDINGS = "$PSScriptRoot\bindings.ini"
$arguments = @('run', ('"' + $title + '"'), '--execute', '--console', $consoleMode)
if ($launch.streamBudget) { $arguments += @('--stream-budget', [string][int]$launch.streamBudget) }
if ($launch.cardBudget) { $arguments += @('--card-budget', [string][int]$launch.cardBudget) }
$arguments += '--'
if ($launch.skipIntro) { $arguments += '-skipToIIS' }
if ($Check) {
    Write-Host "DUO files OK. $consoleMode $env:LARP_RESOLUTION / game 1.0.2.1"
    exit 0
}
if (Get-Process -Name vodka,vodka-coop,vodka-duo -ErrorAction SilentlyContinue) { throw 'Close the running game before starting co-op.' }
$logs = Join-Path $PSScriptRoot 'logs'
New-Item -ItemType Directory -Force -Path $logs | Out-Null
if (!(Test-Path -LiteralPath $saveDir)) {
    $staging = Join-Path $profile ('first-run-' + [guid]::NewGuid())
    New-Item -ItemType Directory -Path $staging -Force | Out-Null
    $items = @('settings.ini')
    if (!$Fresh) { $items += 'saves','storage' }
    foreach ($name in $items) {
        $source = Join-Path $original $name
        if (Test-Path -LiteralPath $source) { Copy-Item -LiteralPath $source -Destination $staging -Recurse }
    }
    [IO.Directory]::Move($staging, $saveDir)
}
if (!(Test-Path -LiteralPath $env:LARP_MNK_BINDINGS)) {
    $bindings = $paths.bindings
    if (!$bindings) { $bindings = Join-Path $game 'bindings.ini' }
    if (Test-Path -LiteralPath $bindings -PathType Leaf) { Copy-Item -LiteralPath $bindings -Destination $env:LARP_MNK_BINDINGS }
}
Write-Host 'VODKA 0.6.0 + GTA VI DUO | Story Mode | F8 or RB + Left'
$process = Start-Process -FilePath $bin -ArgumentList $arguments -WorkingDirectory $root -NoNewWindow -Wait -PassThru -RedirectStandardOutput "$logs\vodka.log" -RedirectStandardError "$logs\vodka.err.log"
if ($process.ExitCode -ne 0) { Write-Host 'Check duo\logs\vodka.err.log and duo\runtime\shvi\shvi.log.' }
exit $process.ExitCode
