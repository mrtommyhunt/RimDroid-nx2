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
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include "mono-codeman-libnx.h"
extern int rd_nx_jit_publish_new(void*,size_t);
extern int rd_nx_jit_reader_acquire(void*,size_t,unsigned);
extern int rd_nx_jit_reader_release(void*);
extern int rd_nx_jit_try_free(JitAreaNode*);
extern unsigned rd_nx_staging_abi(void);
extern int rd_nx_managed_ready(void);
extern int rd_nx_static_only(void);
extern MonoMethod *rd_nx_probe_method(MonoImage*);
extern MonoMethod *rd_nx_stress_method(MonoImage*,const char*);
int rd_nx_probe_native_add(int a,int b){return a+b;}
static const char *tests[]={"Answer","Allocation","Collect","Exceptions","Generics","Reflection","Interop","Threading"};
static unsigned selected=0;
static int fd=-1;
static pthread_mutex_t log_lock=PTHREAD_MUTEX_INITIALIZER;
static bool init_started=false;
// Called by the runtime, including background threads. No console access here.
static bool durable(const char *line) {
    pthread_mutex_lock(&log_lock);
    bool ok=fd>=0;
    size_t len=strlen(line),off=0;
    while(ok && off<len) {
        ssize_t r=write(fd,line+off,len-off);
        if(r<=0)ok=false; else off+=(size_t)r;
    }
    if(ok && (len==0 || line[len-1]!='\n'))ok=write(fd,"\n",1)==1;
    if(ok)ok=fsync(fd)==0 && R_SUCCEEDED(fsdevCommitDevice("sdmc"));
    pthread_mutex_unlock(&log_lock);
    return ok;
}
void rd_nx_stage(const char *line) {
    if(!durable(line))abort();
}
static void report(const char *fmt, ...) {
    char line[512]; va_list ap; va_start(ap,fmt);
    int n=vsnprintf(line,sizeof(line),fmt,ap); va_end(ap);
    if(n<0)return;
    printf("%s",line); consoleUpdate(NULL);
    if(fd>=0 && !durable(line)) {
        if(init_started)abort();
        close(fd);fd=-1;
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
static bool select_test(void) {
    PadState pad; padConfigureInput(1,HidNpadStyleSet_NpadStandard); padInitializeDefault(&pad);
    report("Selected: %s (Left/Right select, A run, + exit)\n",tests[selected]);
    while(appletMainLoop()){
        padUpdate(&pad); u64 keys=padGetButtonsDown(&pad);
        if(keys&HidNpadButton_Plus)return false;
        if(keys&HidNpadButton_A)return true;
        if(keys&(HidNpadButton_Left|HidNpadButton_Right)){
            selected=(selected+((keys&HidNpadButton_Right)?1:7))%8;
            report("Selected: %s\n",tests[selected]);
        }
        consoleUpdate(NULL);
    }
    return false;
}
static void open_log(void) {
    char path[96];
    for(unsigned i=0;i<100;i++) {
        snprintf(path,sizeof(path),"sdmc:/rimdroid-nx2-v011-%02u.txt",i);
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
    report("RimDroid-NX2 v0.0.11 static AOT managed compatibility experiment\n");
    report("Source-rebuilt Mono .NET 9; NOT Unity Mono.\nLeft/Right: select test; A: run once; +: exit\n");
    report("Full source allocator marker: %u\n",rd_nx_staging_abi());
    char *build=mono_get_runtime_build_info();report("Runtime: %s\n",build?build:"unknown");if(build)mono_free(build);
    if(fd<0||rd_nx_staging_abi()!=11||!select_test())goto done;
    if(!gate()){
        report("MONO BLOCKED: unexpected JIT backend.\nNo managed code executed.\n");
        goto finish;
    }
    bool files=required("sdmc:/rimdroid-nx2-v011/config.ini");
    files=required("sdmc:/rimdroid-nx2-v011/Probe.dll")&&files;
    files=required("sdmc:/rimdroid-nx2-v011/Stress.dll")&&files;
    files=required("sdmc:/rimdroid-nx2-v011/lib_net9.0/System.Private.CoreLib.dll")&&files;
    files=required("sdmc:/rimdroid-nx2-v011/framework_net9.0/System.Runtime.dll")&&files;
    files=required("sdmc:/rimdroid-nx2-v011/etc/icudt77l.dat")&&files;
    if(!files){report("MONO BLOCKED: runtime dependencies missing.\nNo managed code executed.\n");goto finish;}
    report("Stage: dependency presence check PASS (not assembly load).\n");
    if(fd<0)goto finish;
    report("Stage: setting AOT+interpreter mode (no managed initialization).\n");
    mono_jit_set_aot_mode(MONO_AOT_MODE_INTERP);
    register_aot_modules();
    report("Static AOT registration: PASS (not assembly load or execution).\n");
    if(fd<0 || !rd_nx_managed_ready()){
        report("MONO BLOCKED: static-only policy or logging gate failed.\nNo managed code executed.\n");
        goto finish;
    }
    if(!rd_nx_static_only())goto finish;
    report("Static-only guard armed: no dynamic executable allocation, publication or mutation allowed.\n");
    if(fd<0)goto finish;
    init_started=true;
    if(chdir("sdmc:/rimdroid-nx2-v011")!=0){
        report("Working directory FAIL errno=%d\n",errno);goto finish;
    }
    report("Stage: working directory set; initializing upstream runtime support.\n");
    if(!application_initialize("config.ini")){
        report("Runtime support initialization FAIL\n");goto finish;
    }
    report("Runtime support initialization PASS; configuring Mono loader.\n");
    application_configure_mono();
    report("Mono loader configuration returned.\n");
    report("Starting real mono_jit_init (AOT+interpreter).\n");
    MonoDomain *domain=mono_jit_init("rimdroid-v011");
    if(!domain){report("Mono initialization FAIL\n");goto finish;}
    report("Mono initialization PASS\n");
    char *version=mono_get_runtime_build_info();
    report("Runtime: %s\n",version?version:"(unknown)");
    if(version)mono_free(version);
    report("Stage: opening %s for %s.\n",selected?"Stress.dll":"Probe.dll",tests[selected]);
    MonoAssembly *assembly=mono_domain_assembly_open(domain,selected?"Stress.dll":"Probe.dll");
    if(!assembly){report("Assembly load FAIL\n");goto cleanup;}
    MonoImage *image=mono_assembly_get_image(assembly);
    MonoMethod *m=selected?rd_nx_stress_method(image,tests[selected]):rd_nx_probe_method(image);
    if(!m){report("Probe resolution FAIL; no managed invocation.\n");goto cleanup;}
    MonoObject *exc=NULL;
    report("Invoking managed %s via mono_runtime_invoke\n",tests[selected]);
    MonoObject *value=mono_runtime_invoke(m,NULL,NULL,&exc);
    if(exc){
        MonoClass *ec=mono_object_get_class(exc);
        report("Managed exception: %s.%s\n",ec?mono_class_get_namespace(ec):"?",ec?mono_class_get_name(ec):"?");
        if(selected==7){report("Thread state uncertain; stopping without cleanup.\n");abort();}
        goto cleanup;
    }
    if(!value || mono_object_get_class(value)!=mono_get_int32_class()){
        report("Managed return FAIL: not boxed System.Int32\n");if(selected==7)abort();goto cleanup;
    }
    void *unboxed=mono_object_unbox(value);
    if(!unboxed){report("Managed unbox FAIL\n");if(selected==7)abort();goto cleanup;}
    int32_t actual=0;
    memcpy(&actual,unboxed,sizeof(actual));
    report("Managed %s: %s (%d, expected 42)\n",tests[selected],actual==42?"PASS":"FAIL",(int)actual);
    if(selected==7 && actual!=42){report("Thread result uncertain; stopping without cleanup.\n");abort();}
    if(actual==42)report("GENUINE MANAGED INVOCATION PASS\n");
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
    pthread_mutex_lock(&log_lock);
    if(fd>=0){close(fd);fd=-1;fsdevCommitDevice("sdmc");}
    pthread_mutex_unlock(&log_lock);
    console_dispose();return 0;
}

