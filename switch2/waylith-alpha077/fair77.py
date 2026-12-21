
shutil.copyfile(here/'queue77.h',host/'queue77.h')
bank.write_text('#include "queue77.h"\n#include <time.h>\n'+bank.read_text())
a='extern "C" void Rd32Acquire(bool stub){'
edit(bank,a,'''static Queue77 queue77[2];
static uint64_t ms77(){
    struct timespec ts{};
    if(clock_gettime(CLOCK_MONOTONIC,&ts))return 0;
    return uint64_t(ts.tv_sec)*1000+uint64_t(ts.tv_nsec)/1000000;
}
'''+a)
s=bank.read_text()
i=s.index('    for(unsigned n=0;n<50000;n++){',s.index(a))
j=s.index('\n}',s.index('BLOCKED: Alpha032 publication contention timeout',i))
bank.write_text(s[:i]+'''    auto& q=queue77[stub?1:0];
    const uint32_t ticket=q.join();
    uint32_t head=q.current();
    Watch77 watch{head,head==ticket?0:ms77()};
    while(head!=ticket){
        const uint64_t now=ms77();
        const bool stop=watch.stalled(head,now);
        if(stop || (!watch.warned && watch.polls>=10000)){
            watch.warned=true;
            char msg[192];
            snprintf(msg,sizeof msg,"Alpha077 queue=%s waiting=%x ticket=%u serving=%u owner=%x polls=%u",stub?"stub":"jit",unsigned(h),unsigned(ticket),unsigned(head),unsigned(lease.owner.load()),watch.polls);
            WaylithStartupTrace(msg);
        }
        if(stop && q.current()==head)require(false,"BLOCKED: Alpha077 publication stalled without handoff");
        svcSleepThread(100000);
        head=q.current();
    }
    require(lease.take(h),"BLOCKED: Alpha077 writer ownership mismatch");'''+s[j:])
a='    require((stub?stubWriter:writer).drop(h),"BLOCKED: Alpha032 foreign writer release");'
edit(bank,a,a+'\n    queue77[stub?1:0].advance();')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
