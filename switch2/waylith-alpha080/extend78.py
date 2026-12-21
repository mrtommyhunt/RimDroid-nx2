
# Expand only the PAL reservation metadata, preserving the total byte budget.
import re
s=pal.read_text()
hits=list(re.finditer(r'\b768(?:[uUlL]*)\b',s))
for line in s.splitlines():
    if '768' in line or 'slots[' in line: print('Alpha078 PAL declaration review:',line[:220])
if len(hits)!=1:raise ValueError('Review PAL slot capacity')
s=s[:hits[0].start()]+'9216'+s[hits[0].end():]
pal.write_text(s)
a='extern "C" void* Rd31Reserve(){'
edit(pal,a,'''static_assert(sizeof(slots)/sizeof(slots[0])==9216,"Alpha078 PAL table mismatch");
static_assert(sizeof(slots[0])==40,"Alpha078 PAL record mismatch");
'''+a+'''
    size_t active78=0,stubs78=0;
    bool report78=false;''')
a='            base=r->base;\n        }\n    }\n    if(!base && WaylithStartupTrace)WaylithStartupTrace(reason);'
edit(pal,a,'''            base=r->base;
        }
        stubs78=rd31Owned.count;
        report78=!base || stubs78==513 || stubs78%256==0;
        if(report78){
            for(const auto& slot78:slots)if(slot78.base)++active78;
        }
    }
    if(report78 && WaylithStartupTrace){
        char line78[192];
        snprintf(line78,sizeof line78,"Alpha078 reservation slots=%zu/9216 published_stubs=%zu request=8192 result=%s",active78,stubs78,base?"ok":"failed");
        WaylithStartupTrace(line78);
    }
    if(!base && WaylithStartupTrace)WaylithStartupTrace(reason);''')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
