/* Independent title-owned FIFO display path. No access to other applications. */
#ifndef UFG_DISPLAY_H
#define UFG_DISPLAY_H
#ifdef UFG_NATIVE_TITLE
#include "videoout_trace.h"
#endif
#define DISPLAY_MAX 16
#define DTRY(x) do { VkResult r_=(x); if(r_!=VK_SUCCESS){fprintf(stderr,"UFG_DISPLAY_FAIL %s=%d\n",#x,r_);return 0;} } while(0)
typedef struct {
    VkSurfaceKHR surface;
    VkSwapchainKHR swap;
    VkImage images[DISPLAY_MAX];
    VkSemaphore ready[DISPLAY_MAX], acquired;
    VkCommandPool pool;
    VkCommandBuffer cmd;
    VkFence fence;
    uint32_t count, refresh;
    uint64_t submitted;
#ifdef UFG_NATIVE_TITLE
    uint64_t queued_total;
    UfgFlipTrace flips;
#endif
} UfgDisplay;

static int display_surface(UfgDisplay *d,VkInstance instance,VkPhysicalDevice gpu,uint32_t width,uint32_t height){
    uint32_t n=DISPLAY_MAX;
    VkDisplayPropertiesKHR displays[DISPLAY_MAX];
    DTRY(vkGetPhysicalDeviceDisplayPropertiesKHR(gpu,&n,displays));
    for(uint32_t i=0;i<n;i++){
        uint32_t m=DISPLAY_MAX;
        VkDisplayModePropertiesKHR modes[DISPLAY_MAX];
        DTRY(vkGetDisplayModePropertiesKHR(gpu,displays[i].display,&m,modes));
        for(uint32_t j=0;j<m;j++){
            VkDisplayModeParametersKHR p=modes[j].parameters;
            if(p.visibleRegion.width!=width || p.visibleRegion.height!=height ||
               p.refreshRate<59000 || p.refreshRate>61000)continue;
            uint32_t planes=DISPLAY_MAX;
            VkDisplayPlanePropertiesKHR pp[DISPLAY_MAX];
            DTRY(vkGetPhysicalDeviceDisplayPlanePropertiesKHR(gpu,&planes,pp));
            for(uint32_t k=0;k<planes;k++){
                if(pp[k].currentDisplay && pp[k].currentDisplay!=displays[i].display)continue;
                VkDisplayKHR supported[DISPLAY_MAX];uint32_t count=DISPLAY_MAX;
                DTRY(vkGetDisplayPlaneSupportedDisplaysKHR(gpu,k,&count,supported));
                for(uint32_t a=0;a<count;a++)if(supported[a]==displays[i].display){
                    VkDisplayPlaneCapabilitiesKHR caps;
                    DTRY(vkGetDisplayPlaneCapabilitiesKHR(gpu,modes[j].displayMode,k,&caps));
                    if(!(caps.supportedAlpha&VK_DISPLAY_PLANE_ALPHA_OPAQUE_BIT_KHR))continue;
                    VkDisplaySurfaceCreateInfoKHR ci={.sType=VK_STRUCTURE_TYPE_DISPLAY_SURFACE_CREATE_INFO_KHR,
                       .displayMode=modes[j].displayMode,.planeIndex=k,.planeStackIndex=pp[k].currentStackIndex,
                       .transform=VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR,.globalAlpha=1,
                       .alphaMode=VK_DISPLAY_PLANE_ALPHA_OPAQUE_BIT_KHR,.imageExtent={width,height}};
                    DTRY(vkCreateDisplayPlaneSurfaceKHR(instance,&ci,NULL,&d->surface));
                    d->refresh=p.refreshRate;
                    fprintf(stderr,"UFG_DISPLAY_MODE %ux%u refresh_millihz=%u\n",width,height,d->refresh);
                    return 1;
                }
            }
        }
    }
    fputs("UFG_DISPLAY_FAIL no_1440p_60hz_plane\n",stderr);
    return 0;
}
static int display_init(UfgDisplay *d,VkPhysicalDevice gpu,VkDevice dev,uint32_t family,uint32_t width,uint32_t height){
    VkSurfaceCapabilitiesKHR caps;
    DTRY(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(gpu,d->surface,&caps));
    VkImageUsageFlags usage=VK_IMAGE_USAGE_TRANSFER_DST_BIT|VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    if((caps.supportedUsageFlags&usage)!=usage || caps.currentExtent.width!=width || caps.currentExtent.height!=height ||
       !(caps.supportedCompositeAlpha&VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR)){
        fputs("UFG_DISPLAY_FAIL unsupported_surface_usage_or_extent\n",stderr);return 0;
    }
    uint32_t n=DISPLAY_MAX;VkSurfaceFormatKHR formats[DISPLAY_MAX];
    DTRY(vkGetPhysicalDeviceSurfaceFormatsKHR(gpu,d->surface,&n,formats));
    VkSurfaceFormatKHR format={0};int found=0;
    for(uint32_t i=0;i<n;i++)if(formats[i].format==VK_FORMAT_B8G8R8A8_UNORM){format=formats[i];found=1;break;}
    if(!found)return 0;
    uint32_t min=caps.minImageCount>3?caps.minImageCount:3;
    if(min>DISPLAY_MAX || (caps.maxImageCount && min>caps.maxImageCount))return 0;
    VkSwapchainCreateInfoKHR ci={.sType=VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,.surface=d->surface,
       .minImageCount=min,.imageFormat=format.format,.imageColorSpace=format.colorSpace,.imageExtent={width,height},
       .imageArrayLayers=1,.imageUsage=usage,.imageSharingMode=VK_SHARING_MODE_EXCLUSIVE,
       .preTransform=caps.currentTransform,.compositeAlpha=VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
       .presentMode=VK_PRESENT_MODE_FIFO_KHR,.clipped=VK_TRUE};
    DTRY(vkCreateSwapchainKHR(dev,&ci,NULL,&d->swap));
    d->count=DISPLAY_MAX;DTRY(vkGetSwapchainImagesKHR(dev,d->swap,&d->count,d->images));
    VkSemaphoreCreateInfo si={.sType=VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    DTRY(vkCreateSemaphore(dev,&si,NULL,&d->acquired));
    for(uint32_t i=0;i<d->count;i++)DTRY(vkCreateSemaphore(dev,&si,NULL,&d->ready[i]));
    VkCommandPoolCreateInfo pi={.sType=VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,.queueFamilyIndex=family};
    DTRY(vkCreateCommandPool(dev,&pi,NULL,&d->pool));
    VkCommandBufferAllocateInfo ai={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,.commandPool=d->pool,
        .level=VK_COMMAND_BUFFER_LEVEL_PRIMARY,.commandBufferCount=1};
    DTRY(vkAllocateCommandBuffers(dev,&ai,&d->cmd));
    VkFenceCreateInfo fi={.sType=VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    DTRY(vkCreateFence(dev,&fi,NULL,&d->fence));
    return 1;
}
#include "lsfg_blit.h"
static int display_frame_source(UfgDisplay *d,VkDevice dev,VkQueue queue,VkBuffer src,uint32_t w,uint32_t h,
                                VkImage generated,const VkBufferImageCopy *hud,uint32_t hud_count){
#ifdef UFG_NATIVE_TITLE
    ufg_videoout_sample(&d->flips,d->queued_total);
#endif
    uint32_t i=0;
    DTRY(vkAcquireNextImageKHR(dev,d->swap,UINT64_C(2000000000),d->acquired,0,&i));
    if(i>=d->count)return 0;
    DTRY(vkResetCommandBuffer(d->cmd,0));
    VkCommandBufferBeginInfo begin={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
    DTRY(vkBeginCommandBuffer(d->cmd,&begin));
    /* Inputs are coherent host writes or prior compute shader output on the same queue. */
    VkMemoryBarrier source={.sType=VK_STRUCTURE_TYPE_MEMORY_BARRIER,
        .srcAccessMask=VK_ACCESS_HOST_WRITE_BIT|VK_ACCESS_SHADER_WRITE_BIT,.dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT};
    VkImageMemoryBarrier barrier={.sType=VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,.dstAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT,
        .oldLayout=VK_IMAGE_LAYOUT_UNDEFINED,.newLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        .srcQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,
        .image=d->images[i],.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1}};
    vkCmdPipelineBarrier(d->cmd,VK_PIPELINE_STAGE_HOST_BIT|VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                         VK_PIPELINE_STAGE_TRANSFER_BIT,0,1,&source,0,NULL,1,&barrier);
    VkBufferImageCopy copy={.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},.imageExtent={w,h,1}};
    if(generated){
        ufg_blit_generated(d->cmd,generated,d->images[i],w,h);
        VkImageMemoryBarrier overlay=barrier;
        overlay.oldLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        overlay.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;
        vkCmdPipelineBarrier(d->cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,
                             0,0,NULL,0,NULL,1,&overlay);
        vkCmdCopyBufferToImage(d->cmd,src,d->images[i],VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,hud_count,hud);
    }else{
        vkCmdCopyBufferToImage(d->cmd,src,d->images[i],VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&copy);
    }
    barrier.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;barrier.dstAccessMask=0;
    barrier.oldLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;barrier.newLayout=VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    vkCmdPipelineBarrier(d->cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,0,0,NULL,0,NULL,1,&barrier);
    DTRY(vkEndCommandBuffer(d->cmd));
    DTRY(vkResetFences(dev,1,&d->fence));
    VkPipelineStageFlags stage=VK_PIPELINE_STAGE_TRANSFER_BIT;
    VkSubmitInfo si={.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.waitSemaphoreCount=1,.pWaitSemaphores=&d->acquired,
        .pWaitDstStageMask=&stage,.commandBufferCount=1,.pCommandBuffers=&d->cmd,
        .signalSemaphoreCount=1,.pSignalSemaphores=&d->ready[i]};
    DTRY(vkQueueSubmit(queue,1,&si,d->fence));
    DTRY(vkWaitForFences(dev,1,&d->fence,VK_TRUE,UINT64_C(2000000000)));
    VkPresentInfoKHR present={.sType=VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,.waitSemaphoreCount=1,.pWaitSemaphores=&d->ready[i],
       .swapchainCount=1,.pSwapchains=&d->swap,.pImageIndices=&i};
    DTRY(vkQueuePresentKHR(queue,&present));
    d->submitted++;
#ifdef UFG_NATIVE_TITLE
    d->queued_total++;
    ufg_videoout_sample(&d->flips,d->queued_total);
#endif
    return 1;
}
static int display_frame(UfgDisplay *d,VkDevice dev,VkQueue queue,VkBuffer src,uint32_t w,uint32_t h){
    return display_frame_source(d,dev,queue,src,w,h,VK_NULL_HANDLE,NULL,0);
}

static void display_destroy(UfgDisplay *d,VkInstance instance,VkDevice dev){
    if(dev){
        if(d->fence)vkDestroyFence(dev,d->fence,NULL);
        if(d->pool)vkDestroyCommandPool(dev,d->pool,NULL);
        if(d->acquired)vkDestroySemaphore(dev,d->acquired,NULL);
        for(unsigned i=0;i<DISPLAY_MAX;i++)if(d->ready[i])vkDestroySemaphore(dev,d->ready[i],NULL);
        if(d->swap)vkDestroySwapchainKHR(dev,d->swap,NULL);
    }
    if(d->surface)vkDestroySurfaceKHR(instance,d->surface,NULL);
}
#undef DTRY
#endif
