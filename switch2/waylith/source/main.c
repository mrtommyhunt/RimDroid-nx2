// SPDX-License-Identifier: GPL-3.0-or-later
// Original Waylith platform probe: no managed runtime, game or JIT execution.
#include <switch.h>
#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>
#include <string.h>
#include <fcntl.h>
#include <time.h>
#include <unistd.h>

static FILE *logfile;
static void note(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    if (logfile) { vfprintf(logfile, fmt, ap); fputc('\n', logfile);
        fflush(logfile); }
    va_end(ap);
}
static bool extension(const VkExtensionProperties *p, uint32_t count, const char *name) {
    for (uint32_t i=0;i<count;i++) if (!strcmp(p[i].extensionName,name)) return true;
    return false;
}
// 0=pass, 1=failed safely, 2=unknown submission completion; exit process.
static int probe(void) {
    VkInstance instance=VK_NULL_HANDLE;
    VkDevice device=VK_NULL_HANDLE;
    VkBuffer buffer=VK_NULL_HANDLE;
    VkDeviceMemory memory=VK_NULL_HANDLE;
    VkCommandPool pool=VK_NULL_HANDLE;
    VkFence fence=VK_NULL_HANDLE;
    void *mapped=NULL;
    int result=1;
    uint32_t version=0, n=0;
    VkResult rc=vkEnumerateInstanceVersion(&version);
    note("vkEnumerateInstanceVersion: %d API %u.%u.%u",rc,VK_API_VERSION_MAJOR(version),VK_API_VERSION_MINOR(version),VK_API_VERSION_PATCH(version));
    if (rc!=VK_SUCCESS || version<VK_API_VERSION_1_3) return 1;
    VkExtensionProperties ext[256];
    n=256; rc=vkEnumerateInstanceExtensionProperties(NULL,&n,ext);
    note("Instance extensions: %d count=%u",rc,n);
    if (rc!=VK_SUCCESS || n>256) return 1;
    note("Surface KHR=%d NN_vi_surface=%d (presence only)",
        extension(ext,n,"VK_KHR_surface"),extension(ext,n,"VK_NN_vi_surface"));
    VkApplicationInfo ai={.sType=VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName="RimDroid Waylith diagnostic",.apiVersion=VK_API_VERSION_1_3};
    VkInstanceCreateInfo ici={.sType=VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,.pApplicationInfo=&ai};
    rc=vkCreateInstance(&ici,NULL,&instance);
    note("vkCreateInstance: %d",rc);
    if (rc!=VK_SUCCESS) return 1;
    VkPhysicalDevice pd[8]; n=8;
    rc=vkEnumeratePhysicalDevices(instance,&n,pd);
    note("Physical devices: %d count=%u",rc,n);
    if (rc!=VK_SUCCESS || !n || n>8) goto done;
    VkPhysicalDevice dev=pd[0];
    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(dev,&props);
    note("GPU: %.255s vendor=0x%x device=0x%x API=%u.%u.%u", props.deviceName,props.vendorID,props.deviceID,VK_API_VERSION_MAJOR(props.apiVersion),VK_API_VERSION_MINOR(props.apiVersion),VK_API_VERSION_PATCH(props.apiVersion));
    if (props.apiVersion<VK_API_VERSION_1_3) goto done;
    VkPhysicalDeviceVulkan13Features f13={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    VkPhysicalDeviceVulkan12Features f12={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,.pNext=&f13};
    VkPhysicalDeviceFeatures2 f2={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,.pNext=&f12};
    vkGetPhysicalDeviceFeatures2(dev,&f2);
    note("Features: textureCompressionBC=%u dynamicRendering=%u synchronization2=%u descriptorIndexing=%u timelineSemaphore=%u bufferDeviceAddress=%u",f2.features.textureCompressionBC,f13.dynamicRendering,f13.synchronization2,f12.descriptorIndexing,f12.timelineSemaphore,f12.bufferDeviceAddress);
    VkFormat fs[]={VK_FORMAT_BC4_UNORM_BLOCK,VK_FORMAT_BC7_UNORM_BLOCK,VK_FORMAT_BC7_SRGB_BLOCK};
    for (unsigned i=0;i<3;i++) {
        VkFormatProperties fp; vkGetPhysicalDeviceFormatProperties(dev,fs[i],&fp);
        note("Format %d optimal sampled=%d flags=0x%x",fs[i],!!(fp.optimalTilingFeatures&VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT),fp.optimalTilingFeatures);
    }
    n=256; rc=vkEnumerateDeviceExtensionProperties(dev,NULL,&n,ext);
    note("Device extensions: %d count=%u",rc,n);
    if (rc!=VK_SUCCESS || n>256) goto done;
    note("VK_KHR_swapchain=%d (presence only)",extension(ext,n,"VK_KHR_swapchain"));
    VkQueueFamilyProperties families[32]; n=32;
    vkGetPhysicalDeviceQueueFamilyProperties(dev,&n,families);
    if (!n || n>32) goto done;
    uint32_t family=UINT32_MAX;
    for (uint32_t i=0;i<n;i++) {
        note("Queue family %u flags=0x%x count=%u",i,families[i].queueFlags,families[i].queueCount);
        if (family==UINT32_MAX && families[i].queueCount &&
            (families[i].queueFlags&VK_QUEUE_GRAPHICS_BIT)) family=i;
    }
    if (family==UINT32_MAX) goto done;
    float priority=1.f;
    VkDeviceQueueCreateInfo qi={.sType=VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,.queueFamilyIndex=family,.queueCount=1,.pQueuePriorities=&priority};
    VkDeviceCreateInfo di={.sType=VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,.queueCreateInfoCount=1,.pQueueCreateInfos=&qi};
    rc=vkCreateDevice(dev,&di,NULL,&device); note("vkCreateDevice: %d",rc);
    if (rc!=VK_SUCCESS) goto done;
    VkQueue q; vkGetDeviceQueue(device,family,0,&q);
    VkBufferCreateInfo bi={.sType=VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,.size=4096,.usage=VK_BUFFER_USAGE_TRANSFER_DST_BIT,.sharingMode=VK_SHARING_MODE_EXCLUSIVE};
    rc=vkCreateBuffer(device,&bi,NULL,&buffer); note("vkCreateBuffer: %d",rc);
    if (rc!=VK_SUCCESS) goto done;
    VkMemoryRequirements req; vkGetBufferMemoryRequirements(device,buffer,&req);
    VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(dev,&mp);
    uint32_t type=UINT32_MAX;
    const VkMemoryPropertyFlags need=VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    for (uint32_t i=0;i<mp.memoryTypeCount;i++) if ((req.memoryTypeBits&(1u<<i)) && (mp.memoryTypes[i].propertyFlags&need)==need) {type=i;break;}
    note("Buffer allocation bytes=%llu type=%u", (unsigned long long)req.size,type);
    if (type==UINT32_MAX || req.size>16*1024*1024 || req.size<4096) goto done;
    VkMemoryAllocateInfo mi={.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,.allocationSize=req.size,.memoryTypeIndex=type};
    rc=vkAllocateMemory(device,&mi,NULL,&memory); note("vkAllocateMemory: %d",rc); if (rc!=VK_SUCCESS) goto done;
    rc=vkBindBufferMemory(device,buffer,memory,0); note("vkBindBufferMemory: %d",rc); if (rc!=VK_SUCCESS) goto done;
    rc=vkMapMemory(device,memory,0,VK_WHOLE_SIZE,0,&mapped); note("vkMapMemory: %d",rc); if (rc!=VK_SUCCESS) {mapped=NULL;goto done;}
    // GPU writes a nonzero pattern; CPU initializes a distinct value.
    memset(mapped,0,4096);
    VkCommandPoolCreateInfo pi={.sType=VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,.queueFamilyIndex=family};
    rc=vkCreateCommandPool(device,&pi,NULL,&pool); note("vkCreateCommandPool: %d",rc); if (rc!=VK_SUCCESS) goto done;
    VkCommandBuffer cb;
    VkCommandBufferAllocateInfo ci={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,.commandPool=pool,.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY,.commandBufferCount=1};
    rc=vkAllocateCommandBuffers(device,&ci,&cb); note("vkAllocateCommandBuffers: %d",rc); if (rc!=VK_SUCCESS) goto done;
    VkCommandBufferBeginInfo begin={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
    rc=vkBeginCommandBuffer(cb,&begin); note("vkBeginCommandBuffer: %d",rc); if (rc!=VK_SUCCESS) goto done;
    vkCmdFillBuffer(cb,buffer,0,4096,0x1234abcd);
    VkMemoryBarrier barrier={.sType=VK_STRUCTURE_TYPE_MEMORY_BARRIER,.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT,.dstAccessMask=VK_ACCESS_HOST_READ_BIT};
    vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&barrier,0,NULL,0,NULL);
    rc=vkEndCommandBuffer(cb); note("vkEndCommandBuffer: %d",rc); if (rc!=VK_SUCCESS) goto done;
    VkFenceCreateInfo fi={.sType=VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    rc=vkCreateFence(device,&fi,NULL,&fence); note("vkCreateFence: %d",rc); if (rc!=VK_SUCCESS) goto done;
    VkSubmitInfo si={.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.commandBufferCount=1,.pCommandBuffers=&cb};
    note("Submitting GPU fill (one 4 KiB buffer)");
    rc=vkQueueSubmit(q,1,&si,fence); note("vkQueueSubmit: %d",rc);
    if (rc!=VK_SUCCESS) {note("Submission error: exit without freeing potentially live GPU resources");return 2;}
    rc=vkWaitForFences(device,1,&fence,VK_TRUE,5000000000ull);
    note("vkWaitForFences (5 s): %d",rc);
    if (rc!=VK_SUCCESS) {note("Completion unverified: exit without freeing in-flight resources");return 2;}
    unsigned bad=0;
    for (unsigned i=0;i<1024;i++) if (((const uint32_t*)mapped)[i]!=0x1234abcd) bad++;
    note("Vulkan GPU fill/readback: %s mismatched words=%u",bad?"FAIL":"PASS",bad);
    result=bad?1:0;
done:
    if (fence) vkDestroyFence(device,fence,NULL);
    if (pool) vkDestroyCommandPool(device,pool,NULL);
    if (mapped) vkUnmapMemory(device,memory);
    if (buffer) vkDestroyBuffer(device,buffer,NULL);
    if (memory) vkFreeMemory(device,memory,NULL);
    if (device) vkDestroyDevice(device,NULL);
    if (instance) vkDestroyInstance(instance,NULL);
    note("Vulkan cleanup returned; result=%d",result);
    return result;
}
int main(void) {
    consoleInit(NULL);
    padConfigureInput(1,HidNpadStyleSet_NpadStandard);
    PadState pad; padInitializeDefault(&pad);
    const char *path="sdmc:/rimdroid-nx2-waylith.log";
    int fd=open(path,O_WRONLY|O_CREAT|O_APPEND,0600);
    if (fd>=0) { logfile=fdopen(fd,"a"); if (!logfile) close(fd); }
    time_t now=time(NULL);
    note("----- Boot: Waylith v0.0.2 timestamp=%lld -----",(long long)now);
    printf("RimDroid-NX2 Waylith v0.0.2\nNative Vulkan diagnostic only.\n");
    printf("RimWorld target: 1.7.5028 rev893 Linux\n");
    printf("CoreCLR/game execution BLOCKED (not linked).\n");
    printf("A: run once; +: exit\nLog: %s\n",logfile?path:"UNAVAILABLE; probe blocked");
    note("Waylith v0.0.2; target 1.7.5028 rev893; native probe only");
    bool ran=false;
    while (appletMainLoop()) {
        padUpdate(&pad); u64 down=padGetButtonsDown(&pad);
        if (down&HidNpadButton_Plus) break;
        if ((down&HidNpadButton_A)&&!ran&&logfile) {
            ran=true;
            note("Starting direct native Vulkan test; console closed for GPU ownership");
            consoleExit(NULL);
            int rc=probe();
            note("Vulkan platform probe result=%d; no window/presentation or engine execution tested",rc);
            if (rc==2) {fclose(logfile);return 1;}
            consoleInit(NULL);
            printf("Waylith Vulkan diagnostic: %s\nLog: %s\n+ exits\n",rc==0?"PASS":"FAIL",path);
        }
        consoleUpdate(NULL);
    }
    note("Diagnostics exit requested");
    if (logfile) fsync(fileno(logfile));
    if (logfile) fclose(logfile);
    consoleExit(NULL); return 0;
}
