# VODKA 0.6.0 + GTA VI DUO

The release pairs a custom Windows x64 VODKA host with the upstream ScriptHook VI core and the modified DUO plugin derived from vyksav's v1.0.0. The VODKA changes integrate hosted startup, a shared controller exchange, exclusive player input, passenger requests and the F8 menu shortcut.

## Build from the release Source ZIP

Use a short path outside the game and installation directories. Install Git, Rust 1.98.1 MSVC x64, Visual Studio 2022 C++ tools and the Windows SDK including x64 DXC. From the extracted root in PowerShell run

```powershell
$env:DXC = 'C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x64\dxc.exe'
.\scripts\build-vodka.ps1
```

The source archive includes the patched host under `vodka/`, the lockfile and the Rust dependencies in `vendor/`. For offline compilation, append the following to `vodka/.cargo/config.toml` and set `CARGO_NET_OFFLINE=true` before building.

```toml
[source.crates-io]
replace-with = "release-vendor"
[source.release-vendor]
directory = "../vendor"
```

Copy `vodka/target/x86_64-pc-windows-msvc/release/vodka.exe` as `vodka-duo.exe` beside the installed VODKA executable. Use the Windows ZIP for the launch script, plugin and runtime layout. Keep VODKA's own D3D12, shader-replace and graphics runtimes.

For the plugin and core, use the pinned versions, CMake commands and historical binary hashes in [BUILD.md](BUILD.md). The release Source ZIP already includes the patched ScriptHook VI and MinHook trees in `source/`, plus ImGui, Zycore, Zydis and `probe/`. Set `$work` to the extracted root and run the CMake steps from that directory. The LARP build and LARP packaging steps are for the upstream release only. Rebuilt binaries may differ in timestamps, paths and toolchain metadata.

## Build from the Git repository

From the root of this repository, prepare an adjacent folder named `vodka` inside the checkout using

```powershell
git clone --branch v0.6.0 --depth 1 https://github.com/skuza-oss/vodka.git vodka
git -C vodka rev-parse HEAD
git -C vodka apply --check ../patches/vodka-v0.6.0-coop.patch
git -C vodka apply ../patches/vodka-v0.6.0-coop.patch
.\scripts\build-vodka.ps1
```

Expected VODKA base commit is `88d765f726927340520885a15d95ec960cc3e2ce`. The release Source ZIP preserves the shader translator's original line endings for cache compatibility. A different checkout may need to rebuild more shaders on first run.

For packaging use Python 3.11+ and clean directories. Run `cargo vendor --locked --versioned-dirs ../vendor` in the host source. Prepare the five C++ dependency folders under `source` using [the pinned source instructions](BUILD.md). Run `python scripts/package-vodka.py --vodka vodka --vendor vendor --dependencies source --out dist` from the repository root. Repeat with `--source` to make the matching source archive.

## DUO plugin and tests

Run from the extracted source root with the patched SDK in source/scripthook-vi.

```powershell
cmake -S probe -B duo-build -A x64 -DSHVI_SOURCE_DIR="$PWD/source/scripthook-vi"
cmake --build duo-build --config Release --parallel 3
ctest --test-dir duo-build -C Release --output-on-failure
```

Install only `duo-build/Release/GTA_VI_DUO.asi` in `duo/runtime/shvi/plugins`. The binary hashes in BUILD.md refer to the historical upstream version.
