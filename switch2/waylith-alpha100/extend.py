
for p100 in [journal87,*host.glob('*.cpp')]:
    s100=p100.read_text()
    if 'Waylith alpha099' in s100:
        p100.write_text(s100.replace('Waylith alpha099','Waylith alpha100'))

# Probe finer steps on fragmented boots. Keep the existing physical backing,
# initial request, lower fallback, stack margin and region limits.
edit(vm87,'? bytes - ((size_t)128 << 20) : (bytes / 2)', '? bytes - ((size_t)32 << 20) : (bytes / 2)')
# Publish the actual region range selected by CoreCLR, separately from
# physical capacity. Do not feed this value back into region selection.
a100='        gc_heap::regions_range = min(gc_heap::regions_range, region_cap88);'
edit(core/'gc/gc.cpp',a100,a100+'''
#if defined(TARGET_LIBNX) && defined(HOST_ARM64) && !defined(BUILD_AS_STANDALONE)
        ::WaylithRegion100(gc_heap::regions_range);
#endif''')
decl100='''
#if defined(TARGET_LIBNX) && defined(HOST_ARM64) && !defined(BUILD_AS_STANDALONE)
extern "C" void WaylithRegion100(unsigned long long);
#endif
'''
gc100=core/'gc/gc.cpp'
gc100.write_text(decl100+gc100.read_text())
edit(gc89,'uint64_t GCToOSInterface::GetPhysicalMemoryLimit(bool* restricted)',r'''
static uint64_t range100;
extern "C" void WaylithRegion100(unsigned long long bytes){
    __atomic_store_n(&range100,(uint64_t)bytes,__ATOMIC_RELAXED);
    if(LibnxRuntimeDiagnostic){
        char line[144];
        snprintf(line,sizeof(line),"Alpha100 GC region=%llu arena=%zu pool=%zu",bytes,
                 nxvm_virtual_capacity(),nxvm_stats().capacity);
        LibnxRuntimeDiagnostic(line);
    }
}
extern "C" void WaylithWorld100(const char* type,const char* method){
    if(!LibnxRuntimeDiagnostic)return;
    auto stats=nxvm_stats();
    char line[220];
    snprintf(line,sizeof(line),"Alpha100 compiling %.64s::%.56s committed=%zu reserved=%zu",
             type,method,stats.committed,stats.reserved);
    LibnxRuntimeDiagnostic(line);
}
uint64_t GCToOSInterface::GetPhysicalMemoryLimit(bool* restricted)''')
edit(gc89,'    uint64_t capacity = stats.capacity;', '''    uint64_t capacity = stats.capacity;
    uint64_t region100=__atomic_load_n(&range100,__ATOMIC_RELAXED);
    if(region100 && region100<capacity)capacity=region100;''')
jit95.write_text('''
#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)
extern "C" void WaylithWorld100(const char*,const char*);
#endif
'''+jit95.read_text())
a100='            const char* name95=ftn->GetName();'
edit(jit95,a100,a100+'''
            if(type95 && name95 && !strcmp(module95,"Assembly-CSharp") &&
               (!strcmp(type95,"MapGenerator") || !strcmp(type95,"WorldGenerator") ||
                !strcmp(type95,"Game") || !strcmp(type95,"GameInitData") ||
                (!strncmp(type95,"GenStep",7) && !strncmp(name95,"Generate",8))))
                ::WaylithWorld100(type95,name95);''')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
