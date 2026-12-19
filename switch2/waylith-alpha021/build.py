# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import subprocess as sp,hashlib,shutil,struct
here=Path(__file__).resolve().parent
out=Path('cases19')
root=Path(shutil.which('dotnet')).resolve().parent
sdk=root/'sdk'/sp.check_output(['dotnet','--version'],text=True).strip()
dll=out/'Graphics.dll'
sp.run(['dotnet',str(sdk/'Roslyn/bincore/csc.dll'),'-nologo','-noconfig','-nostdlib+','-optimize+','-deterministic+','-target:exe','-r:prior-runtime/example/managed/System.Private.CoreLib.dll','-out:'+str(dll),str(here/'Graphics.cs')],check=True)
data=dll.read_bytes()
assert len(data)<=16384 and data[0x218:0x220]==bytes.fromhex('0100000001000006')
manifest=out/'manifest.h'
s=manifest.read_text()
assert s.endswith('\n};\n')
manifest.write_text(s[:-4]+',\n{"Graphics",%d,"%s"}\n};\n'%(len(data),hashlib.sha256(data).hexdigest()))
shutil.copyfile(out/'Allocation.runtimeconfig.json',out/'Graphics.runtimeconfig.json')
sp.run(['cc','-shared','-fPIC','-x','c','-','-o',str(out/'libWaylithLocal.so')],input="""static int n;
int Rd21Frame(int i,int state){
 if(i==-1)return n==600?0:-1;
 int x=i%240;
 if(i!=n++ || state!=((x<120?x:239-x)|(i>4?256:0)))return -1;
 return i==4;
}""",text=True,check=True)
assert sp.run(['dotnet',str(dll)],timeout=20).returncode==42
print('HOST ONLY Graphics control loop 600 calls plus teardown verified with test callback')
