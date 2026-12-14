# Local, read-only verification. Can run with Vodka closed or after launching a new build.
param([string]$Mods = $PSScriptRoot, [string]$Config = (Join-Path $env:APPDATA 'app.skuza.vodka\launcher-config.json'))
$ErrorActionPreference = 'Stop'
$manifest = Get-Content -LiteralPath (Join-Path $Mods 'duo-version.json') -Raw -Encoding UTF8 | ConvertFrom-Json
if ($manifest.protocol -ne 1) { throw 'Unknown DUO input protocol. Use the matching checker.' }
foreach ($entry in $manifest.files.PSObject.Properties) {
    $path = Join-Path $Mods $entry.Name
    if (!(Test-Path -LiteralPath $path -PathType Leaf)) { throw "Missing or disabled file: $($entry.Name)" }
    if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $entry.Value) {
        throw "Component mismatch: $($entry.Name). Install the matching DUO package."
    }
}
Write-Host "DUO $($manifest.version) / protocol $($manifest.protocol) / file checks passed."
if (!(Test-Path -LiteralPath $Config)) { Write-Warning 'Vodka launcher configuration not found.'; return }
$cfg = Get-Content -LiteralPath $Config -Raw -Encoding UTF8 | ConvertFrom-Json
if ($cfg.launch.disableNativeMods) {
    Write-Warning 'Native mods are disabled. Turn them on in Vodka > Mods before playing.'
}
if (!$cfg.paths.gameDir) {throw 'Choose the game directory in Vodka before running the check.'}
$title = Join-Path $cfg.paths.gameDir 'game_scarlett_master.exe'
if (!(Test-Path -LiteralPath $title -PathType Leaf)) {throw 'Game executable missing. Check the game folder in Vodka.'}
$reader = [IO.BinaryReader]::new([IO.File]::OpenRead($title))
try {
    $reader.BaseStream.Position = 60
    $reader.BaseStream.Position = $reader.ReadUInt32()
    if ($reader.ReadUInt32() -ne 0x4550) {throw 'Invalid game image.'}
    $reader.BaseStream.Position += 4
    if ($reader.ReadUInt32() -ne $manifest.gameTimestamp) {throw 'This game build requires a new ScriptHook VI profile.'}
} finally { $reader.Dispose() }
$exe = $cfg.paths.larpExe
if (!$exe) {$exe = $cfg.paths.vodkaExe}
if ($exe -and (Test-Path -LiteralPath $exe)) {
    $folder = Split-Path -Parent $exe
    $stock = Join-Path $folder 'mods'
    $local = (Resolve-Path -LiteralPath $Mods).Path.TrimEnd('\')
    if ($local -ne $stock -and $local -ne ([string]$cfg.paths.modsDir).TrimEnd('\')) {
        Write-Warning 'Choose this directory under Mods > Extra mods folder.'
    }
    if ($local -ne $stock -and (Test-Path -LiteralPath "$stock\ScriptHookVI.dll")) {
        Write-Warning 'Two ScriptHook VI copies detected. Enable only one.'
    }
    if ((Split-Path -Leaf $exe) -ine 'vodka.exe') {
        Write-Warning 'The current input adapter expects the official executable name vodka.exe.'
    }
    if ((Get-FileHash -LiteralPath $exe).Hash -ne $manifest.testedHostSha256) {
        Write-Warning 'New or untested Vodka executable. Check the startup log after trying Story Mode.'
    } else { Write-Host 'Vodka executable matches the tested build.' }
} else { Write-Warning 'Vodka executable not found. Check the launcher settings.' }
$log = Join-Path $Mods 'shvi\shvi.log'
if (!(Test-Path -LiteralPath $log)) { Write-Host 'No launch recorded in this folder yet.'; return }
Write-Host "Last recorded run $((Get-Item -LiteralPath $log).LastWriteTime)"
$lines = Get-Content -LiteralPath $log
$starts = @($lines | Select-String -SimpleMatch 'Loaded from a mods folder by')
if ($starts.Count) { $lines = $lines | Select-Object -Skip ($starts[-1].LineNumber - 1) }
foreach ($marker in @("GTA VI DUO $($manifest.version) loaded",'GTA_VI_DUO.asi: load returned 0','coop camera: scene camera, control heading and viewport hooks installed','DUO input protocol 1 ready','READY (device=')) {
    if ($lines | Select-String -SimpleMatch -Pattern $marker -Quiet) {Write-Host "OK  $marker"}
    else {Write-Warning "Not observed in last session: $marker"}
}
