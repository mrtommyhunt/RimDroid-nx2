// SPDX-License-Identifier: GPL-3.0-or-later
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <malloc.h>
#include <pthread.h>
#include <atomic>
class Rd50Mutex {
    pthread_mutex_t m=PTHREAD_MUTEX_INITIALIZER;
public:
    ~Rd50Mutex(){pthread_mutex_destroy(&m);}
    void Lock(){pthread_mutex_lock(&m);}
    void Unlock(){pthread_mutex_unlock(&m);}
    bool TryLock(){return pthread_mutex_trylock(&m)==0;}
};
#define VMA_MUTEX Rd50Mutex
#define VMA_USE_STL_SHARED_MUTEX 0
#define VMA_SYSTEM_ALIGNED_MALLOC(size,alignment) memalign((alignment)<sizeof(void*)?sizeof(void*):(alignment),(size))
#define VMA_SYSTEM_ALIGNED_FREE(ptr) free(ptr)
#define VMA_STATIC_VULKAN_FUNCTIONS 0
#define VMA_DYNAMIC_VULKAN_FUNCTIONS 1
#define VMA_IMPLEMENTATION
#include "vk_mem_alloc.h"
extern "C" void WaylithStartupTrace(const char*);
static void rd50Result(const char* op,VkResult rc){
    char msg[140];
    snprintf(msg,sizeof msg,"Alpha050 VMA %s result=%d",op,int(rc));
    WaylithStartupTrace(msg);
}
static VkResult rd50Create(const VmaAllocatorCreateInfo* src,VmaAllocator* out){
    if(!out || !src || !src->instance || !src->physicalDevice || !src->device){
        rd50Result("invalid handles",VK_ERROR_INITIALIZATION_FAILED);
        return VK_ERROR_INITIALIZATION_FAILED;
    }
    *out=nullptr;
    char msg[180];
    snprintf(msg,sizeof msg,"Alpha050 VMA create flags=0x%x api=0x%x",unsigned(src->flags),unsigned(src->vulkanApiVersion));
    WaylithStartupTrace(msg);
    VmaVulkanFunctions functions{};
    functions.vkGetInstanceProcAddr=vkGetInstanceProcAddr;
    functions.vkGetDeviceProcAddr=reinterpret_cast<PFN_vkGetDeviceProcAddr>(vkGetInstanceProcAddr(src->instance,"vkGetDeviceProcAddr"));
    if(!functions.vkGetDeviceProcAddr){
        rd50Result("device dispatch missing",VK_ERROR_INITIALIZATION_FAILED);
        return VK_ERROR_INITIALIZATION_FAILED;
    }
    VmaAllocatorCreateInfo info=*src;
    info.pVulkanFunctions=&functions;
    VkResult rc=vmaCreateAllocator(&info,out);
    rd50Result("vmaCreateAllocator",rc);
    return rc;
}
static VkResult rd50Buffer(VmaAllocator a,const VkBufferCreateInfo* b,const VmaAllocationCreateInfo* c,VkBuffer* d,VmaAllocation* e,VmaAllocationInfo* f){
    static std::atomic_flag seen=ATOMIC_FLAG_INIT;
    VkResult rc=vmaCreateBuffer(a,b,c,d,e,f);
    if(!seen.test_and_set() || rc!=VK_SUCCESS)rd50Result("vmaCreateBuffer",rc);
    return rc;
}
static VkResult rd50Image(VmaAllocator a,const VkImageCreateInfo* b,const VmaAllocationCreateInfo* c,VkImage* d,VmaAllocation* e,VmaAllocationInfo* f){
    static std::atomic_flag seen=ATOMIC_FLAG_INIT;
    VkResult rc=vmaCreateImage(a,b,c,d,e,f);
    if(!seen.test_and_set() || rc!=VK_SUCCESS)rd50Result("vmaCreateImage",rc);
    return rc;
}
extern "C" const void* Rd50Import(const char* name){
    if(!name)return nullptr;
    const void* ptr=nullptr;
    if(!strcmp(name,"vmaCreateAllocator"))ptr=(const void*)rd50Create;
    if(!strcmp(name,"vmaDestroyAllocator"))ptr=(const void*)vmaDestroyAllocator;
    if(!strcmp(name,"vmaGetAllocatorInfo"))ptr=(const void*)vmaGetAllocatorInfo;
    if(!strcmp(name,"vmaGetPhysicalDeviceProperties"))ptr=(const void*)vmaGetPhysicalDeviceProperties;
    if(!strcmp(name,"vmaGetMemoryProperties"))ptr=(const void*)vmaGetMemoryProperties;
    if(!strcmp(name,"vmaGetMemoryTypeProperties"))ptr=(const void*)vmaGetMemoryTypeProperties;
    if(!strcmp(name,"vmaSetCurrentFrameIndex"))ptr=(const void*)vmaSetCurrentFrameIndex;
    if(!strcmp(name,"vmaCalculateStatistics"))ptr=(const void*)vmaCalculateStatistics;
    if(!strcmp(name,"vmaGetHeapBudgets"))ptr=(const void*)vmaGetHeapBudgets;
    if(!strcmp(name,"vmaFindMemoryTypeIndex"))ptr=(const void*)vmaFindMemoryTypeIndex;
    if(!strcmp(name,"vmaFindMemoryTypeIndexForBufferInfo"))ptr=(const void*)vmaFindMemoryTypeIndexForBufferInfo;
    if(!strcmp(name,"vmaFindMemoryTypeIndexForImageInfo"))ptr=(const void*)vmaFindMemoryTypeIndexForImageInfo;
    if(!strcmp(name,"vmaCreatePool"))ptr=(const void*)vmaCreatePool;
    if(!strcmp(name,"vmaDestroyPool"))ptr=(const void*)vmaDestroyPool;
    if(!strcmp(name,"vmaGetPoolStatistics"))ptr=(const void*)vmaGetPoolStatistics;
    if(!strcmp(name,"vmaCalculatePoolStatistics"))ptr=(const void*)vmaCalculatePoolStatistics;
    if(!strcmp(name,"vmaCheckPoolCorruption"))ptr=(const void*)vmaCheckPoolCorruption;
    if(!strcmp(name,"vmaGetPoolName"))ptr=(const void*)vmaGetPoolName;
    if(!strcmp(name,"vmaSetPoolName"))ptr=(const void*)vmaSetPoolName;
    if(!strcmp(name,"vmaAllocateMemory"))ptr=(const void*)vmaAllocateMemory;
    if(!strcmp(name,"vmaAllocateMemoryPages"))ptr=(const void*)vmaAllocateMemoryPages;
    if(!strcmp(name,"vmaAllocateMemoryForBuffer"))ptr=(const void*)vmaAllocateMemoryForBuffer;
    if(!strcmp(name,"vmaAllocateMemoryForImage"))ptr=(const void*)vmaAllocateMemoryForImage;
    if(!strcmp(name,"vmaFreeMemory"))ptr=(const void*)vmaFreeMemory;
    if(!strcmp(name,"vmaFreeMemoryPages"))ptr=(const void*)vmaFreeMemoryPages;
    if(!strcmp(name,"vmaGetAllocationInfo"))ptr=(const void*)vmaGetAllocationInfo;
    if(!strcmp(name,"vmaGetAllocationInfo2"))ptr=(const void*)vmaGetAllocationInfo2;
    if(!strcmp(name,"vmaSetAllocationUserData"))ptr=(const void*)vmaSetAllocationUserData;
    if(!strcmp(name,"vmaSetAllocationName"))ptr=(const void*)vmaSetAllocationName;
    if(!strcmp(name,"vmaGetAllocationMemoryProperties"))ptr=(const void*)vmaGetAllocationMemoryProperties;
    if(!strcmp(name,"vmaMapMemory"))ptr=(const void*)vmaMapMemory;
    if(!strcmp(name,"vmaUnmapMemory"))ptr=(const void*)vmaUnmapMemory;
    if(!strcmp(name,"vmaFlushAllocation"))ptr=(const void*)vmaFlushAllocation;
    if(!strcmp(name,"vmaInvalidateAllocation"))ptr=(const void*)vmaInvalidateAllocation;
    if(!strcmp(name,"vmaFlushAllocations"))ptr=(const void*)vmaFlushAllocations;
    if(!strcmp(name,"vmaInvalidateAllocations"))ptr=(const void*)vmaInvalidateAllocations;
    if(!strcmp(name,"vmaCopyMemoryToAllocation"))ptr=(const void*)vmaCopyMemoryToAllocation;
    if(!strcmp(name,"vmaCopyAllocationToMemory"))ptr=(const void*)vmaCopyAllocationToMemory;
    if(!strcmp(name,"vmaCheckCorruption"))ptr=(const void*)vmaCheckCorruption;
    if(!strcmp(name,"vmaBeginDefragmentation"))ptr=(const void*)vmaBeginDefragmentation;
    if(!strcmp(name,"vmaEndDefragmentation"))ptr=(const void*)vmaEndDefragmentation;
    if(!strcmp(name,"vmaBeginDefragmentationPass"))ptr=(const void*)vmaBeginDefragmentationPass;
    if(!strcmp(name,"vmaEndDefragmentationPass"))ptr=(const void*)vmaEndDefragmentationPass;
    if(!strcmp(name,"vmaBindBufferMemory"))ptr=(const void*)vmaBindBufferMemory;
    if(!strcmp(name,"vmaBindBufferMemory2"))ptr=(const void*)vmaBindBufferMemory2;
    if(!strcmp(name,"vmaBindImageMemory"))ptr=(const void*)vmaBindImageMemory;
    if(!strcmp(name,"vmaBindImageMemory2"))ptr=(const void*)vmaBindImageMemory2;
    if(!strcmp(name,"vmaCreateBuffer"))ptr=(const void*)rd50Buffer;
    if(!strcmp(name,"vmaCreateBufferWithAlignment"))ptr=(const void*)vmaCreateBufferWithAlignment;
    if(!strcmp(name,"vmaCreateAliasingBuffer"))ptr=(const void*)vmaCreateAliasingBuffer;
    if(!strcmp(name,"vmaCreateAliasingBuffer2"))ptr=(const void*)vmaCreateAliasingBuffer2;
    if(!strcmp(name,"vmaDestroyBuffer"))ptr=(const void*)vmaDestroyBuffer;
    if(!strcmp(name,"vmaCreateImage"))ptr=(const void*)rd50Image;
    if(!strcmp(name,"vmaCreateAliasingImage"))ptr=(const void*)vmaCreateAliasingImage;
    if(!strcmp(name,"vmaCreateAliasingImage2"))ptr=(const void*)vmaCreateAliasingImage2;
    if(!strcmp(name,"vmaDestroyImage"))ptr=(const void*)vmaDestroyImage;
    if(!strcmp(name,"vmaCreateVirtualBlock"))ptr=(const void*)vmaCreateVirtualBlock;
    if(!strcmp(name,"vmaDestroyVirtualBlock"))ptr=(const void*)vmaDestroyVirtualBlock;
    if(!strcmp(name,"vmaIsVirtualBlockEmpty"))ptr=(const void*)vmaIsVirtualBlockEmpty;
    if(!strcmp(name,"vmaGetVirtualAllocationInfo"))ptr=(const void*)vmaGetVirtualAllocationInfo;
    if(!strcmp(name,"vmaVirtualAllocate"))ptr=(const void*)vmaVirtualAllocate;
    if(!strcmp(name,"vmaVirtualFree"))ptr=(const void*)vmaVirtualFree;
    if(!strcmp(name,"vmaClearVirtualBlock"))ptr=(const void*)vmaClearVirtualBlock;
    if(!strcmp(name,"vmaSetVirtualAllocationUserData"))ptr=(const void*)vmaSetVirtualAllocationUserData;
    if(!strcmp(name,"vmaGetVirtualBlockStatistics"))ptr=(const void*)vmaGetVirtualBlockStatistics;
    if(!strcmp(name,"vmaCalculateVirtualBlockStatistics"))ptr=(const void*)vmaCalculateVirtualBlockStatistics;
    if(!strcmp(name,"vmaBuildVirtualBlockStatsString"))ptr=(const void*)vmaBuildVirtualBlockStatsString;
    if(!strcmp(name,"vmaFreeVirtualBlockStatsString"))ptr=(const void*)vmaFreeVirtualBlockStatsString;
    if(!strcmp(name,"vmaBuildStatsString"))ptr=(const void*)vmaBuildStatsString;
    if(!strcmp(name,"vmaFreeStatsString"))ptr=(const void*)vmaFreeStatsString;
    char msg[155];
    snprintf(msg,sizeof msg,"Alpha050 VMA import %.100s resolved=%d",name,int(ptr!=nullptr));
    WaylithStartupTrace(msg);
    return ptr;
}
