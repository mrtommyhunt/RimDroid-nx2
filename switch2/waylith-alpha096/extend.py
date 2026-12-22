
for p95 in [journal87,*host.glob('*.cpp')]:
    s95=p95.read_text()
    if 'Waylith alpha095' in s95:
        p95.write_text(s95.replace('Waylith alpha095','Waylith alpha096'))
# Bind the memo to the PAL reservation, never to a path or a heap buffer.
pal96=core/'pal/src/map/libnx'
mapper96=pal96/'mapping.cpp'
cat96=pal96/'catalog.h'
edit(mapper96,'int prot; bool mixed;','int prot; bool mixed; size_t bytes96; int file96;')
edit(mapper96,'r={b,nullptr,n,t,MapNone,false};','r={b,nullptr,n,t,MapNone,false,0,0};')
edit(mapper96,'void unmap(Record& r){','void unmap(Record& r){\n r.bytes96=0;')
edit(mapper96,'r.backing=b;r.prot=prot;', 'r.bytes96=0;r.backing=b;r.prot=prot;')
s96=cat96.read_text()
assert s96.count('int id=rd22Match(data,n);')==2
cat96.write_text(s96.replace('int id=rd22Match(data,n);','int id=rd96MappedMatch(data,n);'))
a96='extern "C" const char* Rd33Image('
edit(cat96,a96,'''
extern "C" void WaylithStartupTrace(const char*) __attribute__((weak));
static int rd96MappedMatch(const void* data,size_t n){
    static unsigned hits=0, checks=0;
    static unsigned long long reused=0;
    char msg[128]={};
    int id;
    {
        Lock guard96;
        if(!query(data,n,Perm_R))return -1;
        auto* rec=find(data,n);
        if(!rec || !rec->backing || rec->base!=data || rec->mixed || rec->prot!=MapRead)
            return rd22Match(data,n);
        if(rec->bytes96==n){
            id=rec->file96;
            ++hits;
            reused+=n;
        }else{
            id=rd22Match(data,n);
            if(id<0)return -1;
            rec->file96=id;
            rec->bytes96=n;
        }
        if(++checks==1 || checks%2048==0)
            snprintf(msg,sizeof msg,"Alpha096 verified views=%u hits=%u reused_MiB=%llu",checks,hits,reused>>20);
    }
    if(msg[0] && WaylithStartupTrace)WaylithStartupTrace(msg);
    return id;
}
'''+a96)
subprocess.check_call(['git','-C',str(r),'diff','--check'])
