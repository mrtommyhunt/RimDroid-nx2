# SPDX-License-Identifier: GPL-3.0-or-later
# Build the integrated driver from the hardware-tested Alpha020 display source.
from pathlib import Path
here=Path(__file__).resolve().parent
s=(here.parent/'waylith-alpha020/display.c').read_text().split('int main(void)')[0]
def change(a,b):
 global s
 assert s.count(a)==1,a
 s=s.replace(a,b)
change('record("%s -> %d",#call,(int)r_);','if(!frames || r_!=VK_SUCCESS)record("%s -> %d",#call,(int)r_);')
change('static int display(void){','''static unsigned frames;
static PadState input;
int rd21Present(FILE *log,int index,int state){
    journal=log;''')
for a in ['VkInstance instance=0; VkSurfaceKHR surface=0; VkDevice dev=0; VkSwapchainKHR chain=0;', 'VkImageView view=0; VkRenderPass pass=0; VkFramebuffer fb=0; VkCommandPool pool=0;','VkSemaphore available=0,finished=0; VkFence fence=0;']:
 change(a,'static '+a.replace('; Vk','; static Vk'))
change('int result=1; bool pending=false;', '''int result=-1; bool pending=false;
    static VkQueue queue; static VkImage images[16]; static uint32_t nImages,familyIndex;
    static VkExtent2D extent; static VkFormat format;
    static VkSemaphore presentReady[16];
    if(index==-1){result=0;goto done;}
    if(frames)goto render;
    padInitializeDefault(&input);
    record("Alpha021 native Vulkan initialization from managed caller");''')
change('VkQueue queue;vkGetDeviceQueue','vkGetDeviceQueue')
change('VkImage images[16];n=16;', 'n=16;')
change('CHECK(vkCreateSemaphore(dev,&si,NULL,&finished));','''nImages=n;familyIndex=family;extent=size;format=sc.imageFormat;
    for(unsigned i=0;i<n;i++){CHECK(vkCreateSemaphore(dev,&si,NULL,&presentReady[i]));}''')
change('    uint32_t idx=0;', '''render:;
    uint32_t idx=0;''')
change('record("Acquire rc=%d image=%u",ar,idx);','if(!frames || ar!=VK_SUCCESS)record("Acquire rc=%d image=%u",ar,idx);')
change('pending=true; NEED(idx<n);','pending=true; NEED(idx<nImages);finished=presentReady[idx];')
i=s.index('    VkImageViewCreateInfo');j=s.index('    record("Submitting')
s=s[:i]+s[i:j].replace('sc.imageFormat','format').replace('size.width','extent.width').replace('size.height','extent.height').replace('},size}', '},extent}').replace('queueFamilyIndex=family','queueFamilyIndex=familyIndex')+s[j:]
i=s.index('    VkClearValue colors');j=s.index('    vkCmdEndRenderPass')
s=s[:i]+'''    VkClearValue bg={.color.float32={0.01f,0.02f,0.06f,1}};
    VkRenderPassBeginInfo bi={.sType=VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,.renderPass=pass,.framebuffer=fb,
        .renderArea={{0,0},extent},.clearValueCount=1,.pClearValues=&bg};
    vkCmdBeginRenderPass(cb,&bi,VK_SUBPASS_CONTENTS_INLINE);
    VkClearValue cyan={.color.float32={0.01f,0.8f,0.95f,1}},orange={.color.float32={1,0.33f,0.02f,1}};
    uint32_t width=extent.width/10+1;
    VkClearAttachment ca={.aspectMask=VK_IMAGE_ASPECT_COLOR_BIT,.clearValue=(state&256)?orange:cyan};
    VkClearRect rect={.rect={{(int32_t)(((uint64_t)(extent.width-width)*(state&255))/119),0},{width,extent.height}},.layerCount=1};
    vkCmdClearAttachments(cb,1,&ca,1,&rect);
''' + s[j:]
i=s.index('    record("Submitting');j=s.index('    if(dev){',i)
s=s[:i]+'''    VkResult pr=vkQueuePresentKHR(queue,&pi);
    if(!frames || pr!=VK_SUCCESS)record("Present rc=%d",pr);
    NEED(pr==VK_SUCCESS||pr==VK_SUBOPTIMAL_KHR);
    // Fence completion permits destruction of render resources. Reuse the
    // presentation semaphore only on reacquisition of its own image.
    vkDestroyCommandPool(dev,pool,NULL);pool=0;
    vkDestroyFramebuffer(dev,fb,NULL);fb=0;
    vkDestroyRenderPass(dev,pass,NULL);pass=0;
    vkDestroyImageView(dev,view,NULL);view=0;
    CHECK(vkResetFences(dev,1,&fence));
    frames++;
    if(frames==1 || !(frames%120))record("Managed Vulkan frames=%u",frames);
    if(!appletMainLoop())return 2;
    padUpdate(&input);
    u64 down=padGetButtonsDown(&input);
    if(down&HidNpadButton_A)record("A pressed; passing palette change to C#");
    return ((down&HidNpadButton_A)?1:0)|((down&HidNpadButton_Plus)?2:0);
done:
    if(pending || (dev && vkDeviceWaitIdle(dev)!=VK_SUCCESS)){record("GPU completion uncertain; process teardown");svcExitProcess();}
''' +s[j:]
change('if(finished)vkDestroySemaphore(dev,finished,NULL);','for(unsigned i=0;i<nImages;i++)if(presentReady[i])vkDestroySemaphore(dev,presentReady[i],NULL);')
Path('display/bridge.c').write_text(s)
