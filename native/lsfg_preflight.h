/* Original, non-LSFG diagnostic. Only title-owned Vulkan resources.
 * Requires Vulkan declarations and stdio/stdlib/string/stdint/inttypes headers.
 * A successful allocation is not evidence that an LSFG shader executes.
 */
#ifndef UFG_LSFG_PREFLIGHT_H
#define UFG_LSFG_PREFLIGHT_H
#define UFG_PF_CAP (UINT64_C(64)*1024*1024)
enum { UFG_PF_UNKNOWN=0,UFG_PF_PASS=1,UFG_PF_FAIL=2 };
typedef struct {
    int rgba8,r8,rgba16f,r32f,bgra8,black,white,fp16,extended;
    uint64_t peak;
} UfgPreflight;
static const char *ufg_pf_word(int s){return s==UFG_PF_PASS?"OK":s==UFG_PF_FAIL?"FAIL":"N/A";}
static int ufg_pf_gate(const UfgPreflight *p){
    if(p->rgba8==UFG_PF_FAIL||p->rgba16f==UFG_PF_FAIL||p->bgra8==UFG_PF_FAIL||
       p->black==UFG_PF_FAIL||p->white==UFG_PF_FAIL||
       (p->r8==UFG_PF_FAIL&&p->r32f==UFG_PF_FAIL))return UFG_PF_FAIL;
    if(p->rgba8==UFG_PF_PASS&&p->rgba16f==UFG_PF_PASS&&p->bgra8==UFG_PF_PASS&&
       p->black==UFG_PF_PASS&&p->white==UFG_PF_PASS&&
       (p->r8==UFG_PF_PASS||p->r32f==UFG_PF_PASS))return UFG_PF_PASS;
    return UFG_PF_UNKNOWN;
}
static int ufg_pf_instance_ext(const char *name){
    uint32_t n=0;
    if(vkEnumerateInstanceExtensionProperties(NULL,&n,NULL)!=VK_SUCCESS||!n||n>4096)return 0;
    VkExtensionProperties *e=calloc(n,sizeof(*e));if(!e)return 0;
    int found=0;
    if(vkEnumerateInstanceExtensionProperties(NULL,&n,e)==VK_SUCCESS)
        for(uint32_t i=0;i<n;i++)if(!strcmp(e[i].extensionName,name))found=1;
    free(e);return found;
}
static int ufg_pf_device_ext(VkPhysicalDevice physical,const char *name){
    uint32_t n=0;
    if(vkEnumerateDeviceExtensionProperties(physical,NULL,&n,NULL)!=VK_SUCCESS||!n||n>4096)return 0;
    VkExtensionProperties *e=calloc(n,sizeof(*e));if(!e)return 0;
    int found=0;
    if(vkEnumerateDeviceExtensionProperties(physical,NULL,&n,e)==VK_SUCCESS)
        for(uint32_t i=0;i<n;i++)if(!strcmp(e[i].extensionName,name))found=1;
    free(e);return found;
}
static int ufg_pf_fp16(VkInstance instance,VkPhysicalDevice physical,int properties2){
    if(!properties2)return UFG_PF_UNKNOWN;
    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(physical,&props);
    if(props.apiVersion<VK_API_VERSION_1_2 &&
       !ufg_pf_device_ext(physical,VK_KHR_SHADER_FLOAT16_INT8_EXTENSION_NAME))return UFG_PF_FAIL;
    PFN_vkGetPhysicalDeviceFeatures2KHR query=(PFN_vkGetPhysicalDeviceFeatures2KHR)
        vkGetInstanceProcAddr(instance,"vkGetPhysicalDeviceFeatures2KHR");
    if(!query)return UFG_PF_UNKNOWN;
    VkPhysicalDeviceShaderFloat16Int8FeaturesKHR f16={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT16_INT8_FEATURES_KHR};
    VkPhysicalDeviceFeatures2KHR f={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2_KHR,.pNext=&f16};
    query(physical,&f);
    return f16.shaderFloat16?UFG_PF_PASS:UFG_PF_FAIL;
}
static int ufg_pf_image(VkPhysicalDevice physical,VkDevice dev,
    const VkPhysicalDeviceMemoryProperties *mem,VkFormat format,const char *name,
    VkImageUsageFlags usage,uint32_t w,uint32_t h,uint64_t *peak){
    VkFormatProperties props;vkGetPhysicalDeviceFormatProperties(physical,format,&props);
    VkFormatFeatureFlags needed=VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT;
    if(usage&VK_IMAGE_USAGE_STORAGE_BIT)needed|=VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT;
    if(usage&VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)needed|=VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT;
    VkImageFormatProperties limits;
    VkResult r=vkGetPhysicalDeviceImageFormatProperties(physical,format,VK_IMAGE_TYPE_2D,
        VK_IMAGE_TILING_OPTIMAL,usage,0,&limits);
    VkImage image=0;VkImageView view=0;VkDeviceMemory memory=0;
    VkDeviceSize allocation=0;
    int status=UFG_PF_FAIL;
    const char *stage="format";
    if((props.optimalTilingFeatures&needed)!=needed||r!=VK_SUCCESS||
       limits.maxExtent.width<w||limits.maxExtent.height<h)goto done;
    VkImageCreateInfo ci={.sType=VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,.imageType=VK_IMAGE_TYPE_2D,
        .format=format,.extent={w,h,1},.mipLevels=1,.arrayLayers=1,.samples=VK_SAMPLE_COUNT_1_BIT,
        .tiling=VK_IMAGE_TILING_OPTIMAL,.usage=usage,.sharingMode=VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout=VK_IMAGE_LAYOUT_UNDEFINED};
    stage="create";r=vkCreateImage(dev,&ci,NULL,&image);if(r!=VK_SUCCESS)goto done;
    VkMemoryRequirements req;vkGetImageMemoryRequirements(dev,image,&req);
    allocation=req.size;
    stage="budget";if(!req.size||req.size>UFG_PF_CAP){status=UFG_PF_UNKNOWN;goto done;}
    uint32_t type=UINT32_MAX;
    for(uint32_t i=0;i<mem->memoryTypeCount;i++)
        if((req.memoryTypeBits&(UINT32_C(1)<<i))&&(mem->memoryTypes[i].propertyFlags&VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)){type=i;break;}
    if(type==UINT32_MAX){stage="device_local_type";goto done;}
    VkMemoryAllocateInfo ai={.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,.allocationSize=req.size,.memoryTypeIndex=type};
    stage="allocate";r=vkAllocateMemory(dev,&ai,NULL,&memory);if(r!=VK_SUCCESS)goto done;
    if(req.size>*peak)*peak=req.size;
    stage="bind";r=vkBindImageMemory(dev,image,memory,0);if(r!=VK_SUCCESS)goto done;
    VkImageViewCreateInfo vi={.sType=VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,.image=image,
        .viewType=VK_IMAGE_VIEW_TYPE_2D,.format=format,
        .subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1}};
    stage="view";r=vkCreateImageView(dev,&vi,NULL,&view);if(r!=VK_SUCCESS)goto done;
    stage="created_bound_view";status=UFG_PF_PASS;
done:
    fprintf(stderr,"UFG_LSFG_IMAGE %s status=%s stage=%s vk=%d size=%ux%u allocation=%" PRIu64 " optimal_features=0x%x\n",
        name,ufg_pf_word(status),stage,r,w,h,(uint64_t)allocation,(unsigned)props.optimalTilingFeatures);
    if(view)vkDestroyImageView(dev,view,NULL);
    if(image)vkDestroyImage(dev,image,NULL);
    if(memory)vkFreeMemory(dev,memory,NULL);
    return status;
}
static int ufg_pf_sampler(VkDevice dev,VkBorderColor border,const char *name){
    VkSamplerCreateInfo ci={.sType=VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter=VK_FILTER_LINEAR,.minFilter=VK_FILTER_LINEAR,.mipmapMode=VK_SAMPLER_MIPMAP_MODE_LINEAR,
        .addressModeU=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,.addressModeV=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
        .addressModeW=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,.compareOp=VK_COMPARE_OP_NEVER,
        .maxLod=VK_LOD_CLAMP_NONE,.borderColor=border};
    VkSampler sampler=0;VkResult r=vkCreateSampler(dev,&ci,NULL,&sampler);
    fprintf(stderr,"UFG_LSFG_SAMPLER %s vk=%d\n",name,r);
    if(sampler)vkDestroySampler(dev,sampler,NULL);
    return r==VK_SUCCESS?UFG_PF_PASS:UFG_PF_FAIL;
}
static UfgPreflight ufg_pf_run(VkInstance instance,VkPhysicalDevice physical,VkDevice dev,
    const VkPhysicalDeviceMemoryProperties *mem,int properties2,uint32_t w,uint32_t h){
    UfgPreflight p={0};
    VkPhysicalDeviceFeatures features;vkGetPhysicalDeviceFeatures(physical,&features);
    p.extended=features.shaderStorageImageExtendedFormats?UFG_PF_PASS:UFG_PF_FAIL;
    p.fp16=ufg_pf_fp16(instance,physical,properties2);
    VkImageUsageFlags storage=VK_IMAGE_USAGE_STORAGE_BIT|VK_IMAGE_USAGE_SAMPLED_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    p.rgba8=ufg_pf_image(physical,dev,mem,VK_FORMAT_R8G8B8A8_UNORM,"RGBA8",storage,w,h,&p.peak);
    p.r8=ufg_pf_image(physical,dev,mem,VK_FORMAT_R8_UNORM,"R8",storage,w,h,&p.peak);
    p.rgba16f=ufg_pf_image(physical,dev,mem,VK_FORMAT_R16G16B16A16_SFLOAT,"RGBA16F",storage,w,h,&p.peak);
    p.r32f=ufg_pf_image(physical,dev,mem,VK_FORMAT_R32_SFLOAT,"R32F",storage,w,h,&p.peak);
    p.bgra8=ufg_pf_image(physical,dev,mem,VK_FORMAT_B8G8R8A8_UNORM,"BGRA8_INPUT",
        VK_IMAGE_USAGE_SAMPLED_BIT|VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT,w,h,&p.peak);
    p.black=ufg_pf_sampler(dev,VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK,"BLACK");
    p.white=ufg_pf_sampler(dev,VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE,"WHITE");
    fprintf(stderr,"UFG_LSFG_PREFLIGHT resources=%s rgba8=%s r8=%s rgba16f=%s r32f=%s bgra8=%s black=%s white=%s fp16_advertised=%s extended_advertised=%s peak_single_allocation=%" PRIu64 " shaders_executed=0\n",
        ufg_pf_word(ufg_pf_gate(&p)),ufg_pf_word(p.rgba8),ufg_pf_word(p.r8),ufg_pf_word(p.rgba16f),
        ufg_pf_word(p.r32f),ufg_pf_word(p.bgra8),ufg_pf_word(p.black),ufg_pf_word(p.white),
        ufg_pf_word(p.fp16),ufg_pf_word(p.extended),p.peak);
    fflush(stderr);return p;
}
#endif
