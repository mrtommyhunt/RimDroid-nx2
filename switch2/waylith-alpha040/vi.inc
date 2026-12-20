#include "decoder.h"

// SPDX-License-Identifier: GPL-3.0-or-later
#include <string.h>
extern void WaylithStartupTrace(const char*);
static uintptr_t rd22Lookup(void){
    WaylithStartupTrace("Engine requested resident Vulkan dispatch");
    return (uintptr_t)vkGetInstanceProcAddr;
}
static uint64_t rd22Surface(uintptr_t value,uintptr_t lookup){
    if(!value || lookup!=(uintptr_t)vkGetInstanceProcAddr){
        WaylithStartupTrace("VI rejected invalid instance or dispatch identity");return 0;
    }
    VkInstance instance=(VkInstance)value;
    PFN_vkCreateViSurfaceNN create=(PFN_vkCreateViSurfaceNN)vkGetInstanceProcAddr(instance,"vkCreateViSurfaceNN");
    NWindow* window=nwindowGetDefault();
    if(!create || !window){WaylithStartupTrace("VI surface prerequisites missing");return 0;}
    VkViSurfaceCreateInfoNN ci={.sType=VK_STRUCTURE_TYPE_VI_SURFACE_CREATE_INFO_NN,.window=window};
    VkSurfaceKHR surface=0;
    VkResult rc=create(instance,&ci,NULL,&surface);
    WaylithStartupTrace(rc==VK_SUCCESS?"Engine VI surface created; presentation unconfirmed":"Engine VI surface failed");
    return rc==VK_SUCCESS?(uint64_t)surface:0;
}
const void* Rd22Import(const char* lib,const char* name){
    if(!lib||!name)return NULL;
    if(!strcmp(lib,"stb"))return rd39Import(name);
    if(!strcmp(lib,"WaylithNX2")){
        if(!strcmp(name,"Rd22Lookup"))return (const void*)rd22Lookup;
        if(!strcmp(name,"Rd22Surface"))return (const void*)rd22Surface;
    }
    if(!strcmp(lib,"vulkan")||!strcmp(lib,"libvulkan.so.1")||!strcmp(lib,"libvulkan.so")){
        if(!strcmp(name,"vkGetInstanceProcAddr"))return (const void*)vkGetInstanceProcAddr;
        if(!strcmp(name,"vkCreateInstance"))return (const void*)vkCreateInstance;
        if(!strcmp(name,"vkEnumerateInstanceVersion"))return (const void*)vkEnumerateInstanceVersion;
        if(!strcmp(name,"vkEnumerateInstanceExtensionProperties"))return (const void*)vkEnumerateInstanceExtensionProperties;
        if(!strcmp(name,"vkEnumerateInstanceLayerProperties"))return (const void*)vkEnumerateInstanceLayerProperties;
    }
    char buf[220];snprintf(buf,sizeof buf,"No game override for %.80s / %.100s",lib,name);WaylithStartupTrace(buf);
    return NULL;
}

