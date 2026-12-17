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
        snprintf(path,sizeof(path),"sdmc:/rimdroid-nx2-v007-%02u.txt",i);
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

// This is a native fixture, NOT a managed method. Only two known instructions.
// The reader and publisher communicate using release/acquire atomics and the
// allocator lock. No generated code runs without a successful reader lease.
typedef struct {
    atomic_int stage; // 0 start, 1 ready, 2 published, 3 leased, 4 call, 5 done, -1 stop
    void *rx;
    unsigned core;
    int before, acquire_rc, release_rc, result;
    unsigned observed_core;
} Cross;
static bool await_stage(Cross *x,int target) {
    for(unsigned i=0;i<5000;i++){
        int v=atomic_load_explicit(&x->stage,memory_order_acquire);
        if(v==target)return true;
        if(v<0)return false;
        svcSleepThread(1000000);
    }
    return false;
}
static void reader(void *arg) {
    Cross *x=arg;
    x->before=rd_nx_jit_reader_acquire(x->rx,8,x->core);
    if(x->before==0){rd_nx_jit_reader_release(x->rx);atomic_store_explicit(&x->stage,-1,memory_order_release);return;}
    atomic_store_explicit(&x->stage,1,memory_order_release);
    if(!await_stage(x,2))return;
    x->acquire_rc=rd_nx_jit_reader_acquire(x->rx,8,x->core);
    if(x->acquire_rc){atomic_store_explicit(&x->stage,-1,memory_order_release);return;}
    x->observed_core=svcGetCurrentProcessorNumber();
    atomic_store_explicit(&x->stage,3,memory_order_release);
    if(await_stage(x,4)){
        int (*call)(void)=(int(*)(void))x->rx;
        if(svcGetCurrentProcessorNumber()==x->core)x->result=call();
    }
    x->release_rc=rd_nx_jit_reader_release(x->rx);
    atomic_store_explicit(&x->stage,5,memory_order_release);
}
static bool cross_probe(void) {
    s32 preferred=-1;u64 original=0,allowed=0;
    Handle self=threadGetCurHandle();
    unsigned publisher=svcGetCurrentProcessorNumber(),target=32;
    Result rc=svcGetThreadCoreMask(&preferred,&original,self);
    report("Publisher original affinity: rc=0x%x mask=0x%llx preferred=%d core=%u\n",(unsigned)rc,(unsigned long long)original,(int)preferred,publisher);
    if(R_FAILED(rc)||publisher>=32||preferred<0||preferred>=32||original>UINT32_MAX||!(original&(1ULL<<publisher)))return false;
    rc=svcGetInfo(&allowed,InfoType_CoreMask,CUR_PROCESS_HANDLE,0);
    report("Process allowed cores: rc=0x%x mask=0x%llx\n",(unsigned)rc,(unsigned long long)allowed);
    if(R_FAILED(rc))return false;
    // SDK threadCreate documents cores 0..3; do not guess other core IDs.
    for(unsigned i=0;i<4;i++)if(i!=publisher&&(allowed&(1ULL<<i))){target=i;break;}
    if(target==32){report("Cross-core SKIP: no permitted alternative core\n");return false;}
    rc=svcSetThreadCoreMask(self,(s32)publisher,1u<<publisher);
    report("Pin publisher core %u: 0x%x\n",publisher,(unsigned)rc);
    if(R_FAILED(rc))return false;
    bool ok=false,created=false,started=false;
    Thread t={0};JitAreaNode *a=NULL;Cross x={.core=target,.before=-99,.acquire_rc=-99,.release_rc=-99,.result=-99};
    atomic_init(&x.stage,0);
    s32 pinned=-1;u64 pinmask=0;
    if(R_FAILED(svcGetThreadCoreMask(&pinned,&pinmask,self))||pinmask!=(1ULL<<publisher)||svcGetCurrentProcessorNumber()!=publisher)goto done;
    a=nx_jit_new(4096);
    if(!a){report("Actual Mono allocator create FAIL\n");goto done;}
    report("Actual Mono allocator create PASS\n");
    unsigned char *w=jitGetRwAddr(&a->nativeJit);x.rx=jitGetRxAddr(&a->nativeJit);
    rc=threadCreate(&t,reader,&x,NULL,0x10000,0x2c,(int)target);
    report("Reader create core %u: 0x%x\n",target,(unsigned)rc);
    if(R_FAILED(rc))goto done;
    created=true;
    rc=svcSetThreadCoreMask(t.handle,(s32)target,1u<<target);
    report("Pin reader core %u: 0x%x\n",target,(unsigned)rc);
    if(R_FAILED(rc))goto done;
    rc=threadStart(&t);report("Reader start: 0x%x\n",(unsigned)rc);
    if(R_FAILED(rc))goto done;
    started=true;
    if(!await_stage(&x,1))goto done;
    report("Reader unpublished range rejected: %d (expected -3)\n",x.before);
    if(x.before!=-3||fd<0)goto done;
    const uint32_t code[]={0x52800220,0xd65f03c0}; // mov w0,#17; ret
    memcpy(w,code,sizeof(code));
    int pub=rd_nx_jit_publish_new(w,sizeof(code));
    report("Exact range publication on core %u: %d\n",svcGetCurrentProcessorNumber(),pub);
    if(pub||svcGetCurrentProcessorNumber()!=publisher||fd<0)goto done;
    atomic_store_explicit(&x.stage,2,memory_order_release);
    if(!await_stage(&x,3))goto done;
    report("Reader lease / invalidate: %d on core %u\n",x.acquire_rc,x.observed_core);
    if(x.acquire_rc||x.observed_core!=target||x.observed_core==publisher)goto done;
    // While reader holds lease, neither an unrelated range publish nor close may proceed.
    memcpy(w+64,code,sizeof(code));
    int busy=rd_nx_jit_publish_new(w+64,sizeof(code));
    report("Publish with live reader rejected: %d (expected -5)\n",busy);
    if(busy!=-5)goto done;
    busy=rd_nx_jit_try_free(a);
    report("Close with live reader rejected: %d (expected -5)\n",busy);
    if(busy==0){a=NULL;goto done;} // would indicate a serious unexpected implementation failure
    if(busy!=-5||fd<0)goto done;
    report("Allowing pinned reader to call known native RX fixture\n");
    atomic_store_explicit(&x.stage,4,memory_order_release);
    if(!await_stage(&x,5))goto done;
    report("Native reader returned %d (expected 17), lease release %d\n",x.result,x.release_rc);
    if(x.result!=17||x.release_rc)goto done;
    ok=true;
done:
    if(started){
        if(!ok)atomic_store_explicit(&x.stage,-1,memory_order_release);
        // Reader waits are bounded; never release a mapping or stack until joined.
        rc=threadWaitForExit(&t);
        report("Reader joined: 0x%x\n",(unsigned)rc);
        if(R_FAILED(rc)){report("FATAL: reader lifetime unknown; not closing mapping\n");abort();}
    }
    if(created){
        rc=threadClose(&t);report("Reader thread close: 0x%x\n",(unsigned)rc);
        if(R_FAILED(rc))ok=false;
    }
    if(a){
        if(ok){
            int duplicate=rd_nx_jit_publish_new(jitGetRwAddr(&a->nativeJit),8);
            report("Published range overwrite rejected: %d (expected -3)\n",duplicate);
            ok=duplicate==-3;
        }
        int released=rd_nx_jit_try_free(a);report("Mapping close after join: %d\n",released);
        if(released){report("FATAL: mapping lifetime unknown\n");abort();}
    }
    rc=svcSetThreadCoreMask(self,preferred,(u32)original);
    report("Publisher affinity restored: 0x%x\n",(unsigned)rc);
    if(R_FAILED(rc))ok=false;
    s32 restored=-1;u64 restored_mask=0;
    rc=svcGetThreadCoreMask(&restored,&restored_mask,self);
    report("Restored affinity verification: rc=0x%x mask=0x%llx preferred=%d\n",(unsigned)rc,(unsigned long long)restored_mask,(int)restored);
    if(R_FAILED(rc)||restored_mask!=original||restored!=preferred)ok=false;
    return ok;
}

int main(void) {
    console_ensure_init(); open_log();
    report("RimDroid-NX2 v0.0.7 cross-thread publication diagnostic\n");
    report("Source-rebuilt Mono .NET 9; NOT Unity Mono.\nA: bounded cross-core native reader test; +: exit\n");
    report("Full source allocator marker: %u\n",rd_nx_staging_abi());
    char *build=mono_get_runtime_build_info();report("Runtime: %s\n",build?build:"unknown");if(build)mono_free(build);
    if(fd<0||rd_nx_staging_abi()!=7||!wait_for_user())goto done;
    if(!gate()){
        report("MONO BLOCKED: unexpected JIT backend.\nNo managed code executed.\n");
        goto finish;
    }
    bool files=required("sdmc:/rimdroid-nx2-v007/config.ini");
    files=required("sdmc:/rimdroid-nx2-v007/Probe.dll")&&files;
    files=required("sdmc:/rimdroid-nx2-v007/lib_net9.0/System.Private.CoreLib.dll")&&files;
    files=required("sdmc:/rimdroid-nx2-v007/framework_net9.0/System.Runtime.dll")&&files;
    files=required("sdmc:/rimdroid-nx2-v007/etc/icudt77l.dat")&&files;
    if(!files){report("MONO BLOCKED: runtime dependencies missing.\nNo managed code executed.\n");goto finish;}
    report("Stage: dependency presence check PASS (not assembly load).\n");
    bool cross=fd>=0 && cross_probe();
    report("Cross-thread NATIVE diagnostic: %s\n",cross?"PASS":"FAIL/SKIP");
    if(!cross||fd<0 || !rd_nx_managed_ready()){
        report("MONO BLOCKED: Mono-wide reader entry coverage and mapping lifetime remain unaudited.\nNo managed code executed.\n");
        goto finish;
    }
    report("Stage: initializing upstream runtime support.\n");
    if(!application_initialize("sdmc:/rimdroid-nx2-v007/config.ini")){
        report("Runtime support initialization FAIL\n");goto finish;
    }
    mono_jit_set_aot_mode(MONO_AOT_MODE_INTERP_ONLY);
    application_configure_mono();
    report("Starting real mono_jit_init (interpreter-only).\n");
    MonoDomain *domain=mono_jit_init("rimdroid-v007");
    if(!domain){report("Mono initialization FAIL\n");goto finish;}
    report("Mono initialization PASS\n");
    char *version=mono_get_runtime_build_info();
    report("Runtime: %s\n",version?version:"(unknown)");
    if(version)mono_free(version);
    MonoAssembly *assembly=mono_domain_assembly_open(domain,"sdmc:/rimdroid-nx2-v007/Probe.dll");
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
