/* Diagnostic compute fixtures shared by the host and the native title. */
#ifdef UFG_USE_VOLK
#include <volk.h>
#else
#include <vulkan/vulkan.h>
#endif
#include "lsfg_shader_validation.h"
#ifdef UFG_NATIVE_TITLE
#include "notify.h"
extern int sceKernelUsleep(uint32_t microseconds);
#endif
#include <stdint.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lsfg_shader_oracle.h"
enum { CAP=8*1024*1024 };
#define CHECK(expr) do{r=(expr);if(r!=VK_SUCCESS){fprintf(stderr,"UFG_SHADER_FAIL %s vk=%d\n",#expr,r);goto done;}}while(0)
static uint32_t memtype(const VkPhysicalDeviceMemoryProperties *m,uint32_t bits,VkMemoryPropertyFlags flags){
    for(uint32_t i=0;i<m->memoryTypeCount;i++)
        if((bits&(UINT32_C(1)<<i))&&(m->memoryTypes[i].propertyFlags&flags)==flags)return i;
    return UINT32_MAX;
}
static UfgShaderResult run_case(VkPhysicalDevice physical,VkDevice dev,VkQueue queue,uint32_t family,
                    VkFormat format,const char *label,const char *path){
    VkResult r=VK_SUCCESS;
    VkImage image=0;VkImageView view=0;VkDeviceMemory imem=0,bmem=0;
    VkBuffer buffer=0;VkSampler samplers[2]={0};
    VkDescriptorSetLayout layout=0;VkDescriptorPool pool=0;VkDescriptorSet set=0;
    VkPipelineLayout pl=0;VkShaderModule shader=0;VkPipeline pipeline=0;
    VkCommandPool cp=0;VkCommandBuffer cmd=0;VkFence fence=0;
    VkPhysicalDeviceMemoryProperties mem;vkGetPhysicalDeviceMemoryProperties(physical,&mem);
    VkFormatProperties props;vkGetPhysicalDeviceFormatProperties(physical,format,&props);
    VkFormatFeatureFlags needed=VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT|VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT|
        VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT;
    if((props.optimalTilingFeatures&needed)!=needed){
        fprintf(stderr,"UFG_SHADER_CASE %s status=UNSUPPORTED format_features\n",label);return UFG_SHADER_SKIPPED;
    }
    const VkDeviceSize bytes=sizeof(float)*UFG_SHADER_VALUES;
    uint64_t allocated=0;
    FILE *file=NULL;uint32_t *code=NULL;float *mapped=NULL;UfgShaderResult rc=UFG_SHADER_SETUP_FAILED;
    VkImageCreateInfo ci={.sType=VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,.imageType=VK_IMAGE_TYPE_2D,
        .format=format,.extent={UFG_SHADER_W,UFG_SHADER_H,1},.mipLevels=1,.arrayLayers=1,
        .samples=VK_SAMPLE_COUNT_1_BIT,.tiling=VK_IMAGE_TILING_OPTIMAL,
        .usage=VK_IMAGE_USAGE_STORAGE_BIT|VK_IMAGE_USAGE_SAMPLED_BIT,
        .sharingMode=VK_SHARING_MODE_EXCLUSIVE,.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED};
    CHECK(vkCreateImage(dev,&ci,NULL,&image));
    VkMemoryRequirements req;vkGetImageMemoryRequirements(dev,image,&req);
    uint32_t mt=memtype(&mem,req.memoryTypeBits,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if(mt==UINT32_MAX||req.size>CAP)goto done;
    VkMemoryAllocateInfo ai={.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,.allocationSize=req.size,.memoryTypeIndex=mt};
    CHECK(vkAllocateMemory(dev,&ai,NULL,&imem));allocated=req.size;
    CHECK(vkBindImageMemory(dev,image,imem,0));
    VkImageViewCreateInfo vi={.sType=VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,.image=image,
        .viewType=VK_IMAGE_VIEW_TYPE_2D,.format=format,.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1}};
    CHECK(vkCreateImageView(dev,&vi,NULL,&view));
    VkBufferCreateInfo bi={.sType=VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,.size=bytes,
        .usage=VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,.sharingMode=VK_SHARING_MODE_EXCLUSIVE};
    CHECK(vkCreateBuffer(dev,&bi,NULL,&buffer));vkGetBufferMemoryRequirements(dev,buffer,&req);
    mt=memtype(&mem,req.memoryTypeBits,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    if(mt==UINT32_MAX||req.size>CAP-allocated)goto done;
    ai.allocationSize=req.size;ai.memoryTypeIndex=mt;
    CHECK(vkAllocateMemory(dev,&ai,NULL,&bmem));allocated+=req.size;
    CHECK(vkBindBufferMemory(dev,buffer,bmem,0));
    void *ptr=NULL;CHECK(vkMapMemory(dev,bmem,0,bytes,0,&ptr));mapped=ptr;
    for(unsigned i=0;i<UFG_SHADER_VALUES;i++)mapped[i]=-99.0f;
    for(unsigned i=0;i<2;i++){
        VkSamplerCreateInfo si={.sType=VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
            .magFilter=VK_FILTER_LINEAR,.minFilter=VK_FILTER_LINEAR,.mipmapMode=VK_SAMPLER_MIPMAP_MODE_NEAREST,
            .addressModeU=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,.addressModeV=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
            .addressModeW=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,.maxLod=0,
            .borderColor=i?VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE:VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK};
        CHECK(vkCreateSampler(dev,&si,NULL,&samplers[i]));
    }
    VkDescriptorType types[4]={VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER};
    VkDescriptorSetLayoutBinding bindings[4]={0};
    for(unsigned i=0;i<4;i++)bindings[i]=(VkDescriptorSetLayoutBinding){.binding=i,.descriptorType=types[i],.descriptorCount=1,.stageFlags=VK_SHADER_STAGE_COMPUTE_BIT};
    VkDescriptorSetLayoutCreateInfo li={.sType=VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,.bindingCount=4,.pBindings=bindings};
    CHECK(vkCreateDescriptorSetLayout(dev,&li,NULL,&layout));
    VkDescriptorPoolSize sizes[3]={{types[0],1},{types[1],2},{types[3],1}};
    VkDescriptorPoolCreateInfo pi={.sType=VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,.maxSets=1,.poolSizeCount=3,.pPoolSizes=sizes};
    CHECK(vkCreateDescriptorPool(dev,&pi,NULL,&pool));
    VkDescriptorSetAllocateInfo da={.sType=VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,.descriptorPool=pool,.descriptorSetCount=1,.pSetLayouts=&layout};
    CHECK(vkAllocateDescriptorSets(dev,&da,&set));
    VkDescriptorImageInfo images[3]={{0,view,VK_IMAGE_LAYOUT_GENERAL},{samplers[0],view,VK_IMAGE_LAYOUT_GENERAL},{samplers[1],view,VK_IMAGE_LAYOUT_GENERAL}};
    VkDescriptorBufferInfo buf={buffer,0,bytes};
    VkWriteDescriptorSet writes[4]={0};
    for(unsigned i=0;i<4;i++)writes[i]=(VkWriteDescriptorSet){.sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,.dstSet=set,.dstBinding=i,.descriptorCount=1,.descriptorType=types[i],
        .pImageInfo=i<3?&images[i]:NULL,.pBufferInfo=i==3?&buf:NULL};
    vkUpdateDescriptorSets(dev,4,writes,0,NULL);
    VkPushConstantRange range={VK_SHADER_STAGE_COMPUTE_BIT,0,sizeof(uint32_t)};
    VkPipelineLayoutCreateInfo pli={.sType=VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,.setLayoutCount=1,.pSetLayouts=&layout,.pushConstantRangeCount=1,.pPushConstantRanges=&range};
    CHECK(vkCreatePipelineLayout(dev,&pli,NULL,&pl));
    file=fopen(path,"rb");if(!file||fseek(file,0,SEEK_END))goto done;
    long len=ftell(file);if(len<20||len>1024*1024||len%4||fseek(file,0,SEEK_SET))goto done;
    code=malloc((size_t)len);if(!code||fread(code,1,(size_t)len,file)!=(size_t)len||code[0]!=UINT32_C(0x07230203))goto done;
    VkShaderModuleCreateInfo sm={.sType=VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,.codeSize=(size_t)len,.pCode=code};
    CHECK(vkCreateShaderModule(dev,&sm,NULL,&shader));
    VkComputePipelineCreateInfo pc={.sType=VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,.layout=pl,
        .stage={.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,.stage=VK_SHADER_STAGE_COMPUTE_BIT,.module=shader,.pName="main"}};
    CHECK(vkCreateComputePipelines(dev,0,1,&pc,NULL,&pipeline));
    VkCommandPoolCreateInfo cpi={.sType=VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,.queueFamilyIndex=family};
    CHECK(vkCreateCommandPool(dev,&cpi,NULL,&cp));
    VkCommandBufferAllocateInfo ca={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,.commandPool=cp,.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY,.commandBufferCount=1};
    CHECK(vkAllocateCommandBuffers(dev,&ca,&cmd));
    VkFenceCreateInfo fi={.sType=VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};CHECK(vkCreateFence(dev,&fi,NULL,&fence));
    VkCommandBufferBeginInfo cb={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
    CHECK(vkBeginCommandBuffer(cmd,&cb));
    VkImageMemoryBarrier barrier={.sType=VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,.dstAccessMask=VK_ACCESS_SHADER_WRITE_BIT,
        .oldLayout=VK_IMAGE_LAYOUT_UNDEFINED,.newLayout=VK_IMAGE_LAYOUT_GENERAL,
        .srcQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,
        .image=image,.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1}};
    vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,0,0,NULL,0,NULL,1,&barrier);
    vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,pipeline);
    vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,pl,0,1,&set,0,NULL);
    uint32_t phase=0;vkCmdPushConstants(cmd,pl,VK_SHADER_STAGE_COMPUTE_BIT,0,sizeof(phase),&phase);
    vkCmdDispatch(cmd,2,2,1);
    barrier.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT;barrier.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
    barrier.oldLayout=VK_IMAGE_LAYOUT_GENERAL;
    vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,0,0,NULL,0,NULL,1,&barrier);
    phase=1;vkCmdPushConstants(cmd,pl,VK_SHADER_STAGE_COMPUTE_BIT,0,sizeof(phase),&phase);
    vkCmdDispatch(cmd,2,2,1);
    VkMemoryBarrier host={.sType=VK_STRUCTURE_TYPE_MEMORY_BARRIER,.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT,.dstAccessMask=VK_ACCESS_HOST_READ_BIT};
    vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&host,0,NULL,0,NULL);
    CHECK(vkEndCommandBuffer(cmd));
    VkSubmitInfo submit={.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.commandBufferCount=1,.pCommandBuffers=&cmd};
    CHECK(vkQueueSubmit(queue,1,&submit,fence));
    r=vkWaitForFences(dev,1,&fence,VK_TRUE,UINT64_C(5000000000));
    if(r!=VK_SUCCESS){
        /* Do not destroy pending GPU objects on timeout. */
        fprintf(stderr,"UFG_SHADER_WAIT_FAIL %s vk=%d\n",label,r);fflush(stderr);
#ifdef UFG_NATIVE_TITLE
        ufg_notify("PS5-UFG: attesa GPU fallita. Chiudere dal menu PS.");
        for (;;) sceKernelUsleep(250000);
#else
        _Exit(2);
#endif
    }
    size_t errors=ufg_shader_errors(mapped);
    fprintf(stderr,"UFG_SHADER_CASE %s status=%s errors=%zu linear=%.6f black=%.6f white=%.6f arithmetic=%.6f allocated=%" PRIu64 "\n",
        label,errors?"FAIL":"OK",errors,mapped[256],mapped[257],mapped[258],mapped[259],allocated);
    rc=errors?UFG_SHADER_ORACLE_FAILED:UFG_SHADER_PASSED;
done:
    if(file)fclose(file);free(code);
    if(mapped)vkUnmapMemory(dev,bmem);
    if(fence)vkDestroyFence(dev,fence,NULL);
    if(cp)vkDestroyCommandPool(dev,cp,NULL);
    if(pipeline)vkDestroyPipeline(dev,pipeline,NULL);
    if(shader)vkDestroyShaderModule(dev,shader,NULL);
    if(pl)vkDestroyPipelineLayout(dev,pl,NULL);
    if(pool)vkDestroyDescriptorPool(dev,pool,NULL);
    if(layout)vkDestroyDescriptorSetLayout(dev,layout,NULL);
    for(unsigned i=0;i<2;i++)if(samplers[i])vkDestroySampler(dev,samplers[i],NULL);
    if(view)vkDestroyImageView(dev,view,NULL);
    if(image)vkDestroyImage(dev,image,NULL);
    if(imem)vkFreeMemory(dev,imem,NULL);
    if(buffer)vkDestroyBuffer(dev,buffer,NULL);
    if(bmem)vkFreeMemory(dev,bmem,NULL);
    return rc;
}
void ufg_validate_shaders(VkPhysicalDevice physical,VkDevice dev,VkQueue queue,
                          uint32_t family,VkBool32 extended,VkBool32 half,
                          const char *const paths[5],UfgShaderReport *report){
    const VkFormat formats[5]={VK_FORMAT_R8G8B8A8_UNORM,VK_FORMAT_R8_UNORM,VK_FORMAT_R16G16B16A16_SFLOAT,VK_FORMAT_R32_SFLOAT,VK_FORMAT_R8G8B8A8_UNORM};
    const char *names[5]={"RGBA8","R8","RGBA16F","R32F","FP16"};
    for(unsigned i=0;i<5;i++){
        /* R8 requires StorageImageExtendedFormats. FP16 uses an RGBA8 image. */
        if ((i==1 && !extended) || (i==4 && !half)) {
            report->cases[i]=UFG_SHADER_SKIPPED;
            continue;
        }
        report->cases[i]=run_case(physical,dev,queue,family,formats[i],names[i],paths[i]);
    }
}
#ifndef UFG_NO_MAIN
int main(int argc,char **argv){
    if(argc!=6){fprintf(stderr,"usage: %s rgba8.spv r8.spv rgba16f.spv r32f.spv fp16.spv\n",argv[0]);return 2;}
    VkInstance instance=0;VkDevice dev=0;VkPhysicalDevice physical=0,*devices=NULL;
    VkQueueFamilyProperties *families=NULL;VkQueue queue=0;uint32_t count=0,family=0;
    VkResult r=VK_SUCCESS;int rc=2;
    VkApplicationInfo app={.sType=VK_STRUCTURE_TYPE_APPLICATION_INFO,.pApplicationName="UFG shader validation host",.apiVersion=VK_API_VERSION_1_2};
    VkInstanceCreateInfo ii={.sType=VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,.pApplicationInfo=&app};
    CHECK(vkCreateInstance(&ii,NULL,&instance));CHECK(vkEnumeratePhysicalDevices(instance,&count,NULL));
    if(!count||count>64||!(devices=calloc(count,sizeof(*devices))))goto done;
    CHECK(vkEnumeratePhysicalDevices(instance,&count,devices));
    for(unsigned i=0;i<count&&!physical;i++){
        VkPhysicalDeviceProperties props;vkGetPhysicalDeviceProperties(devices[i],&props);
        if(props.apiVersion<VK_API_VERSION_1_2)continue;
        uint32_t n=0;vkGetPhysicalDeviceQueueFamilyProperties(devices[i],&n,NULL);
        if(!n||n>256)continue;
        families=calloc(n,sizeof(*families));if(!families)goto done;
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i],&n,families);
        for(unsigned j=0;j<n;j++)if(families[j].queueCount&&(families[j].queueFlags&VK_QUEUE_COMPUTE_BIT)){physical=devices[i];family=j;break;}
        free(families);families=NULL;
    }
    if(!physical)goto done;
    VkPhysicalDeviceShaderFloat16Int8Features half={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT16_INT8_FEATURES};
    VkPhysicalDeviceFeatures2 features={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,.pNext=&half};
    vkGetPhysicalDeviceFeatures2(physical,&features);
    if(!features.features.shaderStorageImageExtendedFormats){
        fputs("UFG_SHADER_GATE UNSUPPORTED extended_storage_formats\n",stderr);goto done;
    }
    VkPhysicalDeviceFeatures enabled={.shaderStorageImageExtendedFormats=VK_TRUE};
    half.shaderInt8=VK_FALSE;
    float priority=1;
    VkDeviceQueueCreateInfo qi={.sType=VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,.queueFamilyIndex=family,.queueCount=1,.pQueuePriorities=&priority};
    VkDeviceCreateInfo di={.sType=VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,.pNext=&half,.queueCreateInfoCount=1,.pQueueCreateInfos=&qi,.pEnabledFeatures=&enabled};
    CHECK(vkCreateDevice(physical,&di,NULL,&dev));vkGetDeviceQueue(dev,family,0,&queue);
    const char *paths[5]={argv[1],argv[2],argv[3],argv[4],argv[5]};
    UfgShaderReport report={0};
    ufg_validate_shaders(physical,dev,queue,family,enabled.shaderStorageImageExtendedFormats,
                         half.shaderFloat16,paths,&report);
    unsigned passed=0;
    for(unsigned i=0;i<5;i++)passed+=report.cases[i]==UFG_SHADER_PASSED;
    unsigned failed=5-passed;
    fprintf(stderr,"UFG_SHADER_GATE passed=%u failed_or_unsupported=%u lsfg=OFF\n",passed,failed);
    rc=failed?1:0;
done:
    free(families);free(devices);if(dev)vkDestroyDevice(dev,NULL);if(instance)vkDestroyInstance(instance,NULL);
    return rc;
}
#endif
