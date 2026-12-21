
# Keep a minimum 128 MiB margin above the region reservation for other nxvm users.
for p90 in [journal87,*host.glob('*.cpp')]:
    s90=p90.read_text()
    if 'Waylith alpha089' in s90:
        p90.write_text(s90.replace('Waylith alpha089','Waylith alpha090'))
edit(vm87,'bytes == ((size_t)1536 << 20) ? ((size_t)1024 << 20) : (bytes / 2) & ~(PAGE - 1)',
     '!data_alias && bytes > ((size_t)1024 << 20) && bytes <= ((size_t)1536 << 20) ? bytes - ((size_t)128 << 20) : (bytes / 2) & ~(PAGE - 1)')
edit(core/'gc/gc.cpp','''            if (virtual_mem_limit >= ((size_t)1536 << 20) &&
                GCToOSInterface::GetPhysicalMemoryLimit(&restricted88) >= ((uint64_t)1536 << 20))
                region_cap88 = max(region_cap88, ((size_t)1280 << 20));''','''            if (GCToOSInterface::GetPhysicalMemoryLimit(&restricted88) >= ((uint64_t)1536 << 20))
            {
                size_t room90 = virtual_mem_limit - ((size_t)128 << 20);
                region_cap88 = max(region_cap88, min(room90, ((size_t)1280 << 20)));
            }''')
edit(gc89,'Alpha089 GC committed=', 'Alpha090 GC committed=')
edit(journal87,'n>=16384 && n%8==0','n>=17000')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
