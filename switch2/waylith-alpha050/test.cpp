// SPDX-License-Identifier: GPL-3.0-or-later
#include "vk_mem_alloc.h"
#include <cstdio>
#include <cassert>
#include <cstring>
extern "C" const void* Rd50Import(const char*);
extern "C" void WaylithStartupTrace(const char* msg){puts(msg);}
#define resolve(fn) reinterpret_cast<decltype(&fn)>(const_cast<void*>(Rd50Import(#fn)))
int main(){
    assert(!Rd50Import("vmaUnknown"));
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion=VK_API_VERSION_1_2;
    VkInstanceCreateInfo ic{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ic.pApplicationInfo=&app;
    VkInstance instance{};
    assert(vkCreateInstance(&ic,nullptr,&instance)==VK_SUCCESS);
    uint32_t n=1;VkPhysicalDevice gpu{};
    assert(vkEnumeratePhysicalDevices(instance,&n,&gpu)>=0 && gpu);
    float prio=1;
    VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    q.queueCount=1;q.pQueuePriorities=&prio;
    VkDeviceCreateInfo dc{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    dc.queueCreateInfoCount=1;dc.pQueueCreateInfos=&q;
    VkDevice dev{};
    assert(vkCreateDevice(gpu,&dc,nullptr,&dev)==VK_SUCCESS);
    VmaAllocatorCreateInfo ci{};VmaAllocator a{};
    assert(resolve(vmaCreateAllocator)(&ci,&a)==VK_ERROR_INITIALIZATION_FAILED);
    ci.device=dev;ci.physicalDevice=gpu;ci.instance=instance;ci.vulkanApiVersion=app.apiVersion;
    assert(resolve(vmaCreateAllocator)(&ci,&a)==VK_SUCCESS && a);
    VkBufferCreateInfo bc{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bc.size=4096;bc.usage=VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    VmaAllocationCreateInfo ac{};ac.usage=VMA_MEMORY_USAGE_AUTO;ac.flags=VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
    VkBuffer buf{};VmaAllocation block{};
    assert(resolve(vmaCreateBuffer)(a,&bc,&ac,&buf,&block,nullptr)==VK_SUCCESS);
    void* p=nullptr;
    assert(resolve(vmaMapMemory)(a,block,&p)==VK_SUCCESS && p);
    memset(p,42,4096);
    assert(resolve(vmaFlushAllocation)(a,block,0,4096)==VK_SUCCESS);
    resolve(vmaUnmapMemory)(a,block);
    resolve(vmaDestroyBuffer)(a,buf,block);
    VkImageCreateInfo im{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    im.imageType=VK_IMAGE_TYPE_2D;im.format=VK_FORMAT_R8G8B8A8_UNORM;im.extent={16,16,1};
    im.mipLevels=im.arrayLayers=1;im.samples=VK_SAMPLE_COUNT_1_BIT;im.usage=VK_IMAGE_USAGE_SAMPLED_BIT;
    ac.flags=0;VkImage image{};
    assert(resolve(vmaCreateImage)(a,&im,&ac,&image,&block,nullptr)==VK_SUCCESS);
    resolve(vmaDestroyImage)(a,image,block);
    resolve(vmaDestroyAllocator)(a);
    vkDestroyDevice(dev,nullptr);vkDestroyInstance(instance,nullptr);
    puts("Alpha050 software Vulkan allocator lifecycle PASS");
}
