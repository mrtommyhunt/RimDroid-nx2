from pathlib import Path
p=Path(__file__).resolve().parent.parent/'waylith-alpha080/vi68.inc'
s=p.read_text()
def change(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
a='static _Atomic(PFN_vkDestroySwapchainKHR) destroy72;'
change(a,a+'''
static atomic_uint creates98, drops98, replacements98, hints98, misses98;
static void stats98(void){
    char line[180];
    snprintf(line,sizeof line,"Alpha098 VI create=%u replace=%u drop=%u suboptimal=%u raw_destroy=%u",
        atomic_load(&creates98),atomic_load(&replacements98),atomic_load(&drops98),
        atomic_load(&hints98),atomic_load(&misses98));
    WaylithStartupTrace(line);
}''')
a='    char line[96];\n    snprintf(line,sizeof line,"Alpha080 destroyed chain=%p",(void*)(uintptr_t)chain);'
change(a,'''    if(!chain || atomic_fetch_add(&drops98,1)>=4)return;
'''+a)
a='    if(rc==VK_SUCCESS && fixed && out)track73((uintptr_t)*out,clock73());'
change(a,a+'''
    if(rc==VK_SUCCESS){
        if(old)atomic_fetch_add(&replacements98,1);
        unsigned n98=atomic_fetch_add(&creates98,1)+1;
        if(n98<=2 || n98%600==0)stats98();
    }else stats98();''')
for a in ['    VkResult rc=atomic_load(&real48Present)(q,p);','    VkResult rc=atomic_load(&slot_vkAcquireNextImageKHR)(a,b,c,d,e,f);']:
    change(a,a+'\n    if(rc==VK_SUBOPTIMAL_KHR)atomic_fetch_add(&hints98,1);')
a='    PFN_vkVoidFunction fn=rd51Wrap(name,raw);'
change(a,a+'''
    if(raw && name && !strcmp(name,"vkDestroySwapchainKHR") && fn==raw)
        atomic_fetch_add(&misses98,1);''')
a='    static atomic_uint swaps91;'
change(a,'''    if(rc==VK_SUCCESS && fixed && out && !old)WaylithStartupTrace("Alpha098 initial VI ready");
'''+a)
p.write_text(s)
