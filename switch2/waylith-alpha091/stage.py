from pathlib import Path
p=Path(__file__).resolve().parent.parent/'waylith-alpha080/vi68.inc'
s=p.read_text()
a='    if(ci){\n        char line[192];'
assert s.count(a)==1
s=s.replace(a,'''    static atomic_uint swaps91;
    unsigned seq91=atomic_fetch_add(&swaps91,1)+1;
    if(ci && (rc!=VK_SUCCESS || !fixed || seq91<=4 || seq91%600==0)){
        char line[192];''')
s=s.replace('    rd48Result("vkCreateSwapchainKHR",rc);','    if(rc!=VK_SUCCESS || seq91<=4)rd48Result("vkCreateSwapchainKHR",rc);')
a='        unsigned frame=atomic_fetch_add(&accepted70,1)+1;'
assert s.count(a)==1
s=s.replace(a,a+'''
        static _Atomic uint64_t prev91;
        static atomic_uint worst91, slow91;
        uint64_t stamp91=clock73(), last91=atomic_exchange(&prev91,stamp91);
        if(last91 && stamp91>last91){
            unsigned gap91=(unsigned)((stamp91-last91)/1000000ULL);
            if(gap91>=100)atomic_fetch_add(&slow91,1);
            unsigned peak91=atomic_load(&worst91);
            while(peak91<gap91 && !atomic_compare_exchange_weak(&worst91,&peak91,gap91)){}
        }
        if(frame%240==0){
            char report91[120];
            snprintf(report91,sizeof report91,"Alpha091 frame=%u peak_ms=%u gaps_ge100ms=%u",frame,
                atomic_exchange(&worst91,0),atomic_exchange(&slow91,0));
            WaylithStartupTrace(report91);
        }''')
p.write_text(s)
