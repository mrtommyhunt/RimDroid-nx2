
# Keep 256 MiB of a 1 GiB virtual arena for bookkeeping and non-region uses.
edit(journal87,'Waylith alpha087','Waylith alpha088')
for p88 in host.glob('*.cpp'):
    s88=p88.read_text()
    if 'Waylith alpha085' in s88:
        p88.write_text(s88.replace('Waylith alpha085','Waylith alpha088'))
a88='        gc_heap::regions_range = min(gc_heap::regions_range, virtual_mem_limit/2);'
edit(core/'gc/gc.cpp',a88,'''        size_t region_cap88 = virtual_mem_limit/2;
#if defined(TARGET_LIBNX) && defined(HOST_ARM64) && !defined(BUILD_AS_STANDALONE)
        bool restricted88 = false;
        if (virtual_mem_limit >= ((size_t)1024 << 20) &&
            GCToOSInterface::GetPhysicalMemoryLimit(&restricted88) >= ((uint64_t)1024 << 20))
        {
            region_cap88 = max(region_cap88, ((size_t)768 << 20));
        }
#endif
        gc_heap::regions_range = min(gc_heap::regions_range, region_cap88);''')

# Sample the successful diagnostic writes only. Keep validation, readback and errors.
import re
s88=bank.read_text()
for idx88,prefix88 in enumerate(['RyuJIT exact RX offset=', 'RyuJIT verified BRANCH26 relocations=', 'CoreCLR method token=', 'CoreCLR reader mask=']):
    pat88=r'fprintf\(output,\s*"'+re.escape(prefix88)+r'[^;]*;(?:(?:\s*if\(!alphaSync\(output\)\)svcExitProcess\(\);)|(?:\s*fflush\(output\);))?'
    def wrap88(m):
        return '''{
        static unsigned samples88;
        const unsigned sample88=__atomic_add_fetch(&samples88,1u,__ATOMIC_RELAXED);
        if(sample88<=8 || sample88%%256==0%s){
            %s
        }
    }'''%(' || status || passed!=allowed' if idx88==3 else '',m.group())
    s88,n88=re.subn(pat88,wrap88,s88)
    if n88!=1: raise ValueError((prefix88,n88))
bank.write_text(s88)
subprocess.check_call(['git','-C',str(r),'diff','--check'])
