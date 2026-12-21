// SPDX-License-Identifier: GPL-3.0-or-later
#define VK_USE_PLATFORM_VI_NN 1
#include <switch.h>
#include <vulkan/vulkan.h>
#include <stdio.h>
#include <unistd.h>
#include <time.h>
#include <stdarg.h>
static FILE *journal;
static void record(const char *fmt,...){
    va_list ap; va_start(ap,fmt); vfprintf(journal,fmt,ap); va_end(ap);
    fputc('\n',journal); fflush(journal); fsync(fileno(journal));
}
#define CHECK(call) do{VkResult r_=(call);record("%s -> %d",#call,(int)r_);if(r_!=VK_SUCCESS)goto done;}while(0)
#define NEED(x) do{if(!(x)){record("Blocked at %s",#x);goto done;}}while(0)
static uint32_t bound(uint32_t v,uint32_t lo,uint32_t hi){return v<lo?lo:v>hi?hi:v;}
static int display(void){
    VkInstance instance=0; VkSurfaceKHR surface=0; VkDevice dev=0; VkSwapchainKHR chain=0;
    VkImageView view=0; VkRenderPass pass=0; VkFramebuffer fb=0; VkCommandPool pool=0;
    VkSemaphore available=0,finished=0; VkFence fence=0;
    int result=1; bool pending=false;
    const char *extensions[]={"VK_KHR_surface","VK_NN_vi_surface"};
    VkApplicationInfo app={.sType=VK_STRUCTURE_TYPE_APPLICATION_INFO,.pApplicationName="Waylith display",.apiVersion=VK_API_VERSION_1_3};
    VkInstanceCreateInfo ci={.sType=VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,.pApplicationInfo=&app,.enabledExtensionCount=2,.ppEnabledExtensionNames=extensions};
    CHECK(vkCreateInstance(&ci,NULL,&instance));
    PFN_vkCreateViSurfaceNN make=(PFN_vkCreateViSurfaceNN)vkGetInstanceProcAddr(instance,"vkCreateViSurfaceNN");
    NWindow *win=nwindowGetDefault(); NEED(make && win);
    VkViSurfaceCreateInfoNN vi={.sType=VK_STRUCTURE_TYPE_VI_SURFACE_CREATE_INFO_NN,.window=win};
    record("Creating default NWindow surface");
    CHECK(make(instance,&vi,NULL,&surface));
    uint32_t n=4; VkPhysicalDevice devices[4]; CHECK(vkEnumeratePhysicalDevices(instance,&n,devices)); NEED(n);
    VkPhysicalDevice gpu=devices[0]; VkQueueFamilyProperties props[32]; n=32;
    vkGetPhysicalDeviceQueueFamilyProperties(gpu,&n,props);
    uint32_t family=UINT32_MAX;
    for(uint32_t i=0;i<n;i++){
        VkBool32 yes=0; CHECK(vkGetPhysicalDeviceSurfaceSupportKHR(gpu,i,surface,&yes));
        record("queue %u graphics=%u present=%u",i,props[i].queueFlags&VK_QUEUE_GRAPHICS_BIT,yes);
        if(yes && props[i].queueCount && (props[i].queueFlags&VK_QUEUE_GRAPHICS_BIT)) {family=i;break;}
    }
    NEED(family!=UINT32_MAX);
    VkSurfaceCapabilitiesKHR caps; CHECK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(gpu,surface,&caps));
    NEED(caps.supportedUsageFlags&VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
    VkSurfaceFormatKHR formats[64]; n=64; CHECK(vkGetPhysicalDeviceSurfaceFormatsKHR(gpu,surface,&n,formats));
    uint32_t pick=UINT32_MAX;
    for(uint32_t i=0;i<n;i++){
        VkFormat f=formats[i].format;
        if(f==VK_FORMAT_B8G8R8A8_UNORM||f==VK_FORMAT_R8G8B8A8_UNORM||f==VK_FORMAT_B8G8R8A8_SRGB||f==VK_FORMAT_R8G8B8A8_SRGB){pick=i;break;}
    }
    NEED(pick!=UINT32_MAX);
    VkPresentModeKHR modes[32]; n=32; CHECK(vkGetPhysicalDeviceSurfacePresentModesKHR(gpu,surface,&n,modes));
    bool fifo=false;for(uint32_t i=0;i<n;i++)if(modes[i]==VK_PRESENT_MODE_FIFO_KHR)fifo=true;
    NEED(fifo && caps.supportedCompositeAlpha);
    VkExtent2D size=caps.currentExtent;
    if(size.width==UINT32_MAX){
        u32 w=0,h=0; NEED(R_SUCCEEDED(nwindowGetDimensions(win,&w,&h)));
        size.width=bound(w,caps.minImageExtent.width,caps.maxImageExtent.width);
        size.height=bound(h,caps.minImageExtent.height,caps.maxImageExtent.height);
    }
    NEED(size.width>=3 && size.height);
    record("Surface %ux%u format=%d FIFO",size.width,size.height,formats[pick].format);
    float priority=1;
    VkDeviceQueueCreateInfo qi={.sType=VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,.queueFamilyIndex=family,.queueCount=1,.pQueuePriorities=&priority};
    const char *swap="VK_KHR_swapchain";
    VkDeviceCreateInfo dc={.sType=VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,.queueCreateInfoCount=1,.pQueueCreateInfos=&qi,.enabledExtensionCount=1,.ppEnabledExtensionNames=&swap};
    CHECK(vkCreateDevice(gpu,&dc,NULL,&dev));
    VkQueue queue;vkGetDeviceQueue(dev,family,0,&queue);
    uint32_t count=bound(3,caps.minImageCount,caps.maxImageCount?caps.maxImageCount:UINT32_MAX);
    VkSwapchainCreateInfoKHR sc={.sType=VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,.surface=surface,.minImageCount=count,
        .imageFormat=formats[pick].format,.imageColorSpace=formats[pick].colorSpace,.imageExtent=size,.imageArrayLayers=1,
        .imageUsage=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,.imageSharingMode=VK_SHARING_MODE_EXCLUSIVE,.preTransform=caps.currentTransform,
        .compositeAlpha=caps.supportedCompositeAlpha & (0u-caps.supportedCompositeAlpha),.presentMode=VK_PRESENT_MODE_FIFO_KHR,.clipped=VK_TRUE};
    CHECK(vkCreateSwapchainKHR(dev,&sc,NULL,&chain));
    VkImage images[16];n=16;CHECK(vkGetSwapchainImagesKHR(dev,chain,&n,images));
    VkSemaphoreCreateInfo si={.sType=VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    CHECK(vkCreateSemaphore(dev,&si,NULL,&available));CHECK(vkCreateSemaphore(dev,&si,NULL,&finished));
    VkFenceCreateInfo fi={.sType=VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};CHECK(vkCreateFence(dev,&fi,NULL,&fence));
    uint32_t idx=0;
    record("Acquiring one frame");
    VkResult ar=vkAcquireNextImageKHR(dev,chain,5000000000ULL,available,0,&idx);
    record("Acquire rc=%d image=%u",ar,idx);NEED(ar==VK_SUCCESS||ar==VK_SUBOPTIMAL_KHR);
    pending=true; NEED(idx<n);
    VkImageViewCreateInfo iv={.sType=VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,.image=images[idx],.viewType=VK_IMAGE_VIEW_TYPE_2D,
        .format=sc.imageFormat,.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1}};
    CHECK(vkCreateImageView(dev,&iv,NULL,&view));
    VkAttachmentDescription ad={.format=sc.imageFormat,.samples=VK_SAMPLE_COUNT_1_BIT,.loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp=VK_ATTACHMENT_STORE_OP_STORE,.stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE,.stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE,
        .initialLayout=VK_IMAGE_LAYOUT_UNDEFINED,.finalLayout=VK_IMAGE_LAYOUT_PRESENT_SRC_KHR};
    VkAttachmentReference ref={0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkSubpassDescription sub={.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS,.colorAttachmentCount=1,.pColorAttachments=&ref};
    VkSubpassDependency dep={.srcSubpass=VK_SUBPASS_EXTERNAL,.dstSubpass=0,.srcStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        .dstStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,.dstAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT};
    VkRenderPassCreateInfo rp={.sType=VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,.attachmentCount=1,.pAttachments=&ad,
        .subpassCount=1,.pSubpasses=&sub,.dependencyCount=1,.pDependencies=&dep};
    CHECK(vkCreateRenderPass(dev,&rp,NULL,&pass));
    VkFramebufferCreateInfo fc={.sType=VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,.renderPass=pass,.attachmentCount=1,
        .pAttachments=&view,.width=size.width,.height=size.height,.layers=1};
    CHECK(vkCreateFramebuffer(dev,&fc,NULL,&fb));
    VkCommandPoolCreateInfo pc={.sType=VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,.queueFamilyIndex=family};
    CHECK(vkCreateCommandPool(dev,&pc,NULL,&pool));
    VkCommandBuffer cb;
    VkCommandBufferAllocateInfo alloc={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,.commandPool=pool,.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY,.commandBufferCount=1};
    CHECK(vkAllocateCommandBuffers(dev,&alloc,&cb));
    VkCommandBufferBeginInfo begin={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
    CHECK(vkBeginCommandBuffer(cb,&begin));
    VkClearValue colors[3]={ {.color.float32={0.01f,0.65f,0.85f,1}}, {.color.float32={0.015f,0.02f,0.08f,1}}, {.color.float32={1,0.38f,0.025f,1}} };
    VkRenderPassBeginInfo bi={.sType=VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,.renderPass=pass,.framebuffer=fb,
        .renderArea={{0,0},size},.clearValueCount=1,.pClearValues=colors};
    vkCmdBeginRenderPass(cb,&bi,VK_SUBPASS_CONTENTS_INLINE);
    for(uint32_t i=1;i<3;i++){
        uint32_t x=size.width*i/3;
        VkClearAttachment ca={.aspectMask=VK_IMAGE_ASPECT_COLOR_BIT,.clearValue=colors[i]};
        VkClearRect rect={.rect={{(int32_t)x,0},{size.width*(i+1)/3-x,size.height}},.layerCount=1};
        vkCmdClearAttachments(cb,1,&ca,1,&rect);
    }
    vkCmdEndRenderPass(cb);CHECK(vkEndCommandBuffer(cb));
    VkPipelineStageFlags wait=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo submit={.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.waitSemaphoreCount=1,.pWaitSemaphores=&available,.pWaitDstStageMask=&wait,
        .commandBufferCount=1,.pCommandBuffers=&cb,.signalSemaphoreCount=1,.pSignalSemaphores=&finished};
    CHECK(vkQueueSubmit(queue,1,&submit,fence));
    CHECK(vkWaitForFences(dev,1,&fence,VK_TRUE,5000000000ULL));
    VkPresentInfoKHR pi={.sType=VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,.waitSemaphoreCount=1,.pWaitSemaphores=&finished,.swapchainCount=1,.pSwapchains=&chain,.pImageIndices=&idx};
    record("Submitting cyan, navy and orange bands");
    VkResult pr=vkQueuePresentKHR(queue,&pi);record("Present rc=%d",pr);NEED(pr==VK_SUCCESS||pr==VK_SUBOPTIMAL_KHR);
    for(int t=0;t<300 && appletMainLoop();t++)svcSleepThread(16666667);
    CHECK(vkDeviceWaitIdle(dev));pending=false;
    record("Presentation accepted; visual confirmation required");result=0;
done:
    if(pending){record("Completion uncertain; leaving resources for process teardown");return 2;}
    if(dev){
        if(pool)vkDestroyCommandPool(dev,pool,NULL);
        if(fb)vkDestroyFramebuffer(dev,fb,NULL);
        if(pass)vkDestroyRenderPass(dev,pass,NULL);
        if(view)vkDestroyImageView(dev,view,NULL);
        if(fence)vkDestroyFence(dev,fence,NULL);
        if(finished)vkDestroySemaphore(dev,finished,NULL);
        if(available)vkDestroySemaphore(dev,available,NULL);
        if(chain)vkDestroySwapchainKHR(dev,chain,NULL);
        vkDestroyDevice(dev,NULL);
    }
    if(surface)vkDestroySurfaceKHR(instance,surface,NULL);
    if(instance)vkDestroyInstance(instance,NULL);
    return result;
}
int main(void){
    journal=fopen("sdmc:/rimdroid-nx2-waylith.log","a");
    if(!journal)return 1;
    record("\n----- Boot: Waylith alpha071 standalone Vulkan timestamp=%lld -----",(long long)time(NULL));
    int rc=display();record("Display diagnostic returned %d",rc);fclose(journal);
    if(rc==2)svcExitProcess();
    return rc;
}

