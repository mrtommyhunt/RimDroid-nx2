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
static VKAPI_ATTR VkResult VKAPI_CALL rd48Swap(VkDevice d,const VkSwapchainCreateInfoKHR* ci,const VkAllocationCallbacks* a,VkSwapchainKHR* out){
    VkResult rc=atomic_load(&real48Swap)(d,ci,a,out);
    rd48Result("vkCreateSwapchainKHR",rc);
    return rc;
}
static VKAPI_ATTR VkResult VKAPI_CALL rd48Present(VkQueue q,const VkPresentInfoKHR* p){
    static atomic_flag first=ATOMIC_FLAG_INIT;
    VkResult rc=atomic_load(&real48Present)(q,p);
    if(!atomic_flag_test_and_set(&first) || rc<0)rd48Result("vkQueuePresentKHR",rc);
    return rc;
}
static PFN_vkVoidFunction rd48Trace(const char*,PFN_vkVoidFunction);
static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL rd48GDPA(VkDevice d,const char* name){
    return rd48Trace(name,atomic_load(&real48GDPA)(d,name));
}
static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL rd48GIPA(VkInstance i,const char* name){
    return rd48Trace(name,vkGetInstanceProcAddr(i,name));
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
    RD48_WRAP(vkCreateSwapchainKHR,real48Swap,rd48Swap)
    RD48_WRAP(vkQueuePresentKHR,real48Present,rd48Present)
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
extern const void* Rd50Import(const char*);
const void* Rd22Import(const char* lib,const char* name){
    if(!lib||!name)return NULL;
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
