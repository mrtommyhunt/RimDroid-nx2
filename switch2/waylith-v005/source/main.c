// SPDX-License-Identifier: GPL-3.0-or-later
// Original bounded image-mapping and PAL capability diagnostic, not CoreCLR.
#include <switch.h>
#include <kaihen.h>
#include <switch/arm/cache.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

enum { PAGE = 4096, PAGES = 3, SIZE = PAGE * PAGES };
static FILE *logfile;
static void note(const char *fmt, ...) {
    va_list a;
    va_start(a,fmt);
    vprintf(fmt,a);
    va_end(a);
    putchar('\n');
    if (logfile) {
        va_start(a,fmt);
        vfprintf(logfile,fmt,a);
        va_end(a);
        fputc('\n',logfile);
        fflush(logfile);
    }
    consoleUpdate(NULL);
}
static void persist(void) {
    if (logfile) { fflush(logfile); fsync(fileno(logfile)); }
}
// Never touch or recycle backing when mapping ownership is uncertain.
static void stop_process(void) {
    note("BLOCKED: mapping ownership uncertain; no backing free; exiting process.");
    persist();
    svcExitProcess();
    abort();
}
static bool query_page(const char *label, const void *p, u32 perm, bool heap) {
    MemoryInfo m={0}; u32 pi=0;
    uintptr_t address=(uintptr_t)p;
    Result rc=svcQueryMemory(&m,&pi,address);
    note("%s query rc=0x%x type=0x%x perm=0x%x attr=0x%x",label,rc,m.type,m.perm,m.attr);
    return R_SUCCEEDED(rc) && m.addr<=address && address-m.addr<=m.size &&
        PAGE<=m.size-(address-m.addr) && m.perm==perm &&
        (!heap || (m.type==MemType_Heap && m.attr==0));
}
static bool unmapped(const void *p) {
    MemoryInfo m={0};u32 pi=0;
    uintptr_t address=(uintptr_t)p;
    return R_SUCCEEDED(svcQueryMemory(&m,&pi,address)) &&
        m.type==MemType_Unmapped && m.addr<=address &&
        address-m.addr<=m.size && SIZE<=m.size-(address-m.addr);
}
static bool backing_restored(uint8_t *p) {
    bool ok=true;
    for (size_t i=0;i<PAGES;i++)
        if (!query_page("Backing",p+i*PAGE,Perm_Rw,true)) ok=false;
    return ok;
}
static void check_direct_pal(void) {
    bool own=envGetOwnProcessHandle()!=INVALID_HANDLE;
    bool p73=envIsSyscallHinted(0x73),p74=envIsSyscallHinted(0x74);
    bool p75=envIsSyscallHinted(0x75),p77=envIsSyscallHinted(0x77);
    bool p78=envIsSyscallHinted(0x78);
    note("Upstream PAL prerequisites (hint presence only): process=%d 73=%d 74=%d 75=%d 77=%d 78=%d",own,p73,p74,p75,p77,p78);
    note("NativeMap prerequisite: %s",own&&p73&&p77&&p78?"PRESENT (not permission proof)":"BLOCKED");
    note("NativeAcquireWritableView prerequisite: %s",p74&&p75?"PRESENT (not permission proof)":"BLOCKED");
    note("No upstream direct process mapping syscall attempted.");
}
// One owned immutable synthetic RX page, R page, RW page. No RWX, live code
// write, foreign memory access, or runtime execution. Nothing escapes main.
static bool image_probe(void) {
    uint8_t *src=aligned_alloc(PAGE,SIZE);
    if (!src) { note("Image allocation FAIL");return false; }
    if (!backing_restored(src)) { free(src);return false; }
    memset(src,0,SIZE);
    // AArch64 LDR W0, PC+8192; RET. This reads our own RW data page.
    const uint32_t instructions[]={0x18010000u,0xd65f03c0u};
    memcpy(src,instructions,sizeof instructions);
    const uint32_t marker=0x52444e58u,answer=42;
    memcpy(src+PAGE,&marker,4);
    memcpy(src+2*PAGE,&answer,4);
    void *dst=NULL;
    VirtmemReservation *reservation=NULL;
    virtmemLock();
    dst=virtmemFindCodeMemory(SIZE,PAGE);
    if (dst) reservation=virtmemAddReservation(dst,SIZE);
    virtmemUnlock();
    if (!reservation) { free(src);note("Image address reservation FAIL");return false; }
    if (!unmapped(dst)) stop_process();
    const KaihenJitImageRange ranges[]={
        {.offset=0,.size=PAGE,.permission=Perm_Rx,.reserved=0},
        {.offset=PAGE,.size=PAGE,.permission=Perm_R,.reserved=0},
        {.offset=2*PAGE,.size=PAGE,.permission=Perm_Rw,.reserved=0}
    };
    armDCacheFlush(src,SIZE);
    note("Mapping three owned pages RX/R/RW with kaihenMapJitImage.");
    persist();
    Result rc=kaihenMapJitImage(dst,src,SIZE,ranges,3);
    note("kaihenMapJitImage: 0x%x",rc);
    bool ok=false;
    if (R_SUCCEEDED(rc)) {
        uint8_t *image=dst;
        bool rx=query_page("RX",image,Perm_Rx,false);
        bool ro=query_page("R",image+PAGE,Perm_R,false);
        bool rw=query_page("RW",image+2*PAGE,Perm_Rw,false);
        if (rx&&ro&&rw) {
            uint32_t found=0;
            memcpy(&found,image+PAGE,4);
            bool code_ok=memcmp(image,instructions,sizeof instructions)==0;
            note("Image RO marker: %s; RX bytes: %s",found==marker?"PASS":"FAIL",code_ok?"PASS":"FAIL");
            if (found==marker&&code_ok) {
                armICacheInvalidate(image,sizeof instructions);
                // No other reader exists, no modification of RX after map.
                int (*fixture)(void)=(int(*)(void))image;
                note("Calling original immutable NATIVE test function.");
                persist();
                int first=fixture();
                note("Native image function: %d expected 42",first);
                volatile uint32_t *data=(volatile uint32_t *)(image+2*PAGE);
                *data=43;
                int second=fixture();
                note("Native image function after RW DATA update: %d expected 43",second);
                ok=first==42&&second==43;
            }
        }
        note("Unmapping entire owned image; no reader remains.");
        persist();
        rc=kaihenUnmapJitImage(dst,src,SIZE);
        note("kaihenUnmapJitImage: 0x%x",rc);
        if (R_FAILED(rc)) stop_process();
    }
    // Even a map failure may leave RO tracking a mapping (rollback failure).
    if (!unmapped(dst) || !backing_restored(src)) stop_process();
    if (ok) {
        uint32_t final_data=0;
        memcpy(&final_data,src+2*PAGE,4);
        note("Restored heap data: %u expected 43",final_data);
        ok=final_data==43;
    }
    virtmemLock();virtmemRemoveReservation(reservation);virtmemUnlock();
    free(src);
    note("Owned image mapping lifecycle: %s",ok?"PASS":"FAIL");
    return ok;
}
int main(void) {
    consoleInit(NULL);
    logfile=fopen("sdmc:/rimdroid-nx2-waylith.log","a");
    if (logfile) note("----- Boot: Waylith v0.0.5 timestamp=%lld -----",(long long)time(NULL));
    note("Waylith v0.0.5; target 1.7.5028 rev893; CoreCLR PAL image diagnostic");
    note("A: run once; +: exit. No managed/game execution.");
    if (!logfile) note("SD log unavailable; test disabled.");
    PadState pad;padConfigureInput(1,HidNpadStyleSet_NpadStandard);padInitializeDefault(&pad);
    bool ran=false;
    while (appletMainLoop()) {
        padUpdate(&pad);
        u64 down=padGetButtonsDown(&pad);
        if (down&HidNpadButton_Plus) break;
        if ((down&HidNpadButton_A)&&!ran&&logfile) {
            ran=true;
            check_direct_pal();
            bool ok=image_probe();
            note("Native platform diagnostic: %s",ok?"PASS":"FAIL");
            note("CORECLR BLOCKED: dynamic publication, reader/patch lifetime and PAL integration not audited.");
            note("No managed code executed. Press + to exit.");
            persist();
        }
        consoleUpdate(NULL);
    }
    note("Diagnostics exit requested");
    persist();if(logfile)fclose(logfile);
    consoleExit(NULL);
    return 0;
}
