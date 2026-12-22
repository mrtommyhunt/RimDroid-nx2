from pathlib import Path
here=Path(__file__).resolve().parent
p=here.parent/'waylith-alpha080/vi68.inc'
s=p.read_text()
def change(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
a='static _Atomic(PFN_vkDestroySwapchainKHR) destroy72;'
change(a,(here/'views99.h').read_text()+'\n'+a)
a='    retire73((uintptr_t)chain);'
change(a,'    if(keep99(d,chain))return;\n'+a)
a='    uint64_t pause=fixed?delay73(old,clock73()):0;'
change(a,'''    static atomic_uint reused99;
    if(reuse99(d,ci,out,!a && fixed && old && old==atomic_load(&fixed73) &&
        atomic_load(&destroy72) && !atomic_load(&misses98) && atomic_load(&drops98))){
        unsigned n=atomic_fetch_add(&reused99,1)+1;
        if(n<=2 || n%600==0){
            char line[100];
            snprintf(line,sizeof line,"Alpha099 VI reused=%u physical=%u",n,atomic_load(&creates98));
            WaylithStartupTrace(line);
        }
        // The present limiter remains active even without a physical rebuild.
        return VK_SUCCESS;
    }
'''+a)
a='    if(rc==VK_SUCCESS && fixed && out)track73((uintptr_t)*out,clock73());'
change(a,a+'\n    if(rc==VK_SUCCESS && fixed && out && !a)remember99(d,*out,ci);')
a='    VkResult rc=atomic_load(&real48Present)(q,p);'
change(a,a+'\n    present99(p,rc);')
a='    VkResult rc=atomic_load(&slot_vkAcquireNextImageKHR)(a,b,c,d,e,f);'
change(a,a+'\n    acquire99(b,rc,f);')
p.write_text(s)
