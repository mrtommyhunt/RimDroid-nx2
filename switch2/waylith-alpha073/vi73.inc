#include <time.h>
#include "decoder.h"

// SPDX-License-Identifier: GPL-3.0-or-later
#include <string.h>
extern void WaylithStartupTrace(const char*);
#include <stdatomic.h>
static void rd48Result(const char* op,VkResult result){
    char line[128];
    snprintf(line,sizeof line,"Alpha048 Vulkan %s result=%d",op,(int)result);
    WaylithStartupTrace(line);
}
static _Atomic(PFN_vkCreateInstance) real48Instance;
static _Atomic(PFN_vkCreateDevice) real48Device;
static _Atomic(PFN_vkCreateSwapchainKHR) real48Swap;
static _Atomic(PFN_vkQueuePresentKHR) real48Present;
static _Atomic(PFN_vkGetDeviceProcAddr) real48GDPA;
static VKAPI_ATTR VkResult VKAPI_CALL rd48Instance(const VkInstanceCreateInfo* ci,const VkAllocationCallbacks* a,VkInstance* out){
    WaylithStartupTrace("Alpha048 Vulkan vkCreateInstance begin");
    VkResult rc=atomic_load(&real48Instance)(ci,a,out);
    rd48Result("vkCreateInstance",rc);
    return rc;
}
static VKAPI_ATTR VkResult VKAPI_CALL rd48Device(VkPhysicalDevice pd,const VkDeviceCreateInfo* ci,const VkAllocationCallbacks* a,VkDevice* out){
    WaylithStartupTrace("Alpha048 Vulkan vkCreateDevice begin");
    VkResult rc=atomic_load(&real48Device)(pd,ci,a,out);
    rd48Result("vkCreateDevice",rc);
    return rc;
}
// POLICY73
static uint64_t clock73(void){
    struct timespec t;
    if(clock_gettime(CLOCK_MONOTONIC,&t)!=0)return 0;
    return (uint64_t)t.tv_sec*1000000000ULL+(uint64_t)t.tv_nsec;
}
static _Atomic(PFN_vkDestroySwapchainKHR) destroy72;
static VKAPI_ATTR void VKAPI_CALL drop72(VkDevice d,VkSwapchainKHR chain,const VkAllocationCallbacks* a){
    retire73((uintptr_t)chain);
    atomic_load(&destroy72)(d,chain,a);
    char line[96];
    snprintf(line,sizeof line,"Alpha073 destroyed chain=%p",(void*)(uintptr_t)chain);
    WaylithStartupTrace(line);
}
static VKAPI_ATTR VkResult VKAPI_CALL rd48Swap(VkDevice d,const VkSwapchainCreateInfoKHR* ci,const VkAllocationCallbacks* a,VkSwapchainKHR* out){
    static atomic_uint count68=0;
    if(atomic_fetch_add(&count68,1)<64){
        char line[180]="Alpha073 missing swapchain info";
        if(ci) snprintf(line,sizeof line,"Alpha073 swapchain %ux%u format=%d images=%u mode=%d old=%d",ci->imageExtent.width,ci->imageExtent.height,(int)ci->imageFormat,ci->minImageCount,(int)ci->presentMode,ci->oldSwapchain!=VK_NULL_HANDLE);
        WaylithStartupTrace(line);
    }
    int fixed=ci && ci->imageExtent.width==1280 && ci->imageExtent.height==720 &&
        ci->imageFormat==VK_FORMAT_R8G8B8A8_UNORM && ci->presentMode==VK_PRESENT_MODE_FIFO_KHR && ci->minImageCount==3;
    uintptr_t old=ci?(uintptr_t)ci->oldSwapchain:0;
    uint64_t pause=fixed?delay73(old,clock73()):0;
    if(pause){
        WaylithStartupTrace("Alpha073 pacing rapid VI replacement");
        svcSleepThread((int64_t)pause);
    }
    retire73(old);
    VkResult rc=atomic_load(&real48Swap)(d,ci,a,out);
    if(rc==VK_SUCCESS && fixed && out)track73((uintptr_t)*out,clock73());
    if(ci){
        char line[192];
        snprintf(line,sizeof line,"Alpha073 surface=%p old=%p new=%p result=%d",(void*)(uintptr_t)ci->surface,(void*)(uintptr_t)ci->oldSwapchain,rc==VK_SUCCESS && out?(void*)(uintptr_t)*out:NULL,(int)rc);
        WaylithStartupTrace(line);
    }
    rd48Result("vkCreateSwapchainKHR",rc);
    return rc;
}
static VKAPI_ATTR VkResult VKAPI_CALL rd48Present(VkQueue q,const VkPresentInfoKHR* p){
    static atomic_flag first=ATOMIC_FLAG_INIT;
    static atomic_uint count68=0;
    if(atomic_fetch_add(&count68,1)<4){
        char line[180]="Alpha073 missing swapchain info";
        snprintf(line,sizeof line,"Alpha073 present begin waits=%u chains=%u",p?p->waitSemaphoreCount:0,p?p->swapchainCount:0);
        WaylithStartupTrace(line);
    }
    VkResult rc=atomic_load(&real48Present)(q,p);
    if(rc==VK_SUBOPTIMAL_KHR && p && p->swapchainCount==1 && p->pSwapchains &&
       defer73((uintptr_t)p->pSwapchains[0],rc,p->pResults?p->pResults[0]:VK_SUCCESS)){
        WaylithStartupTrace("Alpha073 deferred suboptimal present");
        if(p->pResults)p->pResults[0]=VK_SUCCESS;
        rc=VK_SUCCESS;
    }
    if(rc==VK_SUCCESS || rc==VK_SUBOPTIMAL_KHR){
        static atomic_uint accepted70=0;
        static _Atomic(uint64_t) base70=0;
        unsigned frame=atomic_fetch_add(&accepted70,1)+1;
        if(frame==1 || frame==10 || frame==30 || frame%120==0){
            struct timespec ts;
            if(clock_gettime(CLOCK_MONOTONIC,&ts)==0){
                uint64_t now=(uint64_t)ts.tv_sec*1000000u+(uint64_t)ts.tv_nsec/1000u;
                if(frame==1)atomic_store(&base70,now);
                uint64_t start=atomic_load(&base70);
                if(start && now>=start){
                    char line[160];
                    uint64_t rate=now>start?((uint64_t)(frame-1)*10000000u)/(now-start):0;
                    snprintf(line,sizeof line,"Alpha073 accepted presents=%u elapsed_ms=%llu avg_fps_x10=%llu",frame,
                        (unsigned long long)((now-start)/1000u),(unsigned long long)rate);
                    WaylithStartupTrace(line);
                }
            }
        }
    }

    if(!atomic_flag_test_and_set(&first) || rc!=0)rd48Result("vkQueuePresentKHR",rc);
    return rc;
}
static PFN_vkVoidFunction rd48Trace(const char*,PFN_vkVoidFunction);
static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL rd48GDPA(VkDevice d,const char* name){
    return rd48Trace(name,atomic_load(&real48GDPA)(d,name));
}
static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL rd48GIPA(VkInstance i,const char* name){
    return rd48Trace(name,vkGetInstanceProcAddr(i,name));
}
static _Atomic(PFN_vkCreateGraphicsPipelines) slot_vkCreateGraphicsPipelines;
static VKAPI_ATTR VkResult VKAPI_CALL trace_vkCreateGraphicsPipelines(VkDevice a,VkPipelineCache b,uint32_t c,const VkGraphicsPipelineCreateInfo* d,const VkAllocationCallbacks* e,VkPipeline* f){
    static atomic_flag first=ATOMIC_FLAG_INIT;
    VkResult rc=atomic_load(&slot_vkCreateGraphicsPipelines)(a,b,c,d,e,f);
    if(!atomic_flag_test_and_set(&first)||rc<0)rd48Result("vkCreateGraphicsPipelines",rc);
    return rc;
}
static _Atomic(PFN_vkCreateComputePipelines) slot_vkCreateComputePipelines;
static VKAPI_ATTR VkResult VKAPI_CALL trace_vkCreateComputePipelines(VkDevice a,VkPipelineCache b,uint32_t c,const VkComputePipelineCreateInfo* d,const VkAllocationCallbacks* e,VkPipeline* f){
    static atomic_flag first=ATOMIC_FLAG_INIT;
    VkResult rc=atomic_load(&slot_vkCreateComputePipelines)(a,b,c,d,e,f);
    if(!atomic_flag_test_and_set(&first)||rc<0)rd48Result("vkCreateComputePipelines",rc);
    return rc;
}
static _Atomic(PFN_vkAcquireNextImageKHR) slot_vkAcquireNextImageKHR;
static VKAPI_ATTR VkResult VKAPI_CALL trace_vkAcquireNextImageKHR(VkDevice a,VkSwapchainKHR b,uint64_t c,VkSemaphore d,VkFence e,uint32_t* f){
    static atomic_flag first=ATOMIC_FLAG_INIT;
    static atomic_uint count68=0;
    if(atomic_fetch_add(&count68,1)<4){
        char line[180]="Alpha073 missing swapchain info";
        snprintf(line,sizeof line,"Alpha073 acquire begin semaphore=%d fence=%d",d!=VK_NULL_HANDLE,e!=VK_NULL_HANDLE);
        WaylithStartupTrace(line);
    }
    VkResult rc=atomic_load(&slot_vkAcquireNextImageKHR)(a,b,c,d,e,f);
    if(defer73((uintptr_t)b,rc,VK_SUCCESS)){
        WaylithStartupTrace("Alpha073 deferred suboptimal acquire");
        rc=VK_SUCCESS;
    }
    if(!atomic_flag_test_and_set(&first)||rc!=0)rd48Result("vkAcquireNextImageKHR",rc);
    return rc;
}
static _Atomic(PFN_vkQueueSubmit) slot_vkQueueSubmit;
static VKAPI_ATTR VkResult VKAPI_CALL trace_vkQueueSubmit(VkQueue a,uint32_t b,const VkSubmitInfo* c,VkFence d){
    static atomic_flag first=ATOMIC_FLAG_INIT;
    static atomic_uint count68=0;
    if(atomic_fetch_add(&count68,1)<4){
        char line[180]="Alpha073 missing swapchain info";
        snprintf(line,sizeof line,"Alpha073 submit begin batches=%u waits=%u signals=%u",b,b&&c?c->waitSemaphoreCount:0,b&&c?c->signalSemaphoreCount:0);
        WaylithStartupTrace(line);
    }
    VkResult rc=atomic_load(&slot_vkQueueSubmit)(a,b,c,d);
    if(!atomic_flag_test_and_set(&first)||rc<0)rd48Result("vkQueueSubmit",rc);
    return rc;
}
static _Atomic(PFN_vkQueueSubmit2) slot_vkQueueSubmit2;
static VKAPI_ATTR VkResult VKAPI_CALL trace_vkQueueSubmit2(VkQueue a,uint32_t b,const VkSubmitInfo2* c,VkFence d){
    static atomic_flag first=ATOMIC_FLAG_INIT;
    VkResult rc=atomic_load(&slot_vkQueueSubmit2)(a,b,c,d);
    if(!atomic_flag_test_and_set(&first)||rc<0)rd48Result("vkQueueSubmit2",rc);
    return rc;
}
static _Atomic(PFN_vkCreateShaderModule) slot_vkCreateShaderModule;
static VKAPI_ATTR VkResult VKAPI_CALL trace_vkCreateShaderModule(VkDevice a,const VkShaderModuleCreateInfo* b,const VkAllocationCallbacks* c,VkShaderModule* d){
    static atomic_flag first=ATOMIC_FLAG_INIT;
    VkResult rc=atomic_load(&slot_vkCreateShaderModule)(a,b,c,d);
    if(!atomic_flag_test_and_set(&first)||rc<0)rd48Result("vkCreateShaderModule",rc);
    return rc;
}
static PFN_vkVoidFunction rd51Wrap(const char*,PFN_vkVoidFunction);
static PFN_vkVoidFunction rd48Trace(const char* name,PFN_vkVoidFunction raw){
    PFN_vkVoidFunction fn=rd51Wrap(name,raw);
    rd51Find((uintptr_t)fn,name);
    return fn;
}
static PFN_vkVoidFunction rd51Wrap(const char* name,PFN_vkVoidFunction raw){
    if(!raw || !name)return raw;
    if(!strcmp(name,"vkGetInstanceProcAddr"))return (PFN_vkVoidFunction)rd48GIPA;
    // Preserve per-device dispatch if the driver supplies different entry points.
#define RD48_WRAP(fn,slot,wrap) if(!strcmp(name,#fn)){ \
    PFN_##fn expected=NULL; \
    if(atomic_compare_exchange_strong(&slot,&expected,(PFN_##fn)raw) || expected==(PFN_##fn)raw) \
        return (PFN_vkVoidFunction)wrap; \
    return raw; }
    RD48_WRAP(vkCreateInstance,real48Instance,rd48Instance)
    RD48_WRAP(vkCreateDevice,real48Device,rd48Device)
    RD48_WRAP(vkGetDeviceProcAddr,real48GDPA,rd48GDPA)
    RD48_WRAP(vkDestroySwapchainKHR,destroy72,drop72)
    RD48_WRAP(vkCreateSwapchainKHR,real48Swap,rd48Swap)
    RD48_WRAP(vkQueuePresentKHR,real48Present,rd48Present)
    RD48_WRAP(vkCreateGraphicsPipelines,slot_vkCreateGraphicsPipelines,trace_vkCreateGraphicsPipelines)
    RD48_WRAP(vkCreateComputePipelines,slot_vkCreateComputePipelines,trace_vkCreateComputePipelines)
    RD48_WRAP(vkAcquireNextImageKHR,slot_vkAcquireNextImageKHR,trace_vkAcquireNextImageKHR)
    RD48_WRAP(vkQueueSubmit,slot_vkQueueSubmit,trace_vkQueueSubmit)
    RD48_WRAP(vkQueueSubmit2,slot_vkQueueSubmit2,trace_vkQueueSubmit2)
    RD48_WRAP(vkCreateShaderModule,slot_vkCreateShaderModule,trace_vkCreateShaderModule)
#undef RD48_WRAP
    return raw;
}
static uintptr_t rd22Lookup(void){
    WaylithStartupTrace("Engine requested resident Vulkan dispatch");
    return (uintptr_t)rd48GIPA;
}
static uint64_t rd22Surface(uintptr_t value,uintptr_t lookup){
    if(!value || lookup!=(uintptr_t)rd48GIPA){
        WaylithStartupTrace("VI rejected invalid instance or dispatch identity");return 0;
    }
    VkInstance instance=(VkInstance)value;
    PFN_vkCreateViSurfaceNN create=(PFN_vkCreateViSurfaceNN)vkGetInstanceProcAddr(instance,"vkCreateViSurfaceNN");
    NWindow* window=nwindowGetDefault();
    if(!create || !window){WaylithStartupTrace("VI surface prerequisites missing");return 0;}
    VkViSurfaceCreateInfoNN ci={.sType=VK_STRUCTURE_TYPE_VI_SURFACE_CREATE_INFO_NN,.window=window};
    VkSurfaceKHR surface=0;
    VkResult rc=create(instance,&ci,NULL,&surface);
    rd48Result("vkCreateViSurfaceNN",rc);
    WaylithStartupTrace(rc==VK_SUCCESS?"Engine VI surface created; presentation unconfirmed":"Engine VI surface failed");
    return rc==VK_SUCCESS?(uint64_t)surface:0;
}
extern const void* Rd57Gui(const char*,const char*);
extern const void* Rd50Import(const char*);
const void* Rd22Import(const char* lib,const char* name){
    if(!lib||!name)return NULL;
    if(!strcmp(lib,"imgui")||!strcmp(lib,"imgui_freetype"))return Rd57Gui(lib,name);
    if(!strcmp(lib,"vma")||!strcmp(lib,"libvma.so"))return Rd50Import(name);
    if(!strcmp(lib,"waylithaudio")){char note[160];snprintf(note,sizeof note,"Alpha048 unresolved audio import %.100s",name);WaylithStartupTrace(note);return NULL;}
    if(!strcmp(lib,"stb"))return rd39Import(name);
    if(!strcmp(lib,"WaylithNX2")){
        if(!strcmp(name,"Rd22Lookup"))return (const void*)rd22Lookup;
        if(!strcmp(name,"Rd22Surface"))return (const void*)rd22Surface;
    }
    if(!strcmp(lib,"vulkan")||!strcmp(lib,"libvulkan.so.1")||!strcmp(lib,"libvulkan.so")){
        if(!strcmp(name,"vkGetInstanceProcAddr"))return (const void*)rd48GIPA;
        if(!strcmp(name,"vkCreateInstance"))return (const void*)rd48Trace(name,(PFN_vkVoidFunction)vkCreateInstance);
        if(!strcmp(name,"vkEnumerateInstanceVersion"))return (const void*)vkEnumerateInstanceVersion;
        if(!strcmp(name,"vkEnumerateInstanceExtensionProperties"))return (const void*)vkEnumerateInstanceExtensionProperties;
        if(!strcmp(name,"vkEnumerateInstanceLayerProperties"))return (const void*)vkEnumerateInstanceLayerProperties;
    }
    char buf[220];snprintf(buf,sizeof buf,"No game override for %.80s / %.100s",lib,name);WaylithStartupTrace(buf);
    return NULL;
}

