"""Create corresponding source for the native package from dedicated source trees."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

here = Path(__file__).resolve().parent
mod = here.parent
root = mod.parent
paths = {mod/p:'GTA-VI-DUO/'+p for p in (
    'native','probe','licenses','runtime/shvi/natives/1794606036.json','LICENSE',
    'UPSTREAM.md','THIRD_PARTY_NOTICES.md','patches/scripthook-vi-coop.patch')}
for name in ('shvi-duo-native','sdl-duo-src','coop-dependencies/scripthook-vi',
             'coop-dependencies/minhook','coop-dependencies/imgui','coop-dependencies/zycore',
             'coop-dependencies/zydis'):
    paths[root/name] = name
for name in ('quickjs','lua'):
    p = root/'coop-dependencies'/name
    paths[p if p.is_dir() else root/'native-shvi-build/_deps'/(name+'-src')] = 'coop-dependencies/'+name
dest = root/'duo-dist/GTA-VI-DUO-0.3.6-Source.zip'
dest.parent.mkdir(exist_ok=True)
with ZipFile(dest,'w',ZIP_DEFLATED,compresslevel=4) as archive:
    archive.write(here/'BUILD.md','README.md')
    for p, name in paths.items():
        if p.is_file():
            archive.write(p, name)
            continue
        if not p.is_dir(): raise FileNotFoundError(p)
        for f in sorted(p.rglob('*')):
            rel = f.relative_to(p)
            if not f.is_file() or f.is_symlink() or not f.resolve().is_relative_to(p): continue
            if {'.git','.vs','.github','__pycache__','node_modules','.idea'}.intersection(rel.parts): continue
            if f.suffix.lower() in ('.dll','.lib','.asi','.pdb','.obj','.exe','.pyc','.log','.user','.key','.pem','.pfx','.zip'): continue
            if f.name.startswith('.env') or f.name in ('duo-p2.dat','duo-input.cfg'): continue
            archive.write(f,name+'/'+rel.as_posix())
with ZipFile(dest) as archive:
    assert archive.testzip() is None
    print(dest, len(archive.namelist()),'files')
