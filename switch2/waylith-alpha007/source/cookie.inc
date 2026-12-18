// SPDX-License-Identifier: GPL-3.0-or-later
// Only called by InitGSCookie, with the linker-verified s_gsCookie page.
// No generic permission API expansion and never an executable mapping.
#include <switch/services/csrng.h>
extern "C" int WaylithInitializeGSCookie(void* page,size_t n) {
    static bool attempted=false;
    Lock lock;
    if(attempted || !page || n!=P || ((uintptr_t)page&(P-1)))return 1;
    attempted=true;
    MemoryInfo m{};u32 pi=0;
    Result rc=svcQueryMemory(&m,&pi,(uintptr_t)page);
    char msg[192];
    snprintf(msg,sizeof msg,"GS cookie page: query rc=0x%x type=0x%x perm=0x%x attr=0x%x",(unsigned)rc,(unsigned)m.type,(unsigned)m.perm,(unsigned)m.attr);
    if(WaylithStartupTrace)WaylithStartupTrace(msg);
    if(R_FAILED(rc)||m.attr!=0||!query(page,P,Perm_Rw) ||
       (m.type!=MemType_CodeMutable&&m.type!=MemType_ModuleCodeMutable&&m.type!=MemType_Heap))return 1;
    // This entire page is the cookie object; never change adjacent pages.
    auto* bytes=static_cast<volatile unsigned char*>(page);
    for(size_t i=0;i<P;i++)if(bytes[i]!=0)return 1;
    uint64_t random=0;
    rc=csrngInitialize();
    if(R_FAILED(rc)){if(WaylithStartupTrace)WaylithStartupTrace("GS cookie: csrng initialize failed");return 1;}
    for(unsigned i=0;i<4&&random==0;i++){
        rc=csrngGetRandomBytes(&random,sizeof random);
        if(R_FAILED(rc))break;
    }
    csrngExit();
    if(R_FAILED(rc)||random==0){if(WaylithStartupTrace)WaylithStartupTrace("GS cookie: cryptographic random generation failed");return 1;}
    // Copy the object representation. The random cookie is never logged.
    auto* src=reinterpret_cast<const unsigned char*>(&random);
    for(size_t i=0;i<sizeof random;i++)bytes[i]=src[i];
    armDCacheFlush(page,P);
    rc=svcSetMemoryPermission(page,P,Perm_R);
    bool ok=R_SUCCEEDED(rc)&&query(page,P,Perm_R)&&!memcmp(page,&random,sizeof random);
    // Do not reopen or retry an uncertain page; caller terminates on failure.
    volatile unsigned char* wipe=reinterpret_cast<volatile unsigned char*>(&random);
    for(size_t i=0;i<sizeof random;i++)wipe[i]=0;
    snprintf(msg,sizeof msg,"GS cookie page RW->R rc=0x%x; read-only readback=%s",(unsigned)rc,ok?"PASS":"FAIL");
    if(WaylithStartupTrace)WaylithStartupTrace(msg);
    return ok?0:1;
}
