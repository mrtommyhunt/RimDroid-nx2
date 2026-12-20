# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import sys, subprocess
here=Path(__file__).resolve().parent

def mapping(s):
    def change(a,b):
        nonlocal s
        if s.count(a)!=1:raise ValueError((a,s.count(a)))
        s=s.replace(a,b)
    change('void* rdBanks[8]{};', '''constexpr size_t rdBankLimit=128, rdRecordLimit=768, rdAggregate=128*1024*1024;
void* rdBanks[rdBankLimit]{};
static unsigned rdMapResult=0;''')
    change('Record slots[32]{};', 'Record slots[rdRecordLimit]{};')
    change('if(n>MAX-total)return nullptr;', 'if(n>MAX || total>rdAggregate || n>rdAggregate-total)return nullptr;')
    change('Result rc=kaihenMapJitImage(r.base,b,r.size,ranges,count);',
           'Result rc=kaihenMapJitImage(r.base,b,r.size,ranges,count); rdMapResult=(unsigned)rc;')
    change('while(slot<8 && rdBanks[slot])++slot;', '''while(slot<rdBankLimit && rdBanks[slot])++slot;
        size_t occupied=0;
        for(const auto &r:slots)if(r.base)++occupied;
        const char* reason=slot==rdBankLimit?"bank limit":occupied==rdRecordLimit?"record limit":
            total>rdAggregate-bytes?"aggregate limit":"address reservation";
        rdMapResult=0;
        errno=0;''')
    change('Record* rec=slot<8?reserve(bytes):nullptr;', 'Record* rec=slot<rdBankLimit?reserve(bytes):nullptr;')
    change('if(good && data)good=rdPrepareFixup(buf,reinterpret_cast<uintptr_t>(x),bytes,data);',
           '''reason="template validation";
            if(good && data){reason="fixup preparation";good=rdPrepareFixup(buf,reinterpret_cast<uintptr_t>(x),bytes,data);}
            if(good)reason="commit";''')
    change('rdBanks[slot]=x;', 'reason="published";rdBanks[slot]=x;')
    change('}else unmap(*rec);\n            }else release(*rec);','''}else {reason="permission or readback";unmap(*rec);}
            }else {int saved=errno;release(*rec);errno=saved;}''')
    change('    if(!buf)return nullptr;\n    void* result=nullptr;', '''    if(!buf){if(WaylithStartupTrace)WaylithStartupTrace("Alpha028 bank staging allocation failed");return nullptr;}
    char summary[256]{};
    void* result=nullptr;''')
    change('    }\n    free(buf);\n    if(data && WaylithStartupTrace)', '''        snprintf(summary,sizeof summary,"Alpha028 %s bank %s banks=%zu/%zu records=%zu/%zu bytes=%zu/%zu errno=%d map=0x%x",
            data?"Fixup":"Stub",reason,slot+(result?1:0),rdBankLimit,occupied+(result?1:0),rdRecordLimit,total,rdAggregate,errno,rdMapResult);
    }
    free(buf);
    if(WaylithStartupTrace)WaylithStartupTrace(summary);
    if(data && WaylithStartupTrace)''')
    return s.replace('bank failed or limit reached','bank failed; see Alpha028 allocation detail')

def apply(r):
    pal=r/'src/coreclr/pal'
    host=pal/'tests/libnx/host'
    mapper=pal/'src/map/libnx'
    for path in [*host.glob('*.h'),*host.glob('*.cpp'),mapper/'mapping.cpp',mapper/'catalog.h']:
        old=path.read_text()
        s=old.replace('alpha026','alpha028').replace('Alpha026','Alpha028')
        if path.name=='mapping.cpp':s=mapping(s)
        if path.name=='bank.h':
            a='published.store(ledger.count,std::memory_order_release);'
            assert s.count(a)==1
            s=s.replace(a,a+r'''
    if(tokenNow==0x0600004a){
        fprintf(output,"Alpha028 MethodDef 0600004a published start=%p end=%p kind=%u\n",
            (void*)entry,(void*)(entry+meta.hotSize),kindNow);
        fflush(output);
    }''')
        if old!=s:path.write_text(s)
if __name__=='__main__':
    r=Path(sys.argv[1])
    subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha026/adapt.py'),str(r)])
    apply(r)
    subprocess.check_call(['git','-C',str(r),'diff','--check'])
