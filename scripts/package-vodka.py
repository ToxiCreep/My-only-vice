"""Make the VODKA source or playable add-on archive from clean source trees."""
from pathlib import Path
import argparse
from hashlib import sha256
import runpy

root = Path(__file__).resolve().parents[1]
helpers = runpy.run_path(str(root / 'scripts/package-release.py'))
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--vodka', type=Path, required=True)
parser.add_argument('--vendor', type=Path, required=True)
parser.add_argument('--dependencies', type=Path, required=True)
parser.add_argument('--out', type=Path, required=True)
parser.add_argument('--source', action='store_true')
args = parser.parse_args()
host = args.vodka.resolve()
args.out.mkdir(exist_ok=True, parents=True)
name = 'GTA-VI-DUO-0.1.1-'
files = {}
generated = {}
docs = ['README.md','LICENSE','BUILD.md','BUILD-VODKA.md','THIRD_PARTY_NOTICES.md']
for doc in docs:
    files['duo/'+doc] = root/doc
for path in (root/'licenses').iterdir():
    if path.is_file():
        files['duo/licenses/'+path.name] = path
notices, index = helpers['rust_notices'](host.parent, host.name, args.vendor)
files.update({'duo/'+k:v for k,v in notices.items()})
generated['duo/licenses/rust/INDEX.md'] = index
files['duo/licenses/VODKA-README.md'] = host/'README.md'
files['duo/licenses/VODKA-LICENSE.txt'] = host/'LICENSE'
files['duo/runtime/shvi/natives/1794606036.json'] = root/'runtime/shvi/natives/1794606036.json'
files['duo/runtime/shvi/coop.ini'] = root/'runtime/shvi/coop.ini'
files['Play-DUO.cmd'] = root/'Play-DUO.cmd'
if args.source:
    for file in helpers['SOURCE_FILES'] + ('probe/duo_aim.inl','probe/duo_hud.inl','probe/duo_core.h','probe/duo_loader_test.cpp','probe/duo_aim_test.cpp'):
        files[file] = root/file
    for file in ['scripts/package-vodka.py','scripts/launch-vodka.ps1','scripts/build-vodka.ps1']:
        files[file] = root/file
    for path in (root/'patches').glob('*.patch'):
        generated['patches/'+path.name] = path.read_bytes().replace(b'\r\n', b'\n')
    for part in ['apps','crates','third-party','shaders','scripts','.cargo','launcher']:
        for path in helpers['source_entries'](host/part):
            files['vodka/'+path.relative_to(host).as_posix()] = path
    for part in ['.larp-root','Cargo.toml','Cargo.lock','rust-toolchain.toml','LICENSE','README.md','CHANGELOG.md']:
        files['vodka/'+part] = host/part
    for part in ['scripthook-vi','minhook','imgui','zycore','zydis']:
        tree = args.dependencies/part
        if not (tree/('imgui.cpp' if part == 'imgui' else 'CMakeLists.txt')).is_file():
            raise SystemExit('Missing '+part)
        for path in helpers['source_entries'](tree):
            files['source/'+part+'/'+path.relative_to(tree).as_posix()] = path
    for path in helpers['source_entries'](args.vendor,vendored=True):
        files['vendor/'+path.relative_to(args.vendor).as_posix()] = path
    generated['BUILD-VODKA.md'] = (root/'BUILD-VODKA.md').read_bytes()
    files['BUILD.md'] = root/'BUILD.md'
    files['LICENSE'] = root/'LICENSE'
    output = args.out/(name+'Source.zip')
else:
    files['duo/launch-vodka.ps1'] = root/'scripts/launch-vodka.ps1'
    files['vodka-duo.exe'] = host/'target/x86_64-pc-windows-msvc/release/vodka.exe'
    for file in ['shvi_core.dll','plugins/GTA_VI_DUO.asi']:
        files['duo/runtime/shvi/'+file] = root/'runtime/shvi'/file
    generated['duo/SHA256SUMS.txt'] = ''.join(f'{sha256(path.read_bytes()).hexdigest()}  {key}\n'
        for key,path in sorted(files.items()) if key.endswith(('.exe','.asi','.dll','.ps1','.cmd','.json')))
    output = args.out/(name+'Windows-x64.zip')
helpers['archive'](output,files,generated)
print(output.name, output.stat().st_size)
