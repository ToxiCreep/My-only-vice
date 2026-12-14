# SPDX-License-Identifier: GPL-3.0-or-later
param([string]$Source = (Join-Path (Split-Path -Parent $PSScriptRoot) 'vodka'))
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $Source
$env:CARGO_ENCODED_RUSTFLAGS = @('-C','target-cpu=x86-64-v3',"--remap-path-prefix=$env:USERPROFILE=/build/user","--remap-path-prefix=$($env:USERPROFILE.Replace('\','/'))=/build/user","--remap-path-prefix=$PWD=/build/vodka") -join [char]31
$env:CARGO_PROFILE_RELEASE_LTO='fat'
$env:CARGO_PROFILE_RELEASE_CODEGEN_UNITS='1'
$env:CARGO_PROFILE_RELEASE_DEBUG='0'
$env:VODKA_BUILD_ID='0.6.0-coop.1'
cargo build --locked --release -p larp --target x86_64-pc-windows-msvc
exit $LASTEXITCODE
