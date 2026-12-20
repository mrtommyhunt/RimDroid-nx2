
// SPDX-License-Identifier: GPL-3.0-or-later
// Single CLR finalizer, scoped to the managed drain, never to the idle wait.
static s32 rd38PriorCore=-1;
static u64 rd38PriorMask=0;
extern "C" void* Rd38FinalizerEnter(){
    using namespace rd12;
    {
        Rd32Lock lock(&rd32TableLock);
        if(!accepting)return nullptr;
    }
    Handle h=threadGetCurHandle();
    require(R_SUCCEEDED(svcGetThreadCoreMask(&rd38PriorCore,&rd38PriorMask,h)) && rd38PriorMask,
            "BLOCKED: Alpha038 finalizer affinity snapshot");
    void* registration=Rd32Enter();
    WaylithStartupTrace("Alpha038 finalizer registered");
    return registration;
}
extern "C" void Rd38FinalizerLeave(void* registration){
    Handle h=threadGetCurHandle();
    Rd32Leave(registration);
    s32 core=-1;
    u64 mask=0;
    rd12::require(R_SUCCEEDED(svcSetThreadCoreMask(h,rd38PriorCore,rd38PriorMask)) &&
        R_SUCCEEDED(svcGetThreadCoreMask(&core,&mask,h)) && core==rd38PriorCore && mask==rd38PriorMask,
        "BLOCKED: Alpha038 finalizer affinity restore");
    WaylithStartupTrace("Alpha038 finalizer retired and affinity restored");
}
