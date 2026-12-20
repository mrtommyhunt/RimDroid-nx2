# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import shutil,sys,hashlib
root,out=map(Path,sys.argv[1:])
out.mkdir(parents=True)
manifest=[]
for path in sorted(root.iterdir()):
    name=path.name
    if name=='System.Private.CoreLib':continue
    if not (name.startswith(('Microsoft.Win32.','System.','Microsoft.VisualBasic')) or
            name in ('Microsoft.CSharp','System','netstandard','mscorlib','WindowsBase')):continue
    for target in ('net10.0-libnx','net10.0'):
        src=path/'Release'/target/(name+'.dll')
        if not src.is_file():continue
        data=src.read_bytes()
        if not data.startswith(b'MZ'):raise ValueError(src)
        shutil.copyfile(src,out/src.name)
        manifest.append(hashlib.sha256(data).hexdigest()+'  '+src.name)
        break
for name in ['System.Runtime','System.Linq','System.Collections','System.Threading','System.Console','System.Runtime.InteropServices']:
    if not (out/(name+'.dll')).is_file():raise ValueError(name)
if len(manifest)<100:raise ValueError('incomplete framework')
(out/'SHA256SUMS').write_text('\n'.join(manifest)+'\n')
print('Alpha030 source-built framework libraries:',len(manifest))
