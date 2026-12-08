#include "lsfg_backend.h"
#include "lsfg_translate.h"
#include "lsfg_native.h"
#include "lsfg_blit.h"
#include "overlay.h"
#include "lsfg_sha256.h"
#ifdef UFG_NATIVE_TITLE
#include "pc_clip_stream.h"
#endif
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#ifndef UFG_NATIVE_TITLE
#include <chrono>
#endif
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <set>
#include <stdexcept>
#include <string_view>

namespace {
void check(VkResult result, const char* operation) {
    if (result != VK_SUCCESS)
        throw std::runtime_error(std::string(operation) + " VkResult=" + std::to_string(result));
}

lsfg::ShaderModules read_modules(const char* path) {
    // Verify the exact Steam 3.2.2.0 input before the resource parser sees any bytes.
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file || file.tellg() != 7521280) throw std::runtime_error("expected Lossless.dll 3.2.2.0");
    std::vector<uint8_t> bytes(static_cast<size_t>(file.tellg()));
    file.seekg(0);
    if (!file.read(reinterpret_cast<char*>(bytes.data()), bytes.size())) throw std::runtime_error("DLL read failed");
    unsigned char digest[32];
    ufg_sha256(bytes, digest);
    char hex[65]{};
    for (size_t i=0; i<sizeof(digest); ++i) std::snprintf(hex+2*i, 3, "%02x", digest[i]);
    if (std::string_view(hex) != "626b196d799606cd4250b7b29e04228692ab70cf56a5d1bbb56d748c8219f0eb")
        throw std::runtime_error("unsupported Lossless.dll SHA-256");
    lsfg::ShaderModules modules;
    auto status = lsfg::ParseShaderModules(bytes, modules);
    if (status != lsfg::LosslessStatus::Ok) throw std::runtime_error(lsfg::LosslessStatusText(status));
    std::set<uint32_t> capabilities;
    for (const auto& [id, words] : modules) {
        const auto info = lsfg::DescribeSpirv(words);
        if (!info.valid) throw std::runtime_error("invalid shader entry point");
        capabilities.insert(info.capabilities.begin(), info.capabilities.end());
    }
    std::printf("modules=%zu capabilities=", modules.size());
    for (auto cap : capabilities) std::printf(" %s", lsfg::SpirvCapabilityName(cap).c_str());
    std::puts("");
    return modules;
}

// Texture translated by a known integer offset. Only source images reach LSFG.
// Reference pixels are evaluated separately after GPU readback.
uint32_t texture_pixel(int x, int y, int offset) {
    unsigned u = static_cast<unsigned>(x-offset+4096), v = static_cast<unsigned>(y);
    unsigned tile = (u/31u)*37u + (v/27u)*59u;
    unsigned r = (tile + u*2u + v) & 255u;
    unsigned g = (tile*3u + u + v*2u) & 255u;
    unsigned b = (tile*7u + u + v) & 255u;
    return 0xff000000u | (b<<16) | (g<<8) | r;
}

class LiveScene {
public:
    explicit LiveScene(VkExtent2D extent,bool night)
        : width(extent.width), height(extent.height), canvas_width(width+camera_travel),
          panel_width(width/6), panel_height(height/5),
          panel_x(width/12), panel_y(height*7/16),
          post_x(width*2/5), post_y(height/3), post_width(std::max(5,width/48)), post_height(height/3),
          sign_x(width*3/4), sign_y(height*7/20),
          sign_scale(std::max(1,width/640)), sign_width(54*sign_scale), sign_height(11*sign_scale),
          city(size_t(canvas_width)*height), panel(size_t(panel_width)*panel_height),
          post(size_t(post_width)*post_height), sign(size_t(sign_width)*sign_height) {
        const uint32_t sky=night?0xff2e1a26u:0xff6a4e37u;
        const uint32_t towers=night?0xff30242cu:0xff5d5148u;
        const uint32_t windows=night?0xff89b6dcu:0xff849399u;
        for(int y=0;y<height;++y){
            const auto shade=uint32_t(y*20/height)*0x10101u;
            std::fill_n(city.data()+size_t(y)*canvas_width,canvas_width,sky+shade);
        }
        const int road=height*5/8;
        ufg_rect(city.data(),canvas_width,height,0,road,canvas_width,height-road,0xff292e35u);
        const int spacing=std::max(12,width/13);
        const int cell=std::max(3,spacing/8);
        for(int x=0,column=0;x<canvas_width;x+=spacing,++column){
            int building_top=height*(5+(column*7)%11+(column*3)%5)/32;
            ufg_rect(city.data(),canvas_width,height,x,building_top,spacing-cell,road-building_top,towers);
            for(int y=building_top+cell;y+cell<road;y+=cell*3)
                for(int window=cell;window+cell<spacing-cell;window+=cell*2)
                    if(((window/cell)+(y/cell)+column)%4!=0)
                        ufg_rect(city.data(),canvas_width,height,x+window,y,cell,cell,windows);
        }
        const int stripe=std::max(2,height/100);
        for(int x=0;x<canvas_width;x+=spacing)
            ufg_rect(city.data(),canvas_width,height,x,height*13/16,spacing/2,stripe,0xffa4a2a4u);

        std::fill(panel.begin(),panel.end(),night?0xff638be8u:0xff82b777u);
        ufg_rect(panel.data(),panel_width,panel_height,0,panel_height/2,panel_width,panel_height/2,0xff375466u);
        const int edge=std::max(2,panel_height/16);
        for(int x=edge;x+edge*2<panel_width;x+=edge*4)
            ufg_rect(panel.data(),panel_width,panel_height,x,edge,edge*2,panel_height/3,0xffe6d3b4u);
        std::fill(post.begin(),post.end(),0xff2b3648u);
        ufg_rect(post.data(),post_width,post_height,0,0,std::max(1,post_width/5),post_height,0xff788498u);
        std::fill(sign.begin(),sign.end(),0xff222222u);
        ufg_text(sign.data(),sign_width,sign_height,2*sign_scale,2*sign_scale,sign_scale,
                 night?"NIGHT":"DUSK",0xffeeeeeeu);
    }

    void render(int offset,uint32_t* output) const {
        const int camera=std::clamp(offset/4,0,camera_travel);
        for(int y=0;y<height;++y)
            std::memcpy(output+size_t(y)*width,city.data()+size_t(y)*canvas_width+camera,
                        size_t(width)*sizeof(uint32_t));
        place(output,panel,panel_x+offset,panel_y,panel_width,panel_height);
        place(output,post,post_x,post_y,post_width,post_height);
        place(output,sign,sign_x,sign_y,sign_width,sign_height);
    }

    uint32_t pixel(int x,int y,int offset) const {
        if(x>=sign_x && x<sign_x+sign_width && y>=sign_y && y<sign_y+sign_height)
            return sign[size_t(y-sign_y)*sign_width+x-sign_x];
        if(x>=post_x && x<post_x+post_width && y>=post_y && y<post_y+post_height)
            return post[size_t(y-post_y)*post_width+x-post_x];
        const int u=x-panel_x-offset, v=y-panel_y;
        if(u>=0 && u<panel_width && v>=0 && v<panel_height)
            return panel[size_t(v)*panel_width+u];
        return city[size_t(y)*canvas_width+x+std::clamp(offset/4,0,camera_travel)];
    }

private:
    void place(uint32_t* output,const std::vector<uint32_t>& layer,int left,int top,int w,int h) const {
        const int first=std::max(0,left), last=std::min(width,left+w);
        if(first>=last)return;
        for(int y=0;y<h && top+y<height;++y)
            std::memcpy(output+size_t(top+y)*width+first,layer.data()+size_t(y)*w+first-left,
                        size_t(last-first)*sizeof(uint32_t));
    }
    static constexpr int camera_travel=240;
    int width,height,canvas_width,panel_width,panel_height,panel_x,panel_y;
    int post_x,post_y,post_width,post_height,sign_x,sign_y,sign_scale,sign_width,sign_height;
    std::vector<uint32_t> city,panel,post,sign;
};

struct Fixture {
    VkExtent2D extent;
    VkInstance instance{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};
    uint32_t family{};
    VmaAllocator allocator{};
    VkCommandPool pool{};
    VkCommandBuffer cmd{};
    VkFence fence{};
    VkQueryPool timing{};
    uint32_t timestamp_bits{};
    float timestamp_period{};
    double gpu_ms{};
    double capture_ms{};
    VkBuffer staging{};
    VmaAllocation staging_memory{};
    uint32_t* mapped{};
    VkImage scene_source{};
    VmaAllocation scene_memory{};
    std::vector<uint8_t> external_source;
    char source_digest[65]{};
    std::vector<uint32_t> clip;
    char clip_digest[65]{};
    bool use_clip=false;
#ifdef UFG_NATIVE_TITLE
    PcClipStream stream;
    std::array<uint8_t,16> stream_token{};
    UfgStreamStartup stream_startup{"inactive",0};
#endif
    static constexpr int clip_width=320,clip_height=180,clip_phases=32,clip_scale=8;
    lsfg::Backend backend;

    bool owns_device=true;
    std::unique_ptr<LiveScene> live_scene;

    explicit Fixture(VkExtent2D size) : extent(size) {}
    ~Fixture() {
        backend.Destroy();
        if (scene_source) vmaDestroyImage(allocator,scene_source,scene_memory);
        if (staging) vmaDestroyBuffer(allocator, staging, staging_memory);
        if (timing) vkDestroyQueryPool(device, timing, nullptr);
        if (fence) vkDestroyFence(device, fence, nullptr);
        if (pool) vkDestroyCommandPool(device, pool, nullptr);
        if (allocator) vmaDestroyAllocator(allocator);
        if (owns_device && device) vkDestroyDevice(device, nullptr);
        if (owns_device && instance) vkDestroyInstance(instance, nullptr);
    }
    uint32_t pixel(int x,int y,int offset) const {
        if(use_clip)return clip_frame(offset)[size_t(y/clip_scale)*clip_width+x/clip_scale];
        if(live_scene)return live_scene->pixel(x,y,offset);
        if(external_source.empty())return texture_pixel(x,y,offset);
        constexpr int margin=64;
        const auto col=x-offset+margin;
        const auto row_width=static_cast<int>(extent.width)+2*margin;
        if(col<0 || col>=row_width)throw std::runtime_error("external source translation out of bounds");
        uint32_t value;
        std::memcpy(&value,external_source.data()+8+(size_t(y)*row_width+col)*4,sizeof(value));
        return value;
    }

    const uint32_t *clip_frame(int offset) const {
        const unsigned phase=static_cast<unsigned>(offset/4)%clip_phases;
        return clip.data()+size_t(phase)*clip_width*clip_height;
    }

    void load_clip(const char *path) {
        if(extent.width!=clip_width*clip_scale || extent.height!=clip_height*clip_scale)
            throw std::runtime_error("invalid external clip extent");
        constexpr size_t pixels=size_t(clip_width)*clip_height*clip_phases;
        std::ifstream file(path,std::ios::binary|std::ios::ate);
        if(!file || file.tellg()!=static_cast<std::streamoff>(8+pixels*4))
            throw std::runtime_error("external clip missing or has wrong size");
        std::vector<uint8_t> data(8+pixels*4);
        file.seekg(0);
        if(!file.read(reinterpret_cast<char*>(data.data()),data.size()) ||
           std::memcmp(data.data(),"UFGCLP01",8)!=0)
            throw std::runtime_error("invalid external clip");
        uint8_t digest[32];
        ufg_sha256(data,digest);
        for(size_t i=0;i<sizeof(digest);i++)std::snprintf(clip_digest+2*i,3,"%02x",digest[i]);
        clip.resize(pixels);
        std::memcpy(clip.data(),data.data()+8,pixels*4);
    }

    void render(int offset,uint32_t *target,bool measured_stream=false) {
        if(use_clip){
            const auto *pixels=clip_frame(offset);
#ifdef UFG_NATIVE_TITLE
            const unsigned phase=static_cast<unsigned>(offset/4)%clip_phases;
            if(const auto *received=stream.select(phase,measured_stream))pixels=received;
#else
            (void)measured_stream;
#endif
            for(int y=0;y<clip_height;y++){
                auto *row=target+size_t(y*clip_scale)*extent.width;
                for(int x=0;x<clip_width;x++)
                    std::fill_n(row+x*clip_scale,clip_scale,pixels[y*clip_width+x]);
                for(int i=1;i<clip_scale;i++)std::copy_n(row,extent.width,row+i*extent.width);
            }
        }else if(live_scene)live_scene->render(offset,target);
        else{
            for(unsigned y=0;y<extent.height;y++)for(unsigned x=0;x<extent.width;x++)
                target[size_t(y)*extent.width+x]=pixel(x,y,offset);
        }
    }

    void load_external_source(const char *path) {
        const size_t expected=8+(size_t(extent.width)+128)*extent.height*4;
        std::ifstream file(path,std::ios::binary|std::ios::ate);
        if(!file || file.tellg()!=static_cast<std::streamoff>(expected))
            throw std::runtime_error("external source missing or has wrong size");
        external_source.resize(expected);
        file.seekg(0);
        if(!file.read(reinterpret_cast<char*>(external_source.data()),expected) ||
           std::memcmp(external_source.data(),"UFGSRC01",8)!=0)
            throw std::runtime_error("invalid external source");
        uint8_t digest[32];
        ufg_sha256(external_source,digest);
        for(size_t i=0;i<sizeof(digest);i++)std::snprintf(source_digest+2*i,3,"%02x",digest[i]);
    }

    VkDeviceSize bytes() const { return VkDeviceSize(extent.width)*extent.height*4; }

#ifndef UFG_NATIVE_TITLE
    void start(const lsfg::ShaderModules& shaders) {
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion=VK_API_VERSION_1_2;
        VkInstanceCreateInfo ii{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ii.pApplicationInfo=&app;
        check(vkCreateInstance(&ii,nullptr,&instance),"instance");
        uint32_t count=0;
        check(vkEnumeratePhysicalDevices(instance,&count,nullptr),"device count");
        if (!count) throw std::runtime_error("no Vulkan device");
        std::vector<VkPhysicalDevice> devices(count);
        check(vkEnumeratePhysicalDevices(instance,&count,devices.data()),"devices");
        for (auto candidate : devices) {
            VkPhysicalDeviceProperties props{};
            vkGetPhysicalDeviceProperties(candidate,&props);
            if (props.apiVersion<VK_API_VERSION_1_2) continue;
            uint32_t n=0;
            vkGetPhysicalDeviceQueueFamilyProperties(candidate,&n,nullptr);
            std::vector<VkQueueFamilyProperties> families(n);
            vkGetPhysicalDeviceQueueFamilyProperties(candidate,&n,families.data());
            for (family=0; family<n; ++family) {
                if (families[family].queueFlags & VK_QUEUE_COMPUTE_BIT) {
                    timestamp_bits=families[family].timestampValidBits;
                    timestamp_period=props.limits.timestampPeriod;
                    physical=candidate;
                    std::printf("device=%s resolution=%ux%u\n",props.deviceName,extent.width,extent.height);
                    break;
                }
            }
            if (physical) break;
        }
        if (!physical) throw std::runtime_error("requires a Vulkan 1.2 compute queue");
        VkPhysicalDeviceVulkan12Features v12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        features.pNext=&v12;
        vkGetPhysicalDeviceFeatures2(physical,&features);
        VkPhysicalDeviceFeatures enabled{};
        enabled.shaderStorageImageExtendedFormats=features.features.shaderStorageImageExtendedFormats;
        enabled.shaderStorageImageWriteWithoutFormat=features.features.shaderStorageImageWriteWithoutFormat;
        if (!v12.shaderFloat16 || !enabled.shaderStorageImageExtendedFormats || !enabled.shaderStorageImageWriteWithoutFormat)
            throw std::runtime_error("requires FP16, extended storage formats and storage image writes without format");
        VkPhysicalDeviceShaderFloat16Int8Features fp16{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT16_INT8_FEATURES};
        fp16.shaderFloat16=VK_TRUE;
        float priority=1;
        VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qi.queueFamilyIndex=family; qi.queueCount=1; qi.pQueuePriorities=&priority;
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        di.queueCreateInfoCount=1; di.pQueueCreateInfos=&qi;
        di.pEnabledFeatures=&enabled; di.pNext=&fp16;
        check(vkCreateDevice(physical,&di,nullptr,&device),"device");
        vkGetDeviceQueue(device,family,0,&queue);
        create_resources(shaders);
    }
#endif
    void create_resources(const lsfg::ShaderModules& shaders) {
        VmaVulkanFunctions functions{};
        functions.vkGetInstanceProcAddr=vkGetInstanceProcAddr;
        functions.vkGetDeviceProcAddr=vkGetDeviceProcAddr;
        VkPhysicalDeviceMemoryProperties memory_props{};
        vkGetPhysicalDeviceMemoryProperties(physical,&memory_props);
        std::array<VkDeviceSize,VK_MAX_MEMORY_HEAPS> limits{};
        for (uint32_t i=0;i<memory_props.memoryHeapCount;++i)
            limits[i]=std::min<VkDeviceSize>(memory_props.memoryHeaps[i].size, (256u*1024u*1024u)/memory_props.memoryHeapCount);
        VmaAllocatorCreateInfo ai{};
        ai.pVulkanFunctions=&functions;
        ai.pHeapSizeLimit=limits.data();
        ai.preferredLargeHeapBlockSize=32u*1024u*1024u;
        ai.instance=instance; ai.device=device; ai.physicalDevice=physical; ai.vulkanApiVersion=VK_API_VERSION_1_2;
        check(vmaCreateAllocator(&ai,&allocator),"allocator");
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size=bytes(); bi.usage=VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        VmaAllocationCreateInfo alloc{};
        alloc.usage=VMA_MEMORY_USAGE_AUTO;
        alloc.flags=VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
        VmaAllocationInfo memory{};
        check(vmaCreateBuffer(allocator,&bi,&alloc,&staging,&staging_memory,&memory),"staging buffer");
        mapped=static_cast<uint32_t*>(memory.pMappedData);
        VkCommandPoolCreateInfo pi{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        pi.queueFamilyIndex=family; pi.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        check(vkCreateCommandPool(device,&pi,nullptr,&pool),"command pool");
        VkCommandBufferAllocateInfo ci{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        ci.commandPool=pool; ci.commandBufferCount=1; ci.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        check(vkAllocateCommandBuffers(device,&ci,&cmd),"command buffer");
        VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        check(vkCreateFence(device,&fi,nullptr,&fence),"fence");
        std::string error;
        if (!backend.Create(physical,device,allocator,shaders,extent.width,extent.height,
                            VK_FORMAT_R8G8B8A8_UNORM,1.0f,error)) throw std::runtime_error(error);
        std::printf("backend=%s\n",backend.Notes().c_str());
        VmaTotalStatistics usage{};
        vmaCalculateStatistics(allocator,&usage);
        std::printf("VMA after create (including staging) allocated=%llu block_bytes=%llu allocations=%u\n",
                    static_cast<unsigned long long>(usage.total.statistics.allocationBytes),
                    static_cast<unsigned long long>(usage.total.statistics.blockBytes),
                    usage.total.statistics.allocationCount);
    }

    void transition(VkImage image,VkImageLayout old_layout,VkImageLayout new_layout,
                    VkPipelineStageFlags src,VkAccessFlags access_src,VkPipelineStageFlags dst,VkAccessFlags access_dst) {
        VkImageMemoryBarrier barrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
        barrier.oldLayout=old_layout; barrier.newLayout=new_layout;
        barrier.srcAccessMask=access_src; barrier.dstAccessMask=access_dst;
        barrier.srcQueueFamilyIndex=barrier.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
        barrier.image=image; barrier.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
        vkCmdPipelineBarrier(cmd,src,dst,0,0,nullptr,0,nullptr,1,&barrier);
    }

    void create_timing(uint32_t bits,float period) {
        VkQueryPoolCreateInfo info{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        info.queryType=VK_QUERY_TYPE_TIMESTAMP;
        info.queryCount=scene_source ? 4 : 2;
        check(vkCreateQueryPool(device,&info,nullptr,&timing),"timing queries");
        timestamp_bits=bits;
        timestamp_period=period;
    }

    void begin_commands() {
        check(vkResetCommandBuffer(cmd,0),"reset command buffer");
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        begin.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        check(vkBeginCommandBuffer(cmd,&begin),"begin");
    }

    VkBufferImageCopy image_region() const {
        VkBufferImageCopy copy{};
        copy.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
        copy.imageExtent={extent.width,extent.height,1};
        return copy;
    }

    void record_readback(VkImage image) {
        const auto copy=image_region();
        vkCmdCopyImageToBuffer(cmd,image,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,staging,1,&copy);
        VkMemoryBarrier host{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
        host.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT; host.dstAccessMask=VK_ACCESS_HOST_READ_BIT;
        vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,
                             0,1,&host,0,nullptr,0,nullptr);
    }

    void finish_commands(bool readback) {
        check(vkEndCommandBuffer(cmd),"end");
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submit.commandBufferCount=1; submit.pCommandBuffers=&cmd;
        check(vkResetFences(device,1,&fence),"reset fence");
        check(vkQueueSubmit(queue,1,&submit,fence),"submit");
        const uint64_t timeout_ns=timing ? 5000000000ULL : 120000000000ULL;
        if (vkWaitForFences(device,1,&fence,VK_TRUE,timeout_ns)!=VK_SUCCESS) {
            std::fputs("GPU wait failed; terminating standalone test\n",stderr);
#ifdef UFG_NATIVE_TITLE
            ufg_lsfg_wait_for_manual_close();
#else
            std::_Exit(2);
#endif
        }
        if (readback) check(vmaInvalidateAllocation(allocator,staging_memory,0,bytes()),"invalidate");
    }

    void capture_source(VkImage input) {
        constexpr auto transfer=VK_PIPELINE_STAGE_TRANSFER_BIT;
        const auto upload=image_region();
        transition(scene_source,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                   VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,0,transfer,VK_ACCESS_TRANSFER_WRITE_BIT);
        vkCmdCopyBufferToImage(cmd,staging,scene_source,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&upload);
        transition(scene_source,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                   transfer,VK_ACCESS_TRANSFER_WRITE_BIT,transfer,VK_ACCESS_TRANSFER_READ_BIT);
        VkImageCopy capture{};
        capture.srcSubresource=capture.dstSubresource=upload.imageSubresource;
        capture.extent=upload.imageExtent;
        if(timing)vkCmdWriteTimestamp(cmd,transfer,timing,2);
        vkCmdCopyImage(cmd,scene_source,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                       input,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&capture);
        if(timing)vkCmdWriteTimestamp(cmd,transfer,timing,3);
    }

    void enable_capture() {
        VkImageCreateInfo image{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        image.imageType=VK_IMAGE_TYPE_2D;
        image.format=VK_FORMAT_R8G8B8A8_UNORM;
        image.extent={extent.width,extent.height,1};
        image.mipLevels=image.arrayLayers=1;
        image.samples=VK_SAMPLE_COUNT_1_BIT;
        image.tiling=VK_IMAGE_TILING_OPTIMAL;
        image.usage=VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        VmaAllocationCreateInfo alloc{};
        alloc.usage=VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
        check(vmaCreateImage(allocator,&image,&alloc,&scene_source,&scene_memory,nullptr),"scene source image");
        for(unsigned y=0;y<extent.height;y++)for(unsigned x=0;x<extent.width;x++)
            mapped[size_t(y)*extent.width+x]=pixel(x,y,24);
        check(vmaFlushAllocation(allocator,staging_memory,0,bytes()),"flush capture oracle");
        begin_commands();
        VkImage input=backend.FrameImage();
        constexpr auto transfer=VK_PIPELINE_STAGE_TRANSFER_BIT;
        transition(input,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                   VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,0,transfer,VK_ACCESS_TRANSFER_WRITE_BIT);
        capture_source(input);
        transition(input,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                   transfer,VK_ACCESS_TRANSFER_WRITE_BIT,transfer,VK_ACCESS_TRANSFER_READ_BIT);
        record_readback(input);
        finish_commands(true);
        for(unsigned y=0;y<extent.height;y++)for(unsigned x=0;x<extent.width;x++)
            if(mapped[size_t(y)*extent.width+x]!=pixel(x,y,24))
                throw std::runtime_error("owned image capture mismatch");
        std::puts("UFG_OWNED_CAPTURE_EXACT");
    }

    bool frame(int offset,bool readback=true,bool measured_stream=false) {
        render(offset,mapped,measured_stream);
        check(vmaFlushAllocation(allocator,staging_memory,0,bytes()),"flush");
        begin_commands();
        VkImage input=backend.FrameImage();
        constexpr auto transfer=VK_PIPELINE_STAGE_TRANSFER_BIT, compute=VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
        transition(input,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                   VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,0,transfer,VK_ACCESS_TRANSFER_WRITE_BIT);
        const auto copy=image_region();
        if(timing)vkCmdResetQueryPool(cmd,timing,0,scene_source?4:2);
        if(scene_source)capture_source(input);
        else vkCmdCopyBufferToImage(cmd,staging,input,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&copy);
        transition(input,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_IMAGE_LAYOUT_GENERAL,
                   transfer,VK_ACCESS_TRANSFER_WRITE_BIT,compute,VK_ACCESS_SHADER_READ_BIT);
        if (timing) {
            vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,timing,0);
        }
        bool generated=backend.Record(cmd);
        if (timing) vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,timing,1);
        if (generated) {
            transition(backend.OutputImage(),VK_IMAGE_LAYOUT_GENERAL,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                       compute,VK_ACCESS_SHADER_WRITE_BIT,transfer,VK_ACCESS_TRANSFER_READ_BIT);
            if (readback) record_readback(backend.OutputImage());
        }
        finish_commands(generated && readback);
        if (generated && timing) {
            uint64_t ticks[4]{};
            check(vkGetQueryPoolResults(device,timing,0,scene_source?4:2,sizeof(ticks),ticks,sizeof(ticks[0]),
                                        VK_QUERY_RESULT_64_BIT),"timing results");
            uint64_t mask=timestamp_bits==64 ? UINT64_MAX : (uint64_t{1}<<timestamp_bits)-1;
            gpu_ms=double((ticks[1]-ticks[0])&mask)*timestamp_period/1000000.0;
            if(scene_source)capture_ms=double((ticks[3]-ticks[2])&mask)*timestamp_period/1000000.0;
        }
        return generated;
    }

    UfgLsfgQuality compare(int offset,int step) const {
        double generated=0,repeat=0,next=0;
        for (unsigned y=0;y<extent.height;++y) for (unsigned x=0;x<extent.width;++x) {
            uint32_t mid=pixel(x,y,offset-step/2),prev=pixel(x,y,offset-step),cur=pixel(x,y,offset);
            uint32_t output=mapped[y*extent.width+x];
            for (int shift : {0,8,16}) {
                int target=(mid>>shift)&255;
                auto difference=[&](uint32_t p){return std::abs(int((p>>shift)&255)-target);};
                generated+=difference(output); repeat+=difference(prev); next+=difference(cur);
            }
        }
        double samples=3.0*extent.width*extent.height;
        std::printf("RGB MAE midpoint=%.4f repeat_previous=%.4f repeat_current=%.4f\n",
                    generated/samples,repeat/samples,next/samples);
        return {generated/samples,std::min(repeat,next)/samples};
    }
};
}

static void run_sessions(Fixture& fixture) {
    for (int step : {8,-8}) {
        fixture.backend.Reset();
        for (int i=0;i<4;++i) {
            int offset=(step>0 ? 0 : 64)+step*i;
            bool generated=fixture.frame(offset);
            if (generated!=(i>=2)) throw std::runtime_error("unexpected warmup/output order");
            if (generated) {
                auto quality=fixture.compare(offset,step);
                if (quality.mae>=quality.repeat_mae)
                    throw std::runtime_error("startup output did not beat both repeated frames");
            }
        }
    }
    std::printf("UFG_LSFG_PASS inputs=%llu generated=%llu sessions=2\n",
                static_cast<unsigned long long>(fixture.backend.Frames()),
                static_cast<unsigned long long>(fixture.backend.Generated()));
}

struct UfgLsfgLive {
    Fixture fixture;
    explicit UfgLsfgLive(VkExtent2D extent) : fixture(extent) {}
};

#ifdef UFG_NATIVE_TITLE
extern "C" const char* ufg_lsfg_native_open(VkInstance instance, VkPhysicalDevice physical,
                                            VkDevice device, VkQueue queue, uint32_t family,
                                            uint32_t bits, float period, UfgLsfgLive** result) {
    constexpr auto path="/data/ufg-lsfg/Lossless.dll";
    if (FILE* f=std::fopen(path,"rb")) std::fclose(f);
    else return "DLL UNAVAILABLE";
    try {
        auto shaders=read_modules(path);
        auto live=std::make_unique<UfgLsfgLive>(VkExtent2D{2560,1440});
        auto& fixture=live->fixture;
        fixture.owns_device=false;
        fixture.instance=instance;
        fixture.physical=physical;
        fixture.device=device;
        fixture.queue=queue;
        fixture.family=family;
        fixture.create_resources(shaders);
        fixture.load_external_source("/data/ufg-lsfg/PPSA99298-source.rgba");
        fixture.enable_capture();
        run_sessions(fixture);
        std::vector<uint8_t>().swap(fixture.external_source);
        fixture.load_clip("/data/ufg-lsfg/PPSA99298-clip.rgba");
        fixture.create_timing(bits,period);
        *result=live.release();
        return "PASS - EXTERNAL SOURCE / 4 OUTPUTS";
    } catch (const std::exception& e) {
        std::fprintf(stderr,"UFG_LSFG_FAIL %s\n",e.what());
        return "FAIL - SEE LOG";
    }
}

#endif

extern "C" int ufg_lsfg_live_reset(UfgLsfgLive* live,int previous,int current) {
    try {
        auto& fixture=live->fixture;
        if (!fixture.live_scene) fixture.live_scene=std::make_unique<LiveScene>(fixture.extent,false);
        fixture.backend.Reset();
        return !fixture.frame(previous) && !fixture.frame(current);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"UFG_LSFG_WARMUP_FAIL %s\n",e.what());
        return 0;
    }
}

static uint32_t bgra(uint32_t rgba) {
    return (rgba&0xff00ff00u) | ((rgba&255u)<<16) | ((rgba>>16)&255u);
}

extern "C" int ufg_lsfg_live_scene(UfgLsfgLive* live,int scene) {
    try {
        auto& fixture=live->fixture;
        if(scene==2 && fixture.clip.empty())return 0;
        if(scene!=2)fixture.live_scene=std::make_unique<LiveScene>(fixture.extent,scene==1);
#ifdef UFG_NATIVE_TITLE
        fixture.stream.stop();
        fixture.stream_startup={"inactive",0};
        if(scene==2){
            FILE *key=std::fopen("/data/ufg-lsfg/PPSA99298-stream.key","rb");
            if(!key){
                fixture.stream_startup={"key_open",errno};
            }else{
                errno=0;
                const size_t size=std::fread(fixture.stream_token.data(),1,fixture.stream_token.size(),key);
                const int extra=size==fixture.stream_token.size()?std::fgetc(key):EOF;
                const int error=errno;
                const bool read_failed=std::ferror(key)!=0;
                std::fclose(key);
                if(read_failed)fixture.stream_startup={"key_read",error};
                else if(size!=fixture.stream_token.size() || extra!=EOF)
                    fixture.stream_startup={"key_size",0};
                else{
                    fixture.stream.start(fixture.stream_token,5946);
                    fixture.stream_startup=fixture.stream.startup_status();
                }
            }
        }
#endif
        fixture.use_clip=scene==2;
        return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"UFG_LSFG_SCENE_FAIL %s\n",e.what());
        return 0;
    }
}

extern "C" int ufg_lsfg_live_original(UfgLsfgLive* live,int offset,uint32_t* original) {
    try {
        auto& fixture=live->fixture;
        if (!fixture.live_scene) fixture.live_scene=std::make_unique<LiveScene>(fixture.extent,false);
#ifdef UFG_NATIVE_TITLE
        if(fixture.use_clip)fixture.stream.poll(fixture.clip);
#endif
        fixture.render(offset,original,true);
        const size_t pixels=fixture.bytes()/sizeof(uint32_t);
        for (size_t i=0;i<pixels;++i) original[i]=bgra(original[i]);
        return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"UFG_LSFG_ORIGINAL_FAIL %s\n",e.what());
        return 0;
    }
}

extern "C" int ufg_lsfg_live_pair(UfgLsfgLive* live, int previous, int current, UfgLsfgQuality* quality,
                                  uint32_t* original, uint32_t* generated, double* ms) {
    try {
        auto& fixture=live->fixture;
#ifdef UFG_NATIVE_TITLE
        if(fixture.use_clip)fixture.stream.poll(fixture.clip);
#endif
        if (!fixture.frame(current,quality || generated,true)) throw std::runtime_error("generated frame missing");
        if (quality) *quality=fixture.compare(current,current-previous);
        fixture.render(previous,original);
        const size_t pixels=fixture.bytes()/sizeof(uint32_t);
        for (size_t i=0;i<pixels;++i) original[i]=bgra(original[i]);
        if (generated)
            for (size_t i=0;i<pixels;++i) generated[i]=bgra(fixture.mapped[i]);
        *ms=fixture.gpu_ms;
        return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"UFG_LSFG_LIVE_FAIL %s\n",e.what());
        return 0;
    }
}

extern "C" VkImage ufg_lsfg_live_output(UfgLsfgLive* live) {
    return live->fixture.backend.OutputImage();
}
extern "C" double ufg_lsfg_capture_ms(UfgLsfgLive* live) {
    return live->fixture.capture_ms;
}
extern "C" const char* ufg_lsfg_external_digest(UfgLsfgLive* live) {
    return live->fixture.source_digest;
}
extern "C" const char* ufg_lsfg_clip_digest(UfgLsfgLive* live) {
    return live->fixture.clip_digest;
}
#ifdef UFG_NATIVE_TITLE
extern "C" void ufg_lsfg_stream_reset(UfgLsfgLive* live) {
    live->fixture.stream.reset_stats();
}
extern "C" UfgStreamStats ufg_lsfg_stream_stats(UfgLsfgLive* live) {
    return live->fixture.stream.snapshot();
}

extern "C" UfgStreamStartup ufg_lsfg_stream_startup(UfgLsfgLive* live) {
#ifdef UFG_NATIVE_TITLE
    return live->fixture.stream_startup;
#else
    (void)live;
    return {"inactive",0};
#endif
}
#endif

extern "C" int ufg_lsfg_live_read_output(UfgLsfgLive* live,uint32_t* output) {
    try {
        auto& fixture=live->fixture;
        fixture.begin_commands();
        fixture.record_readback(fixture.backend.OutputImage());
        fixture.finish_commands(true);
        const size_t pixels=fixture.bytes()/sizeof(uint32_t);
        for (size_t i=0;i<pixels;++i) output[i]=bgra(fixture.mapped[i]);
        return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"UFG_LSFG_CAPTURE_FAIL %s\n",e.what());
        return 0;
    }
}

extern "C" void ufg_lsfg_live_close(UfgLsfgLive* live) { delete live; }
#ifndef UFG_NATIVE_TITLE
static void verify_gpu_blit(UfgLsfgLive& live, std::vector<uint32_t>& expected) {
    auto& fixture=live.fixture;
    if (!ufg_lsfg_live_read_output(&live,expected.data()))
        throw std::runtime_error("deferred capture failed");

    VkImageCreateInfo image{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    image.imageType=VK_IMAGE_TYPE_2D;
    image.format=VK_FORMAT_B8G8R8A8_UNORM;
    image.extent={fixture.extent.width,fixture.extent.height,1};
    image.mipLevels=image.arrayLayers=1;
    image.samples=VK_SAMPLE_COUNT_1_BIT;
    image.tiling=VK_IMAGE_TILING_OPTIMAL;
    image.usage=VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    VmaAllocationCreateInfo memory{};
    memory.usage=VMA_MEMORY_USAGE_AUTO;
    struct Target {
        VmaAllocator allocator;
        VkImage image{};
        VmaAllocation allocation{};
        ~Target() { if (image) vmaDestroyImage(allocator,image,allocation); }
    } target{fixture.allocator};
    check(vmaCreateImage(fixture.allocator,&image,&memory,&target.image,&target.allocation,nullptr),"blit target");
    constexpr auto transfer=VK_PIPELINE_STAGE_TRANSFER_BIT;
    fixture.begin_commands();
    fixture.transition(target.image,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                       VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,0,transfer,VK_ACCESS_TRANSFER_WRITE_BIT);
    ufg_blit_generated(fixture.cmd,ufg_lsfg_live_output(&live),target.image,fixture.extent.width,fixture.extent.height);
    fixture.transition(target.image,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                       transfer,VK_ACCESS_TRANSFER_WRITE_BIT,transfer,VK_ACCESS_TRANSFER_READ_BIT);
    fixture.record_readback(target.image);
    fixture.finish_commands(true);
    if (!std::equal(expected.begin(),expected.end(),fixture.mapped))
        throw std::runtime_error("GPU BGRA blit differs from CPU conversion");
    std::puts("UFG_GPU_BLIT_MATCH");
}

static void verify_renderer(VkExtent2D extent) {
    LiveScene scene(extent,false);
    std::vector<uint32_t> reference(size_t(extent.width)*extent.height);
    auto actual=reference;
    double old_ms=0, new_ms=0;
    for (int offset : {-int(extent.width)/8,0,8,480,960,int(extent.width)}) {
        const auto start=std::chrono::steady_clock::now();
        for (unsigned y=0;y<extent.height;++y)
            for (unsigned x=0;x<extent.width;++x)
                reference[size_t(y)*extent.width+x]=scene.pixel(x,y,offset);
        const auto baseline=std::chrono::steady_clock::now();
        scene.render(offset,actual.data());
        const auto optimized=std::chrono::steady_clock::now();
        old_ms+=std::chrono::duration<double,std::milli>(baseline-start).count();
        new_ms+=std::chrono::duration<double,std::milli>(optimized-baseline).count();
        if (actual!=reference) throw std::runtime_error("cached render differs from layered pixel reference");
    }
    std::printf("UFG_SCENE_RENDER_MATCH frames=6 reference_ms=%.3f cached_ms=%.3f\n",old_ms,new_ms);
}

int main(int argc,char** argv) {
    try {
        bool full=argc==3 && std::string_view(argv[2])=="--1440p";
        if (argc!=2 && !full) throw std::runtime_error("usage: ufg_lsfg_host /path/to/Lossless.dll [--1440p]");
        auto shaders=read_modules(argv[1]);
        UfgLsfgLive live(full ? VkExtent2D{2560,1440} : VkExtent2D{320,192});
        auto& fixture=live.fixture;
        verify_renderer(fixture.extent);
        fixture.start(shaders);
        fixture.enable_capture();
        run_sessions(fixture);
        if (!fixture.timestamp_bits) throw std::runtime_error("compute timestamps unavailable");
        fixture.create_timing(fixture.timestamp_bits,fixture.timestamp_period);
        std::vector<uint32_t> original(fixture.bytes()/4), generated(fixture.bytes()/4);
        for (int session=0;session<2;++session) {
            if (!ufg_lsfg_live_reset(&live,0,8)) throw std::runtime_error("live reset failed");
            int previous=8;
            for (int current : {16,24,16,8,0}) {
                double ms=0;
                UfgLsfgQuality quality{};
                if (!ufg_lsfg_live_pair(&live,previous,current,&quality,original.data(),generated.data(),&ms))
                    throw std::runtime_error("live pair failed");
                if (!(ms>0) || original[0]!=bgra(fixture.pixel(0,0,previous)))
                    throw std::runtime_error("live timing or original pixel mismatch");
                if (!(quality.mae<quality.repeat_mae))
                    throw std::runtime_error("live scene output did not beat both repeats");
                std::printf("UFG_LSFG_LIVE_PAIR gpu_ms=%.3f previous=%d current=%d\n",ms,previous,current);
                previous=current;
            }
        }
        double ms=0;
        if (!ufg_lsfg_live_pair(&live,0,8,nullptr,original.data(),nullptr,&ms))
            throw std::runtime_error("live frame without readback failed");
        verify_gpu_blit(live,generated);
        if (!ufg_lsfg_live_original(&live,40,original.data()) ||
            !ufg_lsfg_live_reset(&live,40,48))
            throw std::runtime_error("A/B resume warmup failed");
        UfgLsfgQuality resume_quality{};
        if (!ufg_lsfg_live_pair(&live,48,56,&resume_quality,original.data(),nullptr,&ms) ||
            !(resume_quality.mae<resume_quality.repeat_mae))
            throw std::runtime_error("A/B resume output failed");
        std::puts("UFG_AB_RESUME_OK");
        const int occlusion=int(fixture.extent.width)*2/5-int(fixture.extent.width)/12;
        const int previous=(occlusion/8)*8;
        if (!ufg_lsfg_live_scene(&live,1) || !ufg_lsfg_live_reset(&live,previous-8,previous))
            throw std::runtime_error("night cut warmup failed");
        UfgLsfgQuality cut_quality{};
        if (!ufg_lsfg_live_pair(&live,previous,previous+8,&cut_quality,original.data(),nullptr,&ms) ||
            !(cut_quality.mae<cut_quality.repeat_mae))
            throw std::runtime_error("night cut generated incorrect midpoint");
        std::puts("UFG_SCENE_CUT_OK");
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"FAIL %s\n",e.what());
        return 1;
    }
}
#endif
