
# Alpha089: expand the virtual arena and GC range together when possible.
for p89 in [journal87,*host.glob('*.cpp')]:
    s89=p89.read_text()
    if 'Waylith alpha088' in s89:
        p89.write_text(s89.replace('Waylith alpha088','Waylith alpha089'))
edit(vm87, '        p = aligned_alloc(PAGE, (size_t)1024 << 20);\n        if (p) backing_bytes = (size_t)1024 << 20;', '''        for (size_t mb89 = 1536; mb89 >= 1024; mb89 -= 512) {
            p = aligned_alloc(PAGE, mb89 << 20);
            if (p) { backing_bytes = mb89 << 20; break; }
        }''')
edit(vm87,'    virtmemLock();\n    for (size_t bytes = wanted; bytes >= minimum; bytes = (bytes / 2) & ~(PAGE - 1)) {','''    // Leave at least 512 MiB of stack address space outside the enlarged reservation.
    if (!data_alias && backing_bytes == ((size_t)1536 << 20) && stack_bytes >= ((size_t)2048 << 20))
        wanted = (size_t)1536 << 20;
    virtmemLock();
    for (size_t bytes = wanted; bytes >= minimum;
         bytes = bytes == ((size_t)1536 << 20) ? ((size_t)1024 << 20) : (bytes / 2) & ~(PAGE - 1)) {''')
edit(core/'gc/gc.cpp','            region_cap88 = max(region_cap88, ((size_t)768 << 20));','''            region_cap88 = max(region_cap88, ((size_t)768 << 20));
            if (virtual_mem_limit >= ((size_t)1536 << 20) &&
                GCToOSInterface::GetPhysicalMemoryLimit(&restricted88) >= ((uint64_t)1536 << 20))
                region_cap88 = max(region_cap88, ((size_t)1280 << 20));''')

# Under the existing nxvm mutex all pages before first89 are occupied.
# The common unmap path covers release, decommit and transaction rollback.
edit(vm87,'static size_t pool_pages, used_pages;', 'static size_t pool_pages, used_pages, first89;')
edit(vm87,'used_pages = 0;', 'used_pages = 0; first89 = 0;')
edit(vm87,'        memset(used + backing, 0, n);','''        memset(used + backing, 0, n);
        if (backing < first89) first89 = backing;''')
edit(vm87,'for (size_t i = first, cursor = 0;', 'for (size_t i = first, cursor = first89;')
edit(vm87,'        i += n; cursor += n;', '''        i += n; cursor += n;
        if (!protected_data) first89 = cursor;''')

# Increase method detail after the observed initial menu compilation window.
edit(journal87,'if(n>8 && n%256!=0)return true;', 'if(n>8 && n%256!=0 && !(i==0 && n>=16384 && n%8==0))return true;')
gc89=core/'gc/libnx/gcenv.libnx.cpp'
edit(gc89,'    if (nxvm_commit(address, PageSize(size))) return true;', '''    if (nxvm_commit(address, PageSize(size))) {
        static unsigned calls89;
        if (LibnxRuntimeDiagnostic && (__atomic_add_fetch(&calls89,1u,__ATOMIC_RELAXED)%256u)==0) {
            auto stats89 = nxvm_stats();
            char msg89[180];
            snprintf(msg89,sizeof(msg89),"Alpha089 GC committed=%zu reserved=%zu pool=%zu arena=%zu",
                     stats89.committed,stats89.reserved,stats89.capacity,nxvm_virtual_capacity());
            LibnxRuntimeDiagnostic(msg89);
        }
        return true;
    }''')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
