from pathlib import Path
import shutil
d=Path(__file__).resolve().parent
src=d.parent/'waylith-alpha071'
for p in src.iterdir():
    if not p.is_file():continue
    data=p.read_bytes()
    for prefix in (b'alpha',b'Alpha',b'Display',b'ALPHA '):
        data=data.replace(prefix+b'071',prefix+b'072')
    (d/p.name).write_bytes(data)
shutil.copyfile(d/'vi72.inc',d/'vi68.inc')
with (d/'adapt.py').open('a') as f:f.write((d/'extend.py').read_text())
with (d/'README.md').open('w') as f:f.write('Alpha072 uses the Alpha071 managed files. Copy the NRO and matching fixtures to /switch. Keep Data/Core and Mods inside /switch/waylith-alpha030-game. Preserve UserData.\n')
