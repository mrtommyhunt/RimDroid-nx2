
for target,name in [(host/'rd30dynamic.h','dynamic.h'),(vm/'rd31layout.h','layout.h'),(pal.parent/'rd31layout.h','layout.h')]:
    shutil.copyfile(here/name,target)
bank.write_text('extern "C" void Rd76Usage(const char*,__SIZE_TYPE__,__SIZE_TYPE__);\n'+bank.read_text())
edit(bank,'Alpha030 dynamic resolver root limit','Alpha077 dynamic resolver root limit')
a='    fprintf(output,"Alpha030 dynamic resolver rooted %zu/%zu method=%p module=%p\\n",'
edit(bank,a,'''    const size_t used75=rd30.count;
    Rd76Usage("roots",used75,Rd30Registry::limit);
    if(used75==1 || used75==257 || used75%256==0 || used75==Rd30Registry::limit-1){
        fprintf(output,"Alpha077 dynamic roots=%zu/%zu remaining=%zu\\n",used75,size_t(Rd30Registry::limit),Rd30Registry::limit-used75);
        fflush(output);
    }
    if(used75>8 && used75%256!=0)return;
'''+a)
subprocess.check_call(['git','-C',str(r),'diff','--check'])

import re
# Only instrument the host definition, never forward declarations.
s=main.read_text()
matches=list(re.finditer(r'void\s+WaylithStartupTrace\s*\(\s*const\s+char\s*\*\s*(\w+)\s*\)\s*(?:noexcept\s*)?\{',s))
if len(matches)!=1:raise ValueError([l for l in s.splitlines() if 'WaylithStartupTrace(' in l][:6])
m=matches[0]
s=s[:m.end()]+'\n    if(rd76Filter('+m.group(1)+'))return;\n'+s[m.end():]
main.write_text('#include "report76.h"\n'+s)
shutil.copyfile(here/'report76.h',host/'report76.h')
with main.open('a') as f:f.write('''
extern "C" void Rd76Usage(const char* kind,size_t used,size_t cap){
    unsigned level=rd76Level(used,cap);
    if(!level && used!=1 && used!=513 && used%512!=0)return;
    char line[128];
    snprintf(line,sizeof line,"Alpha077 capacity %s %zu/%zu threshold=%u",kind,used,cap,level);
    WaylithStartupTrace(line);
}
''')
a='extern "C" void* Rd31Reserve(){'
edit(pal,a,'extern "C" void Rd76Usage(const char*,size_t,size_t);\n'+a)
a='    snprintf(msg,sizeof msg,"Alpha031 StubLinker'
edit(pal,a,'''    if(ok){
        Rd76Usage("stubs",count,rd31::limit);
        if(count>8 && count%128 && count!=513)return true;
    }
'''+a)
a='    published.store(ledger.count,std::memory_order_release);'
edit(bank,a,a+'\n    Rd76Usage("methods",ledger.count,RdLedger::limit);')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
