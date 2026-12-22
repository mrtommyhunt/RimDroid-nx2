// Fixed single-window Waylith path only. A reuse consumes one successful
// acquire/present pair. Never call the driver while holding this lock.
#include <stdatomic.h>
typedef struct {
    VkDevice device;
    VkSwapchainKHR handle;
    VkSwapchainCreateInfoKHR info;
    unsigned refs, acquired, index, ready, blocked;
} View99;
static View99 views99[4];
static atomic_flag lock99=ATOMIC_FLAG_INIT;
static void enter99(void){while(atomic_flag_test_and_set(&lock99)){}}
static void leave99(void){atomic_flag_clear(&lock99);}
static View99* find99(VkSwapchainKHR h){
    for(unsigned i=0;i<4;i++)if(views99[i].handle==h)return &views99[i];
    return NULL;
}
static int simple99(const VkSwapchainCreateInfoKHR* c){
    return c && !c->pNext && !c->flags && c->imageSharingMode==VK_SHARING_MODE_EXCLUSIVE &&
        c->imageArrayLayers==1 && c->minImageCount==3 && c->imageExtent.width==1280 &&
        c->imageExtent.height==720 && c->imageFormat==VK_FORMAT_R8G8B8A8_UNORM &&
        c->presentMode==VK_PRESENT_MODE_FIFO_KHR;
}
static void remember99(VkDevice d,VkSwapchainKHR h,const VkSwapchainCreateInfoKHR* c){
    if(!h || !simple99(c))return;
    enter99();
    View99* v=find99(VK_NULL_HANDLE);
    if(v){
        *v=(View99){.device=d,.handle=h,.info=*c,.refs=1};
        v->info.pQueueFamilyIndices=NULL;
        v->info.oldSwapchain=VK_NULL_HANDLE;
    }
    leave99();
}
static int reuse99(VkDevice d,const VkSwapchainCreateInfoKHR* c,VkSwapchainKHR* out,int allow){
    if(!c || !c->oldSwapchain)return 0;
    int ok=0;
    enter99();
    View99* v=find99(c->oldSwapchain);
    if(v && v->device==d){
        const VkSwapchainCreateInfoKHR* x=&v->info;
        if(allow && out && simple99(c) && !v->blocked && v->ready && !v->acquired &&
           v->refs==1 && c->surface==x->surface && c->imageColorSpace==x->imageColorSpace &&
           c->imageUsage==x->imageUsage && c->preTransform==x->preTransform &&
           c->compositeAlpha==x->compositeAlpha && c->clipped==x->clipped){
            v->refs++;v->ready=0;*out=v->handle;ok=1;
        }else v->blocked=1;
    }
    leave99();
    return ok;
}
static void acquire99(VkSwapchainKHR h,VkResult rc,const uint32_t* index){
    if(!h)return;
    enter99();
    View99* v=find99(h);
    if(v){
        v->ready=0;
        if(rc!=VK_SUCCESS || !index || v->acquired)v->blocked=1;
        else{v->acquired=1;v->index=*index;}
    }
    leave99();
}
static void present99(const VkPresentInfoKHR* p,VkResult rc){
    if(!p || !p->pSwapchains)return;
    enter99();
    for(uint32_t i=0;i<p->swapchainCount;i++){
        View99* v=find99(p->pSwapchains[i]);
        if(!v || !v->handle)continue;
        if(rc!=VK_SUCCESS || p->swapchainCount!=1 || !p->pImageIndices || !v->acquired ||
           v->index!=p->pImageIndices[i] || (p->pResults && p->pResults[i]!=VK_SUCCESS))
            v->blocked=1;
        v->acquired=0;v->ready=!v->blocked;
    }
    leave99();
}
static int keep99(VkDevice d,VkSwapchainKHR h){
    if(!h)return 0;
    enter99();
    View99* v=find99(h);
    int keep=0;
    if(v && v->device==d){
        if(--v->refs)keep=1;
        else *v=(View99){0};
    }
    leave99();
    return keep;
}
