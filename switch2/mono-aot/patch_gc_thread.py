#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import sys
root=Path(sys.argv[1]); own=Path(__file__).parent
base=root/'src/mono/mono'
for f in [base/"utils/mono-mmap-libnx.c",base/"utils/mono-threads-posix.c"]:
    f.write_text("#include <stdio.h>\n"+f.read_text())
def rep(p,old,new):
    t=p.read_text()
    assert t.count(old)==1,(p,old,t.count(old))
    p.write_text(t.replace(old,new,1))
p=base/'utils/mono-mmap-libnx.c'
# This runs after the unchanged v011 guards are injected.
rep(p,'static pthread_mutex_t page_table_lock = PTHREAD_MUTEX_INITIALIZER;',
    'static pthread_mutex_t page_table_lock = PTHREAD_MUTEX_INITIALIZER;\n'+(own/'gc_barrier.inc').read_text())
rep(p,'if (flags & (MONO_MMAP_EXEC|MONO_MMAP_JIT)) rd_nx_block("BLOCKED: executable mprotect");',
    '''rd_barrier_log("mono_mprotect (generic)",addr,length,flags,__builtin_return_address(0));
    if (flags & (MONO_MMAP_EXEC|MONO_MMAP_JIT)) rd_nx_block("BLOCKED: executable mprotect");''')
p=base/'utils/mono-threads-posix.c'
rep(p,'g_assert (memory_barrier_process_wide_helper_page);',
    '''g_assert (memory_barrier_process_wide_helper_page);
        extern void rd_nx_gc_barrier_register(void*,size_t);
        rd_nx_gc_barrier_register(memory_barrier_process_wide_helper_page,mono_pagesize());''')
for flag in ('MONO_MMAP_READ | MONO_MMAP_WRITE','MONO_MMAP_NONE'):
    old=f'status = mono_mprotect (memory_barrier_process_wide_helper_page, mono_pagesize (), {flag});'
    rep(p,old,f'''#if defined(HOST_LIBNX)
    extern int rd_nx_gc_barrier_protect(void*,size_t,int);
    status = rd_nx_gc_barrier_protect(memory_barrier_process_wide_helper_page,mono_pagesize(),{flag});
#else
    {old}
#endif''')
rep(p,'res = mono_gc_pthread_create (&thread, &attr, (gpointer (*)(gpointer)) thread_fn, thread_data);',
    '''#if defined(HOST_LIBNX)
    extern void rd_nx_stage(const char*);
    rd_nx_stage("mono thread platform: before mono_gc_pthread_create");
#endif
    res = mono_gc_pthread_create (&thread, &attr, (gpointer (*)(gpointer)) thread_fn, thread_data);
#if defined(HOST_LIBNX)
    char rd_line[100];
    snprintf(rd_line,sizeof(rd_line),"mono thread platform: create result=%d stack=%zu",res,(size_t)set_stack_size);
    rd_nx_stage(rd_line);
#endif''')
p=base/'mini/aot-runtime.c'
old='return mono_create_ftnptr_malloc ((guint8 *)load_function_full (amodule, name, out_tinfo));'
rep(p,old,'''#if HOST_LIBNX
    gpointer rd_code=mono_create_ftnptr_malloc ((guint8 *)load_function_full (amodule, name, out_tinfo));
    char rd_line[256];
    snprintf(rd_line,sizeof(rd_line),"AOT trampoline resolved: %s code=%p",name,rd_code);
    rd_nx_stage(rd_line);
    if(!rd_code)rd_nx_block("BLOCKED: null AOT trampoline");
    return rd_code;
#else
    '''+old+'''
#endif''')
