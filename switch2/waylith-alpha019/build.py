# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import subprocess as sp,hashlib,shutil,struct
here=Path(__file__).resolve().parent
out=Path('cases19').resolve()
out.mkdir(exist_ok=True)
root=Path(shutil.which('dotnet')).resolve().parent
sdk=root/'sdk'/sp.check_output(['dotnet','--version'],text=True).strip()
csc=['dotnet',str(sdk/'Roslyn/bincore/csc.dll'),'-nologo','-noconfig','-nostdlib+','-optimize+','-deterministic+','-r:prior-runtime/example/managed/System.Private.CoreLib.dll']
names=['Allocation','Collect','Exceptions','Generics','Reflection','Dependency','Interop','Helper']
rows=[]
sp.run(['cc','-shared','-fPIC','-x','c','-','-o',str(out/'libWaylithLocal.so')],input='int Rd19Add(int x,int y){return x+y;}',text=True,check=True)
for name in reversed(names):
    dll=out/(name+'.dll')
    helper=name=='Helper'
    args=['-target:library',str(here/'Helper.cs')] if helper else ['-target:exe','-define:'+name.upper(),str(here/'Case.cs')]
    if name=='Dependency':args+=['-r:'+str(out/'Helper.dll')]
    sp.run(csc+['-out:'+str(dll)]+args,check=True)
    data=dll.read_bytes()
    assert 0<len(data)<=16384
    pe=struct.unpack_from('<I',data,60)[0]
    assert data[pe:pe+4]==b'PE\0\0'
    sections=struct.unpack_from('<H',data,pe+6)[0]
    opt=pe+24
    assert struct.unpack_from('<H',data,opt)[0]==267
    cli=struct.unpack_from('<I',data,opt+96+14*8)[0]
    for j in range(sections):
        off=opt+struct.unpack_from('<H',data,pe+20)[0]+40*j
        va,n,pos=struct.unpack_from('<III',data,off+12)
        if va<=cli<va+n:break
    else:raise ValueError('missing CLI header')
    flags,entry=struct.unpack_from('<II',data,pos+cli-va+16)
    assert flags==1 and entry==(0 if helper else 0x06000001)
    rows.insert(0,'{"%s",%d,"%s"}'%(name,len(data),hashlib.sha256(data).hexdigest()))
    if not helper:
        dll.with_suffix('.runtimeconfig.json').write_text('{"runtimeOptions":{"tfm":"net10.0","framework":{"name":"Microsoft.NETCore.App","version":"10.0.0"}}}')
        status=sp.run(['dotnet',str(dll)],timeout=30).returncode
        print('HOST ONLY',name,status,flush=True)
        if status!=42:raise RuntimeError(name)
(out/'manifest.h').write_text('#pragma once\nstatic constexpr struct {const char* name; unsigned size; const char* hash;} rdCases[]={\n'+',\n'.join(rows)+'\n};\n')
