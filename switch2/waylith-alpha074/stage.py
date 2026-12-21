from pathlib import Path
import shutil
d=Path(__file__).resolve().parent
src=d.parent/'waylith-alpha071'
for p in src.iterdir():
    if not p.is_file():continue
    data=p.read_bytes()
    for prefix in (b'alpha',b'Alpha',b'Display',b'ALPHA '):
        data=data.replace(prefix+b'071',prefix+b'074')
    (d/p.name).write_bytes(data)
prev=d.parent/'waylith-alpha072'
for name in ['extend.py','root72.h','test72.c']:
    (d/name).write_text((prev/name).read_text().replace('Alpha072','Alpha074'))
prior=d.parent/'waylith-alpha073'
for name in ['policy.h','test.c']:shutil.copyfile(prior/name,d/name)
v=(prior/'vi73.inc').read_text().replace('Alpha073','Alpha074')
assert v.count('// POLICY73')==1
(d/'vi68.inc').write_text(v.replace('// POLICY73',(d/'policy.h').read_text()))
with (d/'adapt.py').open('a') as f:f.write((d/'extend.py').read_text())
with (d/'adapt.py').open('a') as f:f.write((d/'extend74.py').read_text())
with (d/'README.md').open('w') as f:f.write('Alpha074 requires the XML update from the Alpha074 updater. Copy the NRO and matching fixtures to /switch. Keep Data/Core and Mods inside /switch/waylith-alpha030-game. Preserve UserData.\n')
