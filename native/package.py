"""Build an allow-listed Windows mod archive. No game, host binary, user data or logs."""
from pathlib import Path
import argparse, hashlib, json, zipfile
parser = argparse.ArgumentParser()
parser.add_argument('--stage',type=Path,required=True)
parser.add_argument('--out',type=Path,required=True)
parser.add_argument('--sdl',type=Path,required=True)
args=parser.parse_args()
here=Path(__file__).resolve().parent
root=here.parent
ver='0.3.6'
paths=['ScriptHookVI.dll','shvi/input/SDL3.dll','shvi/plugins/GTA_VI_DUO.asi','shvi/natives/1794606036.json']
files={name:args.stage/name for name in paths}
paths.append('shvi/plugins/duo-stats.png')
files[paths[-1]]=here/'duo-stats.png'
for name in ['README.md','Check-DUO.ps1']:
    files[name]=here/name
for name in ['LICENSE','THIRD_PARTY_NOTICES.md','UPSTREAM.md']:
    files[name]=root/name
for path in (root/'licenses').glob('*'):
    if path.is_file(): files['licenses/'+path.name]=path
files['licenses/SDL3.txt']=args.sdl/'LICENSE.txt'
manifest=dict(version=ver,protocol=1,testedHost='Vodka 0.7.0',gameTimestamp=1794606036,
    testedHostSha256='F2B06D8BCC588EC130666E1B19244B726EBD2D172A4820AAA7F4288450E1C41D',
    files={name:hashlib.sha256(files[name].read_bytes()).hexdigest() for name in paths})
args.out.mkdir(parents=True,exist_ok=True)
dest=args.out/f'GTA-VI-DUO-{ver}-Mods.zip'
with zipfile.ZipFile(dest,'w',zipfile.ZIP_DEFLATED) as z:
    for name,p in files.items(): z.write(p,name)
    z.writestr('duo-version.json',json.dumps(manifest,indent=2))
with zipfile.ZipFile(dest) as z:
    assert z.testzip() is None
print(dest)
