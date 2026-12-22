from pathlib import Path
root=Path(__file__).resolve().parent.parent
base=root/'waylith-alpha080'
def change(p,a,b):
    s=p.read_text()
    assert s.count(a)==1,a
    p.write_text(s.replace(a,b))
for name in ['grid93.h','input95.inc']:
    (base/name).write_text((root/'waylith-alpha095'/name).read_text())
grid=base/'grid93.h'
change(grid,'33333333,16666667,0','33333334,16666667,8333334')
inp=base/'input95.inc'
change(inp,'Alpha093 pace open','Alpha097 pace 120')
change(inp,'if(index==14)atomic_store(&mode93,(atomic_load(&mode93)+1)&3);','''if(index==14){
         unsigned next97=(atomic_load(&mode93)+1)&3;
         atomic_store(&mode93,next97);
         WaylithStartupTrace(next97==0?"Alpha097 pace 20":next97==1?"Alpha097 pace 30":next97==2?"Alpha097 pace 60":"Alpha097 pace 120");
     }''')
gui=base/'gui59.cpp'
change(gui,'"60","Open"','"60","120"')
change(gui,'20,30,60,0','20,30,60,120')
change(gui,'box(65,7,24,18','box(65,7,34,18')
change(gui,'digit(69,limit[t-10]/10,IM_COL32_WHITE);digit(78,0,IM_COL32_WHITE);','''unsigned speed97=limit[t-10];
        int x97=69;
        if(speed97>=100){digit(x97,1,IM_COL32_WHITE);x97+=9;}
        digit(x97,(speed97/10)%10,IM_COL32_WHITE);digit(x97+9,0,IM_COL32_WHITE);''')
vi=base/'vi68.inc'
# Keep replacement pacing, and also bound presentation if no replacement occurs.
a='    VkResult rc=atomic_load(&real48Present)(q,p);'
change(vi,a,'''    static _Atomic uint64_t lastPresent97;
    static atomic_uint waited97, totalUs97, peakUs97;
    unsigned pace97=atomic_load(&mode93);
    int tracked97=p && p->swapchainCount==1 && p->pSwapchains &&
        p->pSwapchains[0] && (uintptr_t)p->pSwapchains[0]==atomic_load(&fixed73);
    if(tracked97){
        uint64_t last=atomic_load(&lastPresent97), now=clock73();
        uint64_t period=wait93(pace97,50000000ULL);
        if(last && now>=last && now-last<period)
            svcSleepThread((int64_t)(period-(now-last)));
        atomic_store(&lastPresent97,clock73());
    }
'''+a+'''
    // Drain GPU queue work while the caller still owns queue synchronization.
    // This is not a presentation completion fence. Never retry a retired chain.
    if(tracked97 && pace97>=2 && (rc==VK_SUCCESS || rc==VK_SUBOPTIMAL_KHR)){
        uint64_t begin=clock73();
        VkResult idle97=vkQueueWaitIdle(q);
        if(idle97!=VK_SUCCESS){
            rd48Result("vkQueueWaitIdle",idle97);
            return idle97;
        }
        uint64_t end=clock73();
        unsigned us=end>begin?(unsigned)((end-begin)/1000):0;
        atomic_fetch_add(&totalUs97,us);
        unsigned peak=atomic_load(&peakUs97);
        while(peak<us && !atomic_compare_exchange_weak(&peakUs97,&peak,us)){}
        if((atomic_fetch_add(&waited97,1)+1)%240==0){
            char msg[128];
            snprintf(msg,sizeof msg,"Alpha097 queue waits=240 total_us=%u peak_us=%u",
                atomic_exchange(&totalUs97,0),atomic_exchange(&peakUs97,0));
            WaylithStartupTrace(msg);
        }
    }''')
