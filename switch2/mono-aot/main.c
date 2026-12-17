// SPDX-License-Identifier: GPL-3.0-or-later
// Original diagnostic host, built against the licensed mono-nx SDK.
#include "core.h"
#include <switch/kernel/jit.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <stdarg.h>

#include <sys/stat.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include "mono-codeman-libnx.h"
extern int rd_nx_jit_publish_new(void*,size_t);
extern int rd_nx_jit_reader_acquire(void*,size_t,unsigned);
extern int rd_nx_jit_reader_release(void*);
extern int rd_nx_jit_try_free(JitAreaNode*);
extern unsigned rd_nx_staging_abi(void);
extern int rd_nx_managed_ready(void);
static int fd=-1;
static void report(const char *fmt, ...) {
    char line[512]; va_list ap; va_start(ap,fmt);
    int n=vsnprintf(line,sizeof(line),fmt,ap); va_end(ap);
    if(n<0)return;
    printf("%s",line); consoleUpdate(NULL);
    if(fd>=0) {
        size_t len=strnlen(line,sizeof(line)); size_t off=0;
        while(off<len) {
            ssize_t r=write(fd,line+off,len-off);
            if(r<=0){close(fd);fd=-1;break;} off+=(size_t)r;
        }
        if(fd>=0 && (fsync(fd)!=0 || R_FAILED(fsdevCommitDevice("sdmc")))) { close(fd);fd=-1; }
    }
}
static bool wait_for_user(void) {
    PadState pad; padConfigureInput(1,HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&pad);
    while(appletMainLoop()){
        padUpdate(&pad); u64 keys=padGetButtonsDown(&pad);
        if(keys&HidNpadButton_Plus) return false;
        if(keys&HidNpadButton_A)return true;
        consoleUpdate(NULL);
    } return false;
}
static void open_log(void) {
    char path[96];
    for(unsigned i=0;i<100;i++) {
        snprintf(path,sizeof(path),"sdmc:/rimdroid-nx2-v008-%02u.txt",i);
        fd=open(path,O_CREAT|O_EXCL|O_WRONLY,0600);
        if(fd>=0){report("Log: %s\n",path);return;}
        if(errno!=EEXIST)break;
    }
    report("Log unavailable; managed test disabled.\n");
}
static bool gate(void) {
    Jit j={0}; Result rc=jitCreate(&j,4096);
    report("SDK jitCreate: 0x%x\n",(unsigned)rc);
    if(R_FAILED(rc))return false;
    bool compatible=j.type==JitType_SetProcessMemoryPermission;
    report("JIT type=%d (expected staging 0)\n",(int)j.type);
    rc=jitClose(&j);report("SDK jitClose: 0x%x\n",(unsigned)rc);
    return compatible&&R_SUCCEEDED(rc);
}
static bool required(const char *path) {
    struct stat st;
    bool ok=stat(path,&st)==0 && S_ISREG(st.st_mode) && st.st_size>0;
    report("Dependency %s: %s\n",path,ok?"present":"MISSING");
    return ok;
}


static void register_aot_modules(void) {
#define RD_REGISTER(sym, name) do { \
    extern void *sym; \
    report("Registering static AOT module %s\n", name); \
    mono_aot_register_module(sym); \
    report("Static module registration returned: %s\n", name); \
} while(0)
#include "rd_aot_modules.h"
#undef RD_REGISTER
}

int main(void) {
    console_ensure_init(); open_log();
    report("RimDroid-NX2 v0.0.8 AOT trampoline registration diagnostic\n");
    report("Source-rebuilt Mono .NET 9; NOT Unity Mono.\nA: verify dependencies and register static AOT modules; +: exit\n");
    report("Full source allocator marker: %u\n",rd_nx_staging_abi());
    char *build=mono_get_runtime_build_info();report("Runtime: %s\n",build?build:"unknown");if(build)mono_free(build);
    if(fd<0||rd_nx_staging_abi()!=8||!wait_for_user())goto done;
    if(!gate()){
        report("MONO BLOCKED: unexpected JIT backend.\nNo managed code executed.\n");
        goto finish;
    }
    bool files=required("sdmc:/rimdroid-nx2-v008/config.ini");
    files=required("sdmc:/rimdroid-nx2-v008/Probe.dll")&&files;
    files=required("sdmc:/rimdroid-nx2-v008/lib_net9.0/System.Private.CoreLib.dll")&&files;
    files=required("sdmc:/rimdroid-nx2-v008/framework_net9.0/System.Runtime.dll")&&files;
    files=required("sdmc:/rimdroid-nx2-v008/etc/icudt77l.dat")&&files;
    if(!files){report("MONO BLOCKED: runtime dependencies missing.\nNo managed code executed.\n");goto finish;}
    report("Stage: dependency presence check PASS (not assembly load).\n");
    if(fd<0)goto finish;
    report("Stage: setting AOT+interpreter mode (no managed initialization).\n");
    mono_jit_set_aot_mode(MONO_AOT_MODE_INTERP);
    register_aot_modules();
    report("Static AOT registration: PASS (not assembly load or execution).\n");
    if(fd<0 || !rd_nx_managed_ready()){
        report("MONO BLOCKED: AOT module load/complete trampoline coverage and safe runtime init remain unverified.\nNo managed code executed.\n");
        goto finish;
    }
    report("Stage: initializing upstream runtime support.\n");
    if(!application_initialize("sdmc:/rimdroid-nx2-v008/config.ini")){
        report("Runtime support initialization FAIL\n");goto finish;
    }
    application_configure_mono();
    report("Starting real mono_jit_init (AOT+interpreter).\n");
    MonoDomain *domain=mono_jit_init("rimdroid-v008");
    if(!domain){report("Mono initialization FAIL\n");goto finish;}
    report("Mono initialization PASS\n");
    char *version=mono_get_runtime_build_info();
    report("Runtime: %s\n",version?version:"(unknown)");
    if(version)mono_free(version);
    MonoAssembly *assembly=mono_domain_assembly_open(domain,"sdmc:/rimdroid-nx2-v008/Probe.dll");
    if(!assembly){report("Assembly load FAIL\n");goto cleanup;}
    MonoImage *image=mono_assembly_get_image(assembly);
    MonoClass *klass=image?mono_class_from_name(image,"RimDroidNX2","Probe"):NULL;
    if(!klass){report("Class resolution FAIL\n");goto cleanup;}
    report("Original managed assembly/class load PASS\n");
    const char *methods[]={"Answer"};
    for(unsigned i=0;i<sizeof(methods)/sizeof(methods[0]);i++){
        MonoMethod *m=mono_class_get_method_from_name(klass,methods[i],0);
        MonoObject *exc=NULL;
        report("Invoking managed %s\n",methods[i]);
        MonoObject *value=m?mono_runtime_invoke(m,NULL,NULL,&exc):NULL;
        if(!value||exc){report("Managed %s FAIL (missing method/exception)\n",methods[i]);break;}
        int actual=*(int*)mono_object_unbox(value);
        report("Managed %s: %s (%d, expected 42)\n",methods[i],actual==42?"PASS":"FAIL",actual);
        if(actual!=42)break;
        report("GENUINE MANAGED INVOCATION PASS\n");
    }
cleanup:
    report("Calling mono_jit_cleanup\n"); mono_jit_cleanup(domain);
    report("Mono cleanup returned\n");
    // Upstream port releases its heap and JIT mappings; no second runtime init.
    application_terminate();
    console_ensure_init();
finish:
    report("Press + to exit; use a fresh homebrew process before relaunch.\n");
    while(wait_for_user()){}
done:
    report("Diagnostics exit requested.\n");
    if(fd>=0){close(fd);fsdevCommitDevice("sdmc");}
    console_dispose();return 0;
}
