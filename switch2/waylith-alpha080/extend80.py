
import re
shutil.copyfile(here/'cache80.h',io.parent/'cache80.h')
s=io.read_text()
a=s.index('SystemNative_Rename(')
b=s.index('\n}',a)
part=s[a:b]
new,n=re.subn(r'\brename\s*\(', 'rename80(',part)
if n!=1:raise ValueError(part)
io.write_text('#include "cache80.h"\n'+s[:a]+new+s[b:])
subprocess.check_call(['git','-C',str(r),'diff','--check'])
