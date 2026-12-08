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
#include "lsfg_preflight.h"
#ifdef UFG_NATIVE_TITLE
#include "platform.h"
#include "continuous.h"
#include "lsfg_shader_validation.h"
#include "lsfg_preflight_hud.h"
#include "lsfg_native.h"
#include "session_evidence.h"
#include "notify.h"
extern int sceKernelUsleep(uint32_t microseconds);

static void ufg_stream_evidence(UfgEvidence *evidence,const char *event,uint64_t session,
                                double elapsed,UfgStreamStats stream){
    char line[512];
    snprintf(line,sizeof(line),"%s session=%" PRIu64 " elapsed=%.3f listening=%d connected=%d"
             " connections=%" PRIu64 " disconnects=%" PRIu64 " listener_errors=%" PRIu64
             " listener_errno=%d received=%" PRIu64 " rejected=%" PRIu64
             " fresh_inputs=%" PRIu64 " cached_inputs=%" PRIu64 " fallback=%" PRIu64,
             event,session,elapsed,stream.listening,stream.connected,stream.connections,
             stream.disconnects,stream.listener_errors,stream.listener_errno,stream.received,
             stream.rejected,stream.fresh_inputs,stream.cached_inputs,stream.fallback);
    ufg_evidence_log(evidence,line);
}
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
    UfgPreflight preflight={0};
#ifdef UFG_NATIVE_TITLE
    UfgShaderReport shaders={0};
    UfgLsfgLive *lsfg=NULL;
    int gpu_present=0, fg_enabled=1, live_scene=0;
    const char *scene_names[]={"DUSK","NIGHT","PC_CLIP"};
    unsigned last_original_shift=0;
    const char *present_path="CPU";
    UfgLsfgQuality last_quality={0};
    uint64_t quality_checks=0, quality_worse=0;
    char quality_line[140]="";
    UfgEvidence evidence={0};
    double next_log=5;
    const char *lsfg_status="UNSUPPORTED FEATURES";
    double start=0, last_hud=-1, pair_start=0;
    UfgHud hud={0};
    UfgContinuous stats={0};
    UfgMotion motion={0,1};
    struct pad pad={0};
    int running=0, screen_dirty=1, pad_armed=0;
    uint32_t previous=0;
    uint64_t session=0;
    uint64_t last_frame_id=0, first_frame_id=1;
    uint64_t completed_captures=0;
    double capture_sum_ms=0;
#endif
    if(pairs==0 || pairs>120)return 2;
    double samples[120]={0}, sum=0, maximum=0;
    unsigned over16=0, over33=0;
    VkInstance instance=0; VkPhysicalDevice physical=0,*devices=NULL;
    VkDevice dev=0; VkQueue queue=0; VkQueueFamilyProperties *families=NULL;
    VkDescriptorSetLayout layout=0; VkDescriptorPool dp=0; VkDescriptorSet set=0;
    VkPipelineLayout pl=0; VkShaderModule shader=0; VkPipeline pipeline=0;
    VkCommandPool cp=0; VkCommandBuffer cmds[2]={0}; VkFence fence=0; VkQueryPool qp=0;
    Frame f[N]={0}; FILE *file=NULL; uint32_t *code=NULL;
    uint32_t count=0,family=0,bits=0; uint64_t total=0,ticks[2]={0};
    VkPhysicalDeviceProperties props; VkPhysicalDeviceMemoryProperties mem;
    const VkDeviceSize bytes=(VkDeviceSize)W*H*4;
    int rc=2; double ms=0;
    VkApplicationInfo app={.sType=VK_STRUCTURE_TYPE_APPLICATION_INFO,.pApplicationName="UFG midpoint",.apiVersion=VK_API_VERSION_1_0};
#ifdef UFG_NATIVE_TITLE
    uint32_t loader_version=VK_API_VERSION_1_0;
    if(vkEnumerateInstanceVersion && vkEnumerateInstanceVersion(&loader_version)==VK_SUCCESS &&
       loader_version>=VK_API_VERSION_1_2)app.apiVersion=VK_API_VERSION_1_2;
#endif
    const char *instance_exts[3];uint32_t ext_count=0;
    if(present){instance_exts[ext_count++]=VK_KHR_SURFACE_EXTENSION_NAME;instance_exts[ext_count++]=VK_KHR_DISPLAY_EXTENSION_NAME;}
    int properties2=ufg_pf_instance_ext(VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME);
    if(properties2)instance_exts[ext_count++]=VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME;
    VkInstanceCreateInfo ii={.sType=VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,.pApplicationInfo=&app,
        .enabledExtensionCount=ext_count,.ppEnabledExtensionNames=instance_exts};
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
#ifdef UFG_NATIVE_TITLE
    VkPhysicalDeviceShaderFloat16Int8Features half={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT16_INT8_FEATURES};
    VkPhysicalDeviceFeatures enabled={0};
    int shader_api=app.apiVersion>=VK_API_VERSION_1_2 && props.apiVersion>=VK_API_VERSION_1_2 && vkGetPhysicalDeviceFeatures2;
    if(shader_api){
        VkPhysicalDeviceFeatures2 available={.sType=VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,.pNext=&half};
        vkGetPhysicalDeviceFeatures2(physical,&available);
        enabled.shaderStorageImageExtendedFormats=available.features.shaderStorageImageExtendedFormats;
        enabled.shaderStorageImageWriteWithoutFormat=available.features.shaderStorageImageWriteWithoutFormat;
        half.shaderInt8=VK_FALSE;
        di.pNext=&half;
        di.pEnabledFeatures=&enabled;
    }
#endif
    VK_CHECK(vkCreateDevice(physical,&di,NULL,&dev));
#ifdef UFG_USE_VOLK
    volkLoadDevice(dev);
#endif
    vkGetDeviceQueue(dev,family,0,&queue);
    preflight=ufg_pf_run(instance,physical,dev,&mem,properties2,W,H);
#ifdef UFG_NATIVE_TITLE
    if(shader_api){
        const char *paths[5]={
            "/app0/shaders/glsl/ufg/validation_rgba8.spv", "/app0/shaders/glsl/ufg/validation_r8.spv",
            "/app0/shaders/glsl/ufg/validation_rgba16f.spv", "/app0/shaders/glsl/ufg/validation_r32f.spv",
            "/app0/shaders/glsl/ufg/validation_fp16.spv"
        };
        ufg_validate_shaders(physical,dev,queue,family,enabled.shaderStorageImageExtendedFormats,
                             half.shaderFloat16,paths,&shaders);
    }
#endif
#ifdef UFG_NATIVE_TITLE
    if(present && shader_api && half.shaderFloat16 && enabled.shaderStorageImageExtendedFormats &&
       enabled.shaderStorageImageWriteWithoutFormat && preflight.r8==UFG_PF_PASS){
        lsfg_status=ufg_lsfg_native_open(instance,physical,dev,queue,family,bits,props.limits.timestampPeriod,&lsfg);
    }
    fprintf(stderr,"UFG_LSFG_NATIVE %s\n",lsfg_status);
#endif
#ifdef UFG_NATIVE_TITLE
    if(lsfg){
        VkFormatProperties rgba,bgra;
        vkGetPhysicalDeviceFormatProperties(physical,VK_FORMAT_R8G8B8A8_UNORM,&rgba);
        vkGetPhysicalDeviceFormatProperties(physical,VK_FORMAT_B8G8R8A8_UNORM,&bgra);
        gpu_present=vkCmdBlitImage && (rgba.optimalTilingFeatures&VK_FORMAT_FEATURE_BLIT_SRC_BIT) &&
                    (bgra.optimalTilingFeatures&VK_FORMAT_FEATURE_BLIT_DST_BIT);
        present_path=gpu_present?"GPU_BLIT":"CPU";
    }
#endif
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
    VkCommandBufferAllocateInfo ca={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,.commandPool=cp,.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY,.commandBufferCount=2};
    VK_CHECK(vkAllocateCommandBuffers(dev,&ca,cmds));
    VkFenceCreateInfo fi={.sType=VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};VK_CHECK(vkCreateFence(dev,&fi,NULL,&fence));
    VkQueryPoolCreateInfo qpi={.sType=VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,.queryType=VK_QUERY_TYPE_TIMESTAMP,.queryCount=2};VK_CHECK(vkCreateQueryPool(dev,&qpi,NULL,&qp));
    VkCommandBufferBeginInfo cb={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,.flags=0};
    for(unsigned direction=0;direction<2;direction++){
    VkCommandBuffer cmd=cmds[direction];
    params[2]=direction?-DX/2:DX/2;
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
    }
#ifdef UFG_NATIVE_TITLE
    if(present){
        ufg_evidence_open(&evidence);
        ufg_evidence_log(&evidence,lsfg_status);
        if(lsfg){
            char source[128];
            snprintf(source,sizeof(source),"EXTERNAL_SOURCE capture=EXACT lsfg_outputs=4 sha256=%s",
                     ufg_lsfg_external_digest(lsfg));
            ufg_evidence_log(&evidence,source);
            snprintf(source,sizeof(source),"PC_CLIP width=320 height=180 phases=32 sha256=%s",
                     ufg_lsfg_clip_digest(lsfg));
            ufg_evidence_log(&evidence,source);
        }
        ufg_evidence_log(&evidence,present_path);
        ufg_evidence_log(&evidence,ufg_videoout_start()?"VIDEOOUT_WORKER nominal_sleep_us=4000":"VIDEOOUT_WORKER UNAVAILABLE");
        if(!pad_open())fputs("UFG_PAD_WAITING player0\n",stderr);
        fputs("UFG_CONTINUOUS_READY cross_start circle_stop\n",stderr);
        fflush(stderr);
    }
#endif
    for(unsigned p=0;;){
        unsigned shift=0,next=0,mid=0,dir=0;
#ifdef UFG_NATIVE_TITLE
        if(present){
            pad_poll(&pad);
            const struct pad_reading *readings=NULL;
            int n=pad_readings(&readings);
            uint32_t pressed=0;
            for(int j=0;j<n;j++){
                if(!readings[j].connected || (readings[j].buttons&PAD_INTERCEPTED)){
                    pad_armed=0;previous=0;continue;
                }
                uint32_t current=readings[j].buttons;
                if(!pad_armed){
                    if(!(current&(PAD_CROSS|PAD_CIRCLE|PAD_SQUARE|PAD_TRIANGLE)))pad_armed=1;
                }else pressed|=current&~previous;
                previous=current;
            }
            if(!(pad_players()&1u)){pad_armed=0;previous=0;pressed=0;}
            int toggle=running && (pressed&PAD_SQUARE) && !(pressed&PAD_CIRCLE);
            int cut=running && lsfg && (pressed&PAD_TRIANGLE) && !(pressed&(PAD_CIRCLE|PAD_SQUARE));
            if(running && (toggle || cut || (pressed&PAD_CIRCLE))){
                UfgFlipTrace flip_trace=ufg_videoout_end();
                if(!toggle && !cut){running=0;screen_dirty=1;}
                hud=ufg_snapshot(&stats,display.refresh,1);
                char summary[1024];
                snprintf(summary,sizeof(summary),"UFG_CONTINUOUS_STOP session=%" PRIu64 " quality_checks=%" PRIu64 " quality_worse=%" PRIu64 " real=%" PRIu64 " generated=%" PRIu64 " total=%" PRIu64 " last_mae=%.6f last_repeat_mae=%.6f elapsed_s=%.6f original_sub_s=%.3f generated_sub_s=%.3f total_sub_s=%.3f mode_millihz=%u gpu_mean_ms=%.6f gpu_p95_last120_ms=%.6f gpu_max_ms=%.6f overlay_cpu_ms=%.3f prepare_mean_ms=%.3f present_mean_ms=%.3f present_path=%s scanout=N/A lsfg=%s reason=%s scene=%s frame_id_first=%" PRIu64 " frame_id_last=%" PRIu64 " frame_order=%s",
                    session,lsfg?quality_checks:stats.generated,quality_worse,stats.pairs,stats.generated,stats.pairs+stats.generated,last_quality.mae,last_quality.repeat_mae,stats.elapsed,
                    ufg_rate(stats.pairs,stats.elapsed),ufg_rate(stats.generated,stats.elapsed),ufg_rate(stats.pairs+stats.generated,stats.elapsed),
                    display.refresh,hud.mean,hud.p95,hud.maximum,stats.overlay_seconds*1000,
                    stats.pairs?stats.prepare_seconds*1000/stats.pairs:0,
                    stats.pairs?stats.present_seconds*1000/stats.pairs:0,fg_enabled?present_path:"ORIGINAL_ONLY",
                    fg_enabled&&lsfg?"LIVE":"OFF",toggle?"TOGGLE":cut?"SCENE_CUT":"CIRCLE",scene_names[live_scene],
                    stats.pairs?first_frame_id:0,stats.pairs?last_frame_id:0,
                    fg_enabled?(lsfg?"O_L":"O_S"):"O");
                fprintf(stderr,"%s\n",summary);
                ufg_evidence_log(&evidence,summary);
                if(lsfg && live_scene==2)
                    ufg_stream_evidence(&evidence,"STREAM",session,stats.elapsed,ufg_lsfg_stream_stats(lsfg));
                if(lsfg && fg_enabled && stats.generated){
                    char capture_line[256];
                    snprintf(capture_line,sizeof(capture_line),
                             "CAPTURE session=%" PRIu64 " source=%s startup_oracle=EXACT"
                             " capture_first=%" PRIu64 " capture_last=%" PRIu64
                             " fg_id_first=%" PRIu64 " fg_id_last=%" PRIu64 " fg_id_step=2 copy_mean_ms=%.6f",
                             session,live_scene==2?"PC_CLIP":"OWNED_IMAGE",completed_captures-stats.generated+1,completed_captures,
                             first_frame_id+1,last_frame_id,capture_sum_ms/stats.generated);
                    ufg_evidence_log(&evidence,capture_line);
                }
                if(ufg_videoout_valid() && flip_trace.last_observed){
                    const UfgFlipTrace *f=&flip_trace;
                    char trace_line[400], sample_rate[24]="N/A", gap_ms[24]="N/A";
                    const double duration=f->last_seen-f->first_seen;
                    if(duration>0){
                        snprintf(sample_rate,sizeof(sample_rate),"%.3f",ufg_rate(f->originals+f->generated-1,duration));
                        snprintf(gap_ms,sizeof(gap_ms),"%.3f",1000*f->longest_gap);
                    }
                    snprintf(trace_line,sizeof(trace_line),
                             "VIDEOOUT session=%" PRIu64 " observed_original=%" PRIu64
                             " observed_generated=%" PRIu64 " unobserved=%" PRIu64 " last_frame_id=%" PRIu64
                             " first_ordinal=%" PRIu64 " skipped_between=%" PRIu64 " observed_per_s=%s max_observation_gap_ms=%s"
                             " queries=%" PRIu64 " query_errors=%" PRIu64,
                             session,f->originals,f->generated,display.submitted-f->originals-f->generated,
                             first_frame_id+f->last_observed-f->first_ordinal,f->first_ordinal,
                             f->skipped_between,sample_rate,gap_ms,f->queries,f->query_errors);
                    ufg_evidence_log(&evidence,trace_line);
                }else{
                    char trace_line[96];
                    snprintf(trace_line,sizeof(trace_line),"VIDEOOUT session=%" PRIu64 " status=N/A",session);
                    ufg_evidence_log(&evidence,trace_line);
                }
                FILE *report=fopen("/data/ufg_PPSA99299_performance.log","w");
                if(report){
                    int written=fprintf(report,"%s\n",summary);
                    int closed=fclose(report);
                    fprintf(stderr,"UFG_LOCAL_REPORT %s\n",written>0 && closed==0?"OK":"UNAVAILABLE");
                }else fputs("UFG_LOCAL_REPORT UNAVAILABLE\n",stderr);
                fflush(stderr);
            }
            if(toggle || cut || (!running && (pressed&PAD_CROSS) && !(pressed&PAD_CIRCLE))){
                memset(&stats,0,sizeof(stats));
                last_quality=(UfgLsfgQuality){0};
                quality_checks=quality_worse=0;
                capture_sum_ms=0;
                quality_line[0]=0;
                if(toggle || cut){
                    if(toggle)fg_enabled=!fg_enabled;
                    if(cut){
                        live_scene=(live_scene+1)%3;
                        if(!ufg_lsfg_live_scene(lsfg,live_scene))goto done;
                    }
                    if(fg_enabled && lsfg && !ufg_lsfg_live_reset(lsfg,last_original_shift,motion.shift))goto done;
                }else{
                    motion=(UfgMotion){0,1};
                    if(fg_enabled && lsfg){
                        if(!ufg_lsfg_live_reset(lsfg,0,ufg_next_shift(&motion)))goto done;
                        ufg_advance(&motion);
                    }
                }
                display.submitted=0;
                if(lsfg && live_scene==2)ufg_lsfg_stream_reset(lsfg);
                first_frame_id=last_frame_id+1;
                ufg_videoout_begin(display.queued_total+1,fg_enabled);
                running=1;session++;last_hud=-1;
                hud=ufg_snapshot(&stats,display.refresh,0);
                fprintf(stderr,"UFG_CONTINUOUS_START session=%" PRIu64 "\n",session);
                fflush(stderr);
                char line[160];
                snprintf(line,sizeof(line),"START session=%" PRIu64 " mode=%s scene=%s next_frame_id=%" PRIu64,
                         session,fg_enabled?(lsfg?"LSFG":"SYNTHETIC"):"ORIGINAL_ONLY",scene_names[live_scene],first_frame_id);
                ufg_evidence_log(&evidence,line);
                if(lsfg && live_scene==2){
                    const UfgStreamStartup network=ufg_lsfg_stream_startup(lsfg);
                    snprintf(line,sizeof(line),"STREAM_START session=%" PRIu64 " operation=%s errno=%d",
                             session,network.operation,network.error);
                    ufg_evidence_log(&evidence,line);
                }
                next_log=lsfg && live_scene==2?1:5;
                start=now_seconds();
            }
            if(!running){
                if(screen_dirty){
                    if(!stats.pairs){
                        if(lsfg){
                            if(!ufg_lsfg_live_read_output(lsfg,f[0].pixels))goto done;
                        }else{
                            for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++)
                                f[0].pixels[(size_t)y*W+x]=scene(x,y,0);
                        }
                        hud=ufg_snapshot(&stats,display.refresh,2);
                    }
                    hud.fg_bypass=!fg_enabled;
                    hud.lsfg_live=lsfg!=NULL;
                    hud.lsfg_gpu=gpu_present;
                    hud.source_pc=stats.pairs && live_scene==2;
                    Frame *frozen=lsfg && stats.generated ? &f[2] : &f[0];
                    if(gpu_present && stats.generated && !ufg_lsfg_live_read_output(lsfg,frozen->pixels))goto done;
                    ufg_hud_draw(frozen->pixels,W,H,&hud);
                    ufg_pf_hud(frozen->pixels,W,H,&preflight,&shaders,lsfg_status,quality_line);
                    for(uint32_t j=0;j<display.count+1;j++)
                        if(!display_frame(&display,dev,queue,frozen->buffer,W,H))goto done;
                    VK_CHECK(vkQueueWaitIdle(queue));
                    if(!stats.pairs && lsfg)
                        ufg_evidence_log(&evidence,ufg_evidence_frame(&evidence,0,frozen->pixels)
                                         ? "EXTERNAL_READY_FRAME OK" : "EXTERNAL_READY_FRAME UNAVAILABLE");
                    else if(stats.pairs)
                        ufg_evidence_log(&evidence,ufg_evidence_frame(&evidence,session,frozen->pixels)
                                         ? "RESULTS_FRAME OK" : "RESULTS_FRAME UNAVAILABLE");
                    screen_dirty=0;
                }
                sceKernelUsleep(16000);
                continue;
            }
            shift=motion.shift;next=ufg_next_shift(&motion);
            mid=(shift+next)/2;dir=motion.direction<0;
        }else
#endif
        {
            if(p>=pairs)break;
            shift=p*DX;next=shift+DX;mid=shift+DX/2;
        }
#ifdef UFG_NATIVE_TITLE
        if(present)pair_start=now_seconds();
        if(present && !fg_enabled){
            const double due=start+stats.pairs*(2000.0/display.refresh);
            double wait=due-now_seconds();
            if(wait>0)sceKernelUsleep((uint32_t)(wait*1000000.0));
            pair_start=now_seconds();
            if(lsfg){
                if(!ufg_lsfg_live_original(lsfg,shift,f[0].pixels))goto done;
            }else{
                for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++)
                    f[0].pixels[(size_t)y*W+x]=scene(x,y,shift);
            }
        }else if(present && lsfg){
            /* The interval is coprime to the 240-frame motion cycle. */
            UfgLsfgQuality *sample=stats.pairs%97==0 ? &last_quality : NULL;
            if(!ufg_lsfg_live_pair(lsfg,shift,next,sample,f[0].pixels,gpu_present?NULL:f[2].pixels,&ms))goto done;
            capture_sum_ms+=ufg_lsfg_capture_ms(lsfg);
            if(sample){
                quality_checks++;
                quality_worse+=sample->mae>=sample->repeat_mae;
                snprintf(quality_line,sizeof(quality_line),
                         "MAE LSFG %.3f  REPEAT %.3f   WORSE %" PRIu64 "/%" PRIu64,
                         sample->mae,sample->repeat_mae,quality_worse,quality_checks);
            }
        }else
#endif
        {
        VkSubmitInfo si={.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.commandBufferCount=1,.pCommandBuffers=&cmds[dir]};
        for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
            size_t k=(size_t)y*W+x;
            f[0].pixels[k]=scene(x,y,shift);
            f[1].pixels[k]=scene(x,y,next);
            f[2].pixels[k]=0;
        }
        VK_CHECK(vkResetFences(dev,1,&fence));
        VK_CHECK(vkQueueSubmit(queue,1,&si,fence));
        VK_CHECK(vkWaitForFences(dev,1,&fence,VK_TRUE,UINT64_C(30000000000)));
        VK_CHECK(vkGetQueryPoolResults(dev,qp,0,2,sizeof(ticks),ticks,sizeof(uint64_t),VK_QUERY_RESULT_64_BIT));
        if(!ufg_timestamp_ms(ticks[0],ticks[1],bits,props.limits.timestampPeriod,&ms))goto done;
        size_t errors=0;
        for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++)
            if(f[2].pixels[(size_t)y*W+x]!=scene(x,y,mid))errors++;
#ifdef UFG_NATIVE_TITLE
        if(!present || errors || stats.pairs==0 || (stats.pairs+1)%300==0)
#endif
        fprintf(stderr,"device=%s size=%dx%d allocation_bytes=%" PRIu64 " dispatch_ms=%.6f mismatch_pixels=%zu\n",props.deviceName,W,H,total,ms,errors);
        if(errors)goto done;
        }
#ifdef UFG_NATIVE_TITLE
        if(present){
            double t=now_seconds();
            if(last_hud<0 || t-last_hud>=0.5){
                hud=ufg_snapshot(&stats,display.refresh,0);
                last_hud=t;
            }
            hud.fg_bypass=!fg_enabled;
            hud.lsfg_live=lsfg!=NULL;
            hud.lsfg_gpu=gpu_present;
            hud.source_pc=live_scene==2;
            double before=now_seconds();
            ufg_hud_draw(f[0].pixels,W,H,&hud);
            ufg_pf_hud(f[0].pixels,W,H,&preflight,&shaders,lsfg_status,quality_line);
            if(fg_enabled){
                ufg_hud_draw(f[2].pixels,W,H,&hud);
                ufg_pf_hud(f[2].pixels,W,H,&preflight,&shaders,lsfg_status,quality_line);
            }
            stats.overlay_seconds+=now_seconds()-before;
        }
#endif
#ifdef UFG_NATIVE_TITLE
        double present_start=present?now_seconds():0;
#endif
        if(present){
            if(!display_frame(&display,dev,queue,f[0].buffer,W,H))goto done;
#ifdef UFG_NATIVE_TITLE
            last_frame_id++;
            if(fg_enabled){
            if(gpu_present){
                const VkBufferImageCopy regions[]={
                    {.bufferOffset=(UFG_HUD_Y*W+UFG_HUD_X)*4,.bufferRowLength=W,
                     .imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},
                     .imageOffset={UFG_HUD_X,UFG_HUD_Y,0},.imageExtent={UFG_HUD_WIDTH,UFG_HUD_HEIGHT,1}},
                    {.bufferOffset=(UFG_PF_Y*W+UFG_PF_X)*4,.bufferRowLength=W,
                     .imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},
                     .imageOffset={UFG_PF_X,UFG_PF_Y,0},.imageExtent={UFG_PF_WIDTH,UFG_PF_HEIGHT,1}}
                };
                if(!display_frame_source(&display,dev,queue,f[2].buffer,W,H,ufg_lsfg_live_output(lsfg),regions,2))goto done;
            }else
#endif
            if(!display_frame(&display,dev,queue,f[2].buffer,W,H))goto done;
#ifdef UFG_NATIVE_TITLE
            last_frame_id++;
            }
#endif
        }
#ifdef UFG_NATIVE_TITLE
        if(present){
            double presented=now_seconds();
            stats.prepare_seconds+=present_start-pair_start;
            stats.present_seconds+=presented-present_start;
            if(fg_enabled){
                ufg_record(&stats,ms,presented-start);
                if(lsfg)completed_captures++;
            }
            else ufg_record_original(&stats,presented-start);
            last_original_shift=shift;
            if(display.submitted!=stats.pairs+stats.generated ||
               display.submitted!=last_frame_id-first_frame_id+1)goto done;
            if(stats.elapsed>=next_log){
                UfgHud sample=ufg_snapshot(&stats,display.refresh,0);
                char line[512];
                snprintf(line,sizeof(line),"SAMPLE session=%" PRIu64 " elapsed=%.3f pairs=%" PRIu64
                         " generated_submitted=%" PRIu64 " total_sub_s=%.3f gpu_mean_ms=%.3f gpu_p95_ms=%.3f gpu_max_ms=%.3f"
                         " quality_checks=%" PRIu64 " quality_worse=%" PRIu64 " last_mae=%.6f repeat_mae=%.6f prepare_mean_ms=%.3f present_mean_ms=%.3f frame_id_last=%" PRIu64,
                         session,stats.elapsed,stats.pairs,stats.generated,ufg_rate(stats.pairs+stats.generated,stats.elapsed),
                         sample.mean,sample.p95,sample.maximum,quality_checks,quality_worse,
                         last_quality.mae,last_quality.repeat_mae,
                         stats.prepare_seconds*1000/stats.pairs,stats.present_seconds*1000/stats.pairs,last_frame_id);
                ufg_evidence_log(&evidence,line);
                if(lsfg && live_scene==2)
                    ufg_stream_evidence(&evidence,"STREAM_SAMPLE",session,stats.elapsed,ufg_lsfg_stream_stats(lsfg));
                next_log=stats.elapsed+5;
            }
            ufg_advance(&motion);
            continue;
        }
#endif
        samples[p]=ms;sum+=ms;if(ms>maximum)maximum=ms;
        if(ms>1000.0/60.0)over16++;
        if(ms>1000.0/30.0)over33++;
        p++;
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
        fprintf(stderr,"UFG_PRESENT_SUBMITTED real=%u generated=%u total=%" PRIu64 " refresh_millihz=%u\n",pairs,pairs,display.submitted,display.refresh);
        fputs("UFG_PRESENT_SEQUENCE_OK submitted only; not verified scanout or LSFG\n",stderr);
    }else fputs("UFG_MIDPOINT_OK known motion only; no presentation or LSFG\n",stderr);
    rc=0;
done:
    if(file)fclose(file);free(code);free(families);free(devices);
    if(dev){
        (void)vkDeviceWaitIdle(dev);
#ifdef UFG_NATIVE_TITLE
        ufg_videoout_stop();
        if(evidence.log)fclose(evidence.log);
        ufg_lsfg_live_close(lsfg);
#endif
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
