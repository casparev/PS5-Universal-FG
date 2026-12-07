/* Owned synthetic 1440p frames. Known translation oracle, not optical flow. */
#ifdef UFG_USE_VOLK
#include <volk.h>
#else
#include <vulkan/vulkan.h>
#endif
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#include <string.h>
#include "probe.h"
#include "display_fifo.h"
#ifdef UFG_NATIVE_TITLE
#include "platform.h"
#include "overlay.h"
#include "notify.h"
extern int sceKernelUsleep(uint32_t microseconds);
#endif
#define VK_CHECK(call) do { VkResult r=(call); if(r!=VK_SUCCESS){fprintf(stderr,"%s: %d\n",#call,r);goto done;} } while(0)
enum { W=2560,H=1440,N=3,DX=8 };
typedef struct { VkBuffer buffer; VkDeviceMemory memory; uint32_t *pixels; } Frame;
static uint32_t scene(unsigned x,unsigned y,unsigned shift){
    return (x>=600+shift && x<920+shift && y>=500 && y<820)
        ? UINT32_C(0xff40c0ff) : UINT32_C(0xff201008);
}
int ufg_midpoint_sequence_mode(const char *shader_path, unsigned pairs, int present){
    UfgDisplay display={0};
#ifdef UFG_NATIVE_TITLE
    double start=0, last_hud=-1, hud_seconds=0;
    UfgHud hud={0};
#endif
    if(pairs==0 || pairs>120)return 2;
    double samples[120]={0}, sum=0, maximum=0;
    unsigned over16=0, over33=0;
    VkInstance instance=0; VkPhysicalDevice physical=0,*devices=NULL;
    VkDevice dev=0; VkQueue queue=0; VkQueueFamilyProperties *families=NULL;
    VkDescriptorSetLayout layout=0; VkDescriptorPool dp=0; VkDescriptorSet set=0;
    VkPipelineLayout pl=0; VkShaderModule shader=0; VkPipeline pipeline=0;
    VkCommandPool cp=0; VkCommandBuffer cmd=0; VkFence fence=0; VkQueryPool qp=0;
    Frame f[N]={0}; FILE *file=NULL; uint32_t *code=NULL;
    uint32_t count=0,family=0,bits=0; uint64_t total=0,ticks[2]={0};
    VkPhysicalDeviceProperties props; VkPhysicalDeviceMemoryProperties mem;
    const VkDeviceSize bytes=(VkDeviceSize)W*H*4;
    int rc=2; double ms=0;
    VkApplicationInfo app={.sType=VK_STRUCTURE_TYPE_APPLICATION_INFO,.pApplicationName="UFG midpoint",.apiVersion=VK_API_VERSION_1_0};
    const char *instance_exts[]={VK_KHR_SURFACE_EXTENSION_NAME,VK_KHR_DISPLAY_EXTENSION_NAME};
    VkInstanceCreateInfo ii={.sType=VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,.pApplicationInfo=&app,
        .enabledExtensionCount=present?2:0,.ppEnabledExtensionNames=present?instance_exts:NULL};
    VK_CHECK(vkCreateInstance(&ii,NULL,&instance));
#ifdef UFG_USE_VOLK
    volkLoadInstance(instance);
#endif
    VK_CHECK(vkEnumeratePhysicalDevices(instance,&count,NULL));
    if(!count || !(devices=calloc(count,sizeof(*devices))))goto done;
    VK_CHECK(vkEnumeratePhysicalDevices(instance,&count,devices));
    for(uint32_t i=0;i<count && !physical;i++){
        uint32_t n=0;vkGetPhysicalDeviceQueueFamilyProperties(devices[i],&n,NULL);
        if(!n)continue;
        families=calloc(n,sizeof(*families));if(!families)goto done;
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i],&n,families);
        for(uint32_t j=0;j<n;j++)if(families[j].queueCount && families[j].timestampValidBits && (families[j].queueFlags&VK_QUEUE_COMPUTE_BIT) && (!present || (families[j].queueFlags&VK_QUEUE_GRAPHICS_BIT))){
            physical=devices[i];family=j;bits=families[j].timestampValidBits;break;
        }
        free(families);families=NULL;
    }
    if(!physical){fputs("No compute queue with timestamps\n",stderr);goto done;}
    vkGetPhysicalDeviceProperties(physical,&props);vkGetPhysicalDeviceMemoryProperties(physical,&mem);
    if(props.limits.maxStorageBufferRange<bytes || props.limits.maxComputeWorkGroupInvocations<256 ||
       props.limits.maxComputeWorkGroupSize[0]<16 || props.limits.maxComputeWorkGroupSize[1]<16 ||
       props.limits.maxComputeWorkGroupCount[0]<(W+15)/16 || props.limits.maxComputeWorkGroupCount[1]<(H+15)/16)goto done;
    if(present){
        if(!display_surface(&display,instance,physical,W,H))goto done;
        VkBool32 supported=VK_FALSE;
        VK_CHECK(vkGetPhysicalDeviceSurfaceSupportKHR(physical,family,display.surface,&supported));
        if(!supported){fputs("UFG_DISPLAY_FAIL no_present_queue\n",stderr);goto done;}
    }
    float priority=1;
    VkDeviceQueueCreateInfo qi={.sType=VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,.queueFamilyIndex=family,.queueCount=1,.pQueuePriorities=&priority};
    const char *device_ext=VK_KHR_SWAPCHAIN_EXTENSION_NAME;
    VkDeviceCreateInfo di={.sType=VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,.queueCreateInfoCount=1,.pQueueCreateInfos=&qi,
        .enabledExtensionCount=present?1:0,.ppEnabledExtensionNames=present?&device_ext:NULL};
    VK_CHECK(vkCreateDevice(physical,&di,NULL,&dev));
#ifdef UFG_USE_VOLK
    volkLoadDevice(dev);
#endif
    vkGetDeviceQueue(dev,family,0,&queue);
    if(present && !display_init(&display,physical,dev,family,W,H))goto done;
    VkDescriptorSetLayoutBinding bindings[N]={0};
    VkDescriptorBufferInfo infos[N]={0};VkWriteDescriptorSet writes[N]={0};
    for(unsigned i=0;i<N;i++){
        VkBufferCreateInfo bi={.sType=VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,.size=bytes,.usage=VK_BUFFER_USAGE_STORAGE_BUFFER_BIT|(present?VK_BUFFER_USAGE_TRANSFER_SRC_BIT:0),.sharingMode=VK_SHARING_MODE_EXCLUSIVE};
        VK_CHECK(vkCreateBuffer(dev,&bi,NULL,&f[i].buffer));
        VkMemoryRequirements req;vkGetBufferMemoryRequirements(dev,f[i].buffer,&req);
        if(!ufg_budget_add(&total,req.size,UINT64_C(64)*1024*1024))goto done;
        uint32_t type=UINT32_MAX;
        VkMemoryPropertyFlags flags=VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
        for(uint32_t j=0;j<mem.memoryTypeCount;j++)if((req.memoryTypeBits&(UINT32_C(1)<<j)) && (mem.memoryTypes[j].propertyFlags&flags)==flags){type=j;break;}
        if(type==UINT32_MAX){fputs("No coherent host-visible memory\n",stderr);goto done;}
        VkMemoryAllocateInfo ai={.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,.allocationSize=req.size,.memoryTypeIndex=type};
        VK_CHECK(vkAllocateMemory(dev,&ai,NULL,&f[i].memory));VK_CHECK(vkBindBufferMemory(dev,f[i].buffer,f[i].memory,0));
        void *mapped=NULL;VK_CHECK(vkMapMemory(dev,f[i].memory,0,bytes,0,&mapped));f[i].pixels=mapped;
        bindings[i]=(VkDescriptorSetLayoutBinding){.binding=i,.descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,.descriptorCount=1,.stageFlags=VK_SHADER_STAGE_COMPUTE_BIT};
        infos[i]=(VkDescriptorBufferInfo){.buffer=f[i].buffer,.range=bytes};
    }
    VkDescriptorSetLayoutCreateInfo li={.sType=VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,.bindingCount=N,.pBindings=bindings};
    VK_CHECK(vkCreateDescriptorSetLayout(dev,&li,NULL,&layout));
    VkDescriptorPoolSize ps={.type=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,.descriptorCount=N};
    VkDescriptorPoolCreateInfo dpi={.sType=VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,.maxSets=1,.poolSizeCount=1,.pPoolSizes=&ps};
    VK_CHECK(vkCreateDescriptorPool(dev,&dpi,NULL,&dp));
    VkDescriptorSetAllocateInfo dsa={.sType=VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,.descriptorPool=dp,.descriptorSetCount=1,.pSetLayouts=&layout};
    VK_CHECK(vkAllocateDescriptorSets(dev,&dsa,&set));
    for(unsigned i=0;i<N;i++)writes[i]=(VkWriteDescriptorSet){.sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,.dstSet=set,.dstBinding=i,.descriptorCount=1,.descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,.pBufferInfo=&infos[i]};
    vkUpdateDescriptorSets(dev,N,writes,0,NULL);
    int32_t params[3]={W,H,DX/2};
    VkPushConstantRange pr={.stageFlags=VK_SHADER_STAGE_COMPUTE_BIT,.size=sizeof(params)};
    VkPipelineLayoutCreateInfo pli={.sType=VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,.setLayoutCount=1,.pSetLayouts=&layout,.pushConstantRangeCount=1,.pPushConstantRanges=&pr};
    VK_CHECK(vkCreatePipelineLayout(dev,&pli,NULL,&pl));
    file=fopen(shader_path,"rb");if(!file || fseek(file,0,SEEK_END))goto done;
    long len=ftell(file);if(len<20 || len>1048576 || len%4 || fseek(file,0,SEEK_SET))goto done;
    code=malloc((size_t)len);if(!code || fread(code,1,(size_t)len,file)!=(size_t)len || code[0]!=UINT32_C(0x07230203))goto done;
    VkShaderModuleCreateInfo sm={.sType=VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,.codeSize=(size_t)len,.pCode=code};
    VK_CHECK(vkCreateShaderModule(dev,&sm,NULL,&shader));
    VkComputePipelineCreateInfo ci={.sType=VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,.layout=pl,.stage={.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,.stage=VK_SHADER_STAGE_COMPUTE_BIT,.module=shader,.pName="main"}};
    VK_CHECK(vkCreateComputePipelines(dev,0,1,&ci,NULL,&pipeline));
    VkCommandPoolCreateInfo cpi={.sType=VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,.queueFamilyIndex=family};
    VK_CHECK(vkCreateCommandPool(dev,&cpi,NULL,&cp));
    VkCommandBufferAllocateInfo ca={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,.commandPool=cp,.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY,.commandBufferCount=1};
    VK_CHECK(vkAllocateCommandBuffers(dev,&ca,&cmd));
    VkFenceCreateInfo fi={.sType=VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};VK_CHECK(vkCreateFence(dev,&fi,NULL,&fence));
    VkQueryPoolCreateInfo qpi={.sType=VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,.queryType=VK_QUERY_TYPE_TIMESTAMP,.queryCount=2};VK_CHECK(vkCreateQueryPool(dev,&qpi,NULL,&qp));
    VkCommandBufferBeginInfo cb={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,.flags=0};
    VK_CHECK(vkBeginCommandBuffer(cmd,&cb));
    vkCmdResetQueryPool(cmd,qp,0,2);
    vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,pipeline);
    vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,pl,0,1,&set,0,NULL);
    vkCmdPushConstants(cmd,pl,VK_SHADER_STAGE_COMPUTE_BIT,0,sizeof(params),params);
    vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,qp,0);
    vkCmdDispatch(cmd,(W+15)/16,(H+15)/16,1);
    vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,qp,1);
    VkMemoryBarrier mb={.sType=VK_STRUCTURE_TYPE_MEMORY_BARRIER,.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT,.dstAccessMask=VK_ACCESS_HOST_READ_BIT};
    vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&mb,0,NULL,0,NULL);
    VK_CHECK(vkEndCommandBuffer(cmd));
    VkSubmitInfo si={.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.commandBufferCount=1,.pCommandBuffers=&cmd};
    #ifdef UFG_NATIVE_TITLE
    start=now_seconds();
    #endif
    for(unsigned p=0;p<pairs;p++){
        /* Consecutive real frames move right by 8 pixels, remaining inside the image. */
        const unsigned shift=p*DX;
        for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
            size_t k=(size_t)y*W+x;
            f[0].pixels[k]=scene(x,y,shift);
            f[1].pixels[k]=scene(x,y,shift+DX);
            f[2].pixels[k]=0;
        }
        VK_CHECK(vkResetFences(dev,1,&fence));
        VK_CHECK(vkQueueSubmit(queue,1,&si,fence));
        VK_CHECK(vkWaitForFences(dev,1,&fence,VK_TRUE,UINT64_C(30000000000)));
        VK_CHECK(vkGetQueryPoolResults(dev,qp,0,2,sizeof(ticks),ticks,sizeof(uint64_t),VK_QUERY_RESULT_64_BIT));
        if(!ufg_timestamp_ms(ticks[0],ticks[1],bits,props.limits.timestampPeriod,&ms))goto done;
        size_t errors=0;
        for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++)
            if(f[2].pixels[(size_t)y*W+x]!=scene(x,y,shift+DX/2))errors++;
#ifdef UFG_NATIVE_TITLE
        if(!present || errors || p==0 || (p+1)%30==0)
#endif
        fprintf(stderr,"device=%s size=%dx%d allocation_bytes=%" PRIu64 " dispatch_ms=%.6f mismatch_pixels=%zu\n",props.deviceName,W,H,total,ms,errors);
        if(errors)goto done;
#ifdef UFG_NATIVE_TITLE
        if(present){
            double t=now_seconds();
            if(last_hud<0 || t-last_hud>=0.5){
                hud=(UfgHud){.real=p,.generated=p,.refresh=display.refresh,
                    .elapsed=p?t-start:0,.latest=p?samples[p-1]:0,
                    .mean=p?sum/p:0,.p95=ufg_p95(samples,p),.maximum=maximum,
                    .over16=over16,.over33=over33};
                last_hud=t;
            }
            double before=now_seconds();
            ufg_hud_draw(f[0].pixels,W,H,&hud);
            ufg_hud_draw(f[2].pixels,W,H,&hud);
            hud_seconds+=now_seconds()-before;
        }
#endif
        if(present && (!display_frame(&display,dev,queue,f[0].buffer,W,H) ||
                        !display_frame(&display,dev,queue,f[2].buffer,W,H)))goto done;
        samples[p]=ms;sum+=ms;if(ms>maximum)maximum=ms;
        if(ms>1000.0/60.0)over16++;
        if(ms>1000.0/30.0)over33++;
    }
    for(unsigned i=1;i<pairs;i++){
        double v=samples[i];unsigned j=i;
        while(j && samples[j-1]>v){samples[j]=samples[j-1];j--;}
        samples[j]=v;
    }
    fprintf(stderr,"UFG_SEQUENCE_METRICS pairs=%u generated=%u mean_ms=%.6f p95_ms=%.6f max_ms=%.6f over_16_67=%u over_33_33=%u\n",
            pairs,pairs,sum/pairs,samples[(pairs*95+99)/100-1],maximum,over16,over33);
    if(present){
        VK_CHECK(vkQueueWaitIdle(queue));
        if(display.submitted!=pairs*2)goto done;
        fprintf(stderr,"UFG_PRESENT_SUBMITTED real=%u generated=%u total=%u refresh_millihz=%u\n",pairs,pairs,display.submitted,display.refresh);
#ifdef UFG_NATIVE_TITLE
        double elapsed=now_seconds()-start;
        if(elapsed<=0)goto done;
        fprintf(stderr,"UFG_PRESENT_WALL elapsed_s=%.6f submitted_per_s=%.3f (not measured scanout)\n",elapsed,display.submitted/elapsed);
        char summary[512];
        snprintf(summary,sizeof(summary),"UFG_HUD_SUMMARY validated=%u mismatch_pixels=0 real=%u generated=%u total=%u elapsed_s=%.6f source_fps=%.3f generated_fps=%.3f submitted_fps=%.3f width=%u height=%u mode_millihz=%u gpu_mean_ms=%.6f gpu_p95_ms=%.6f gpu_max_ms=%.6f overlay_cpu_ms=%.3f scanout=N/A lsfg=OFF",
                 pairs,pairs,pairs,display.submitted,elapsed,pairs/elapsed,pairs/elapsed,display.submitted/elapsed,W,H,display.refresh,
                 sum/pairs,samples[(pairs*95+99)/100-1],maximum,hud_seconds*1000);
        fprintf(stderr,"%s\n",summary);
        /* Best effort only; this title-specific report is separate from the install folder. */
        FILE *report=fopen("/data/ufg_PPSA99278_performance.log","w");
        if(report){
            int written=fprintf(report,"%s\n",summary);
            int closed=fclose(report);
            fprintf(stderr,"UFG_LOCAL_REPORT %s\n",written>0 && closed==0?"OK":"UNAVAILABLE");
        }else fputs("UFG_LOCAL_REPORT UNAVAILABLE\n",stderr);
        hud=(UfgHud){.real=pairs,.generated=pairs,.refresh=display.refresh,
            .elapsed=elapsed,.latest=ms,.mean=sum/pairs,.p95=samples[(pairs*95+99)/100-1],
            .maximum=maximum,.over16=over16,.over33=over33,.final=1};
        /* Freeze benchmark counters before showing the results on all swapchain images. */
        ufg_hud_draw(f[0].pixels,W,H,&hud);
        for(uint32_t j=0;j<display.count+1;j++)
            if(!display_frame(&display,dev,queue,f[0].buffer,W,H))goto done;
        VK_CHECK(vkQueueWaitIdle(queue));
        fputs("UFG_PRESENT_SEQUENCE_OK submitted only; not verified scanout or LSFG\n",stderr);
        fputs("UFG_NATIVE_SEQUENCE_OK (present submitted, not measured scanout)\n",stderr);
        fputs("UFG_RESULTS_READY manual_close_from_ps_menu\n",stderr);
        fflush(stderr);
        ufg_notify("PS5-UFG: risultati 1440p pronti");
        fflush(stderr);
        /* Keep the last image alive without further GPU submissions. User closes via shell. */
        for(;;)sceKernelUsleep(250000);
#endif
        fputs("UFG_PRESENT_SEQUENCE_OK submitted only; not verified scanout or LSFG\n",stderr);
    }else fputs("UFG_MIDPOINT_OK known motion only; no presentation or LSFG\n",stderr);
    rc=0;
done:
    if(file)fclose(file);free(code);free(families);free(devices);
    if(dev){
        (void)vkDeviceWaitIdle(dev);
        display_destroy(&display,instance,dev);
        if(qp)vkDestroyQueryPool(dev,qp,NULL);
        if(fence)vkDestroyFence(dev,fence,NULL);
        if(cp)vkDestroyCommandPool(dev,cp,NULL);
        if(pipeline)vkDestroyPipeline(dev,pipeline,NULL);
        if(shader)vkDestroyShaderModule(dev,shader,NULL);
        if(pl)vkDestroyPipelineLayout(dev,pl,NULL);
        if(dp)vkDestroyDescriptorPool(dev,dp,NULL);
        if(layout)vkDestroyDescriptorSetLayout(dev,layout,NULL);
        for(unsigned i=0;i<N;i++){
            if(f[i].pixels)vkUnmapMemory(dev,f[i].memory);
            if(f[i].buffer)vkDestroyBuffer(dev,f[i].buffer,NULL);
            if(f[i].memory)vkFreeMemory(dev,f[i].memory,NULL);
        }
        vkDestroyDevice(dev,NULL);
    }
    if(!dev && display.surface)display_destroy(&display,instance,0);
    if(instance)vkDestroyInstance(instance,NULL);
    return rc;
}

int ufg_midpoint_sequence(const char *shader_path,unsigned pairs){return ufg_midpoint_sequence_mode(shader_path,pairs,0);}
int ufg_midpoint_run(const char *shader_path){return ufg_midpoint_sequence(shader_path,1);}

#ifndef UFG_NO_MAIN
int main(int argc,char **argv){
    if(argc!=2 && argc!=3){fprintf(stderr,"usage: %s midpoint.spv [pairs]\n",argv[0]);return 2;}
    unsigned pairs=1;
    if(argc==3){char *end=NULL;unsigned long n=strtoul(argv[2],&end,10);if(!end || *end || !n || n>120)return 2;pairs=(unsigned)n;}
#ifdef UFG_USE_VOLK
    if(volkInitialize()!=VK_SUCCESS){fputs("No Vulkan loader\n",stderr);return 2;}
#endif
    return ufg_midpoint_sequence(argv[1],pairs);
}
#endif
