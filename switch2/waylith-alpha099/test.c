#include <vulkan/vulkan.h>
#include <assert.h>
#include "views99.h"
int main(void){
    VkDevice d=(VkDevice)(uintptr_t)1;
    VkSwapchainKHR h=(VkSwapchainKHR)(uintptr_t)2,out=0;
    VkSwapchainCreateInfoKHR c={.imageArrayLayers=1,.minImageCount=3,.imageExtent={1280,720},
        .imageFormat=VK_FORMAT_R8G8B8A8_UNORM,.presentMode=VK_PRESENT_MODE_FIFO_KHR,.oldSwapchain=h};
    uint32_t ix=0;
    VkPresentInfoKHR p={.swapchainCount=1,.pSwapchains=&h,.pImageIndices=&ix};
    remember99(d,h,&c);
    for(unsigned i=0;i<30000;i++){
        ix=i%3;
        acquire99(h,VK_SUCCESS,&ix);
        present99(&p,VK_SUCCESS);
        assert(reuse99(d,&c,&out,1) && out==h);
        assert(keep99(d,h));
    }
    assert(!keep99(d,h));
    for(unsigned i=0;i<7;i++){
        remember99(d,h,&c);
        acquire99(h,i==0?VK_SUBOPTIMAL_KHR:VK_SUCCESS,&ix);
        if(i!=1)present99(&p,i==2?VK_ERROR_OUT_OF_DATE_KHR:VK_SUCCESS);
        VkSwapchainCreateInfoKHR other=c;
        if(i==3)other.imageUsage++;
        if(i==4)other.pNext=&p;
        if(i==5)other.imageExtent.width++;
        assert(!reuse99(d,&other,&out,i!=6));
        assert(!keep99(d,h));
    }
    remember99(d,h,&c);
    acquire99(h,VK_SUCCESS,&ix);
    present99(&p,VK_SUCCESS);
    assert(reuse99(d,&c,&out,1));
    assert(!reuse99(d,&c,&out,1));
    assert(keep99(d,h) && !keep99(d,h));
}
