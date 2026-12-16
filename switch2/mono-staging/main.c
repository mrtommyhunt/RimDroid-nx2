// SPDX-License-Identifier: GPL-3.0-or-later
// Genuine Mono-linked diagnostic; managed execution deliberately gated.
#include "core.h"
#include "mono-codeman-libnx.h"
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
extern unsigned rd_nx_staging_abi(void);
extern int rd_nx_jit_publish_new(void *,size_t);
static int fd=-1;
static void note(const char *fmt,...) {
    char buf[384]; va_list ap;va_start(ap,fmt);int n=vsnprintf(buf,sizeof(buf),fmt,ap);va_end(ap);
    if(n<0)return;
    printf("%s",buf);consoleUpdate(NULL);
    if(fd>=0){size_t l=strnlen(buf,sizeof(buf));if(write(fd,buf,l)!=(ssize_t)l){close(fd);fd=-1;}else{fsync(fd);fsdevCommitDevice("sdmc");}}
}
static bool wait_key(void) {
    PadState pad;padConfigureInput(1,HidNpadStyleSet_NpadStandard);padInitializeDefault(&pad);
    while(appletMainLoop()){padUpdate(&pad);u64 b=padGetButtonsDown(&pad);if(b&HidNpadButton_Plus)return false;if(b&HidNpadButton_A)return true;consoleUpdate(NULL);}
    return false;
}
static bool probe(void) {
    JitAreaNode *a=nx_jit_new(4096);
    if(!a){note("Actual Mono allocator create: FAIL\n");return false;}
    note("Actual Mono allocator create: PASS, backend=%d\n",(int)a->nativeJit.type);
    unsigned char *w=jitGetRwAddr(&a->nativeJit),*x=jitGetRxAddr(&a->nativeJit);
    const uint32_t code[]={0x52800540,0xd65f03c0}; // mov w0,#42; ret
    const uint32_t code2[]={0x52800560,0xd65f03c0}; // mov w0,#43; ret
    bool ok=false;
    memcpy(w,code,sizeof(code));
    memcpy(w+64,code2,sizeof(code2)); // deliberately stage an adjacent but unpublished function
    int rc=rd_nx_jit_publish_new(w,sizeof(code));
    note("Exact range #1 publish: %d\n",rc);
    if(rc)goto done;
    uint32_t untouched=0xffffffff;memcpy(&untouched,x+64,4);
    note("Unpublished neighbour stays zero: %s\n",untouched==0?"PASS":"FAIL");
    if(untouched)goto done;
    note("Calling published function #1\n");
    int (*f)(void)=(int(*)(void))x;
    int v=f();note("Published function #1: %d (expected 42)\n",v);if(v!=42)goto done;
    rc=rd_nx_jit_publish_new(w+64,sizeof(code2));note("Exact range #2 publish: %d\n",rc);if(rc)goto done;
    note("Calling published function #2\n");
    int (*g)(void)=(int(*)(void))(x+64);
    v=g();note("Published function #2: %d (expected 43)\n",v);if(v!=43)goto done;
    memcpy(w,code2,sizeof(code2));
    rc=rd_nx_jit_publish_new(w,sizeof(code2));note("Live-code overwrite rejected: %s (%d)\n",rc==-3?"PASS":"FAIL",rc);if(rc!=-3)goto done;
    v=f();note("Existing RX unchanged: %d (expected 42)\n",v);if(v!=42)goto done;
    rc=rd_nx_jit_publish_new(w+4092,8);note("Out-of-bounds rejected: %s (%d)\n",rc==-2?"PASS":"FAIL",rc);ok=rc==-2;
done:
    note("Closing actual Mono allocator mapping\n");nx_jit_free(a);
    note("Allocator close returned\n");return ok;
}
int main(void) {
    console_ensure_init();
    char path[96];for(unsigned i=0;i<100;i++){snprintf(path,sizeof(path),"sdmc:/rimdroid-nx2-v005-%02u.txt",i);fd=open(path,O_CREAT|O_EXCL|O_WRONLY,0600);if(fd>=0||errno!=EEXIST)break;}
    note("RimDroid-NX2 v0.0.5 Mono staging experiment\n");
    if(fd>=0)note("Log: %s\n",path);
    note("Source-built allocator marker: %u\n",rd_nx_staging_abi());
    // Calling version API is genuine linked runtime evidence, not managed execution.
    char *v=mono_get_runtime_build_info();note("Linked Mono runtime: %s\n",v?v:"unknown");if(v)mono_free(v);
    note("A: run bounded actual allocator probe; +: exit\n");
    if(fd>=0&&rd_nx_staging_abi()==5&&wait_key()){
        bool ok=probe();note("Mono allocator diagnostic: %s\n",ok?"PASS":"FAIL");
        note("MANAGED BLOCKED: live patch and cross-thread entry not audited.\nNo managed code executed.\n");
        note("Press + to exit.\n");while(wait_key()){}
    }
    note("Diagnostics exit requested.\n");if(fd>=0){close(fd);fsdevCommitDevice("sdmc");}console_dispose();return 0;
}
