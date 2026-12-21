from pathlib import Path
import shutil
d=Path(__file__).resolve().parent
src=d.parent/'waylith-alpha071'
for p in src.iterdir():
    if not p.is_file():continue
    data=p.read_bytes()
    for prefix in (b'alpha',b'Alpha',b'Display',b'ALPHA '):
        data=data.replace(prefix+b'071',prefix+b'080')
    (d/p.name).write_bytes(data)
prev=d.parent/'waylith-alpha072'
for name in ['extend.py','root72.h','test72.c']:
    (d/name).write_text((prev/name).read_text().replace('Alpha072','Alpha080'))
prior=d.parent/'waylith-alpha073'
for name in ['policy.h','test.c']:shutil.copyfile(prior/name,d/name)
v=(prior/'vi73.inc').read_text().replace('Alpha073','Alpha080')
assert v.count('// POLICY73')==1
(d/'vi68.inc').write_text(v.replace('// POLICY73',(d/'policy.h').read_text()))
with (d/'adapt.py').open('a') as f:f.write((d/'extend.py').read_text())
with (d/'adapt.py').open('a') as f:
    f.write((d.parent/'waylith-alpha074/extend74.py').read_text().replace('Alpha074','Alpha080'))
    f.write((d/'extend76.py').read_text())
    f.write((d/'fair77.py').read_text())
    f.write((d/'extend78.py').read_text())
    f.write((d/'extend79.py').read_text())
    f.write((d/'extend80.py').read_text())
with (d/'README.md').open('w') as f:f.write('Alpha080 requires the separate Update80 silent clip patch and the XML update from the Alpha074 updater. Copy the NRO and matching fixtures to /switch. Keep Data/Core and Mods inside /switch/waylith-alpha030-game. Preserve UserData.\n')

for n,k,before,after in [(30,'dynamic',256,8192),(31,'layout',128,8192)]:
    old=d.parent/f'waylith-alpha0{n}'
    header=(old/(k+'.h')).read_text()
    assert header.count(f'limit={before}')==1
    (d/(k+'.h')).write_text(header.replace(f'limit={before}',f'limit={after}'))
    test=(old/'test.cpp').read_text()
    if n==30:
        test=test.replace('257','8193').replace('256','8192')
        shutil.copyfile(old/'ledger.h',d/'ledger.h')
    (d/f'capacity{n}.cpp').write_text(test)

for name in ['queue77.h','test77.cpp']:
    shutil.copyfile(d.parent/'waylith-alpha077'/name,d/name)
