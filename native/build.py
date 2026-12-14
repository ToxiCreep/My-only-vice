"""Run from VS 2022 x64 Native Tools Command Prompt, after unpacking the source zip."""
from pathlib import Path
import shutil
import subprocess
import sys

here = Path(__file__).resolve().parent
root = here.parents[1]
deps = root/'coop-dependencies'
out = root/'duo-build-native'
out.mkdir(exist_ok=True)

def run(*args):
    subprocess.run(args, cwd=out, check=True)

def build(name, src, options, target=None):
    directory = out/name
    run('cmake', '-S', src, '-B', directory, '-G', 'Visual Studio 17 2022', '-A', 'x64', *options)
    run('cmake', '--build', directory, '--config', 'Release', '--parallel', '4',
        *(['--target', target] if target else []))
    return directory/'Release'

if not all(shutil.which(tool) for tool in ('cl','cmake','ctest')):
    sys.exit('Use the x64 Native Tools Command Prompt with CMake and MSVC installed.')
sdl = root/'sdl-duo-src'
shvi = root/'shvi-duo-native'
# Keep the integrated copies in sync when editing the sources in the mod.
for path, target in [(here/'duo_input.inl', sdl/'src/joystick'),
                     (here/'duo_start.inl', shvi/'src/core'),
                     (here.parent/'probe/coop_camera_bridge.inl', shvi/'src/games/gta6'),
                     (here.parent/'probe/coop_camera_view.h', shvi/'src/games/gta6'),
                     (here.parent/'probe/coop_vehicle_bridge.inl', shvi/'src/games/gta6'),
                     (here.parent/'probe/coop_vehicle_view.h', shvi/'src/games/gta6'),
                     (here.parent/'probe/coop_ped_bridge.inl', shvi/'src/games/gta6'),
                     (here.parent/'probe/coop_ped_view.h', shvi/'src/games/gta6')]:
    if path.read_bytes() != (target/path.name).read_bytes():
        shutil.copyfile(path, target/path.name)

plugin = build('plugin', here.parent/'probe', [f'-DSHVI_SOURCE_DIR={deps/"scripthook-vi"}', f'-DSHVI_SDK_DIR={shvi/"sdk/include"}'])
run('ctest', '--test-dir', plugin.parent, '-C', 'Release', '--output-on-failure')
options = [f'-DFETCHCONTENT_SOURCE_DIR_{name.upper()}={deps/name}' for name in
           ('minhook', 'imgui', 'zycore', 'zydis', 'lua', 'quickjs') if (deps/name).is_dir()]
core = build('core', shvi, options, 'shvi_core')
pads = build('pads', sdl, ['-DSDL_TEST_LIBRARY=OFF','-DSDL_TESTS=OFF','-DSDL_EXAMPLES=OFF',
                            '-DSDL_SHARED=ON','-DSDL_STATIC=OFF','-DSDL_INSTALL=OFF'], 'SDL3-shared')
run('cl','/nologo','/EHsc','/std:c++17',f'/I{sdl/"include"}', here/'test_pads.cpp',
    pads/'SDL3.lib', f'/Fe:{pads/"test_pads.exe"}')
run(pads/'test_pads.exe')
stage = out/'package'
for path, name in [(core/'ScriptHookVI.dll','ScriptHookVI.dll'), (pads/'SDL3.dll','shvi/input/SDL3.dll'),
                   (plugin/'GTA_VI_DUO.asi','shvi/plugins/GTA_VI_DUO.asi'),
                   (here.parent/'runtime/shvi/natives/1794606036.json','shvi/natives/1794606036.json')]:
    dest = stage/name
    dest.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(path, dest)
run(sys.executable, here/'package.py','--stage', stage,'--out',root/'duo-dist','--sdl',sdl)
