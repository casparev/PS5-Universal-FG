#include "lsfg_backend.h"
#include "lsfg_translate.h"
#ifdef UFG_NATIVE_TITLE
#include "lsfg_native.h"
#endif
#include "lsfg_sha256.h"
#include <algorithm>
#include <array>
#include <cmath>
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
uint32_t pixel(int x, int y, int offset) {
    unsigned u = static_cast<unsigned>(x-offset+4096), v = static_cast<unsigned>(y);
    unsigned tile = (u/31u)*37u + (v/27u)*59u;
    unsigned r = (tile + u*2u + v) & 255u;
    unsigned g = (tile*3u + u + v*2u) & 255u;
    unsigned b = (tile*7u + u + v) & 255u;
    return 0xff000000u | (b<<16) | (g<<8) | r;
}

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
    VkBuffer staging{};
    VmaAllocation staging_memory{};
    uint32_t* mapped{};
    lsfg::Backend backend;

    bool owns_device=true;

    explicit Fixture(VkExtent2D size) : extent(size) {}
    ~Fixture() {
        backend.Destroy();
        if (staging) vmaDestroyBuffer(allocator, staging, staging_memory);
        if (fence) vkDestroyFence(device, fence, nullptr);
        if (pool) vkDestroyCommandPool(device, pool, nullptr);
        if (allocator) vmaDestroyAllocator(allocator);
        if (owns_device && device) vkDestroyDevice(device, nullptr);
        if (owns_device && instance) vkDestroyInstance(instance, nullptr);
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

    bool frame(int offset) {
        for (unsigned y=0;y<extent.height;++y)
            for (unsigned x=0;x<extent.width;++x) mapped[y*extent.width+x]=pixel(x,y,offset);
        check(vmaFlushAllocation(allocator,staging_memory,0,bytes()),"flush");
        check(vkResetCommandBuffer(cmd,0),"reset command buffer");
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        check(vkBeginCommandBuffer(cmd,&begin),"begin");
        VkImage input=backend.FrameImage();
        constexpr auto transfer=VK_PIPELINE_STAGE_TRANSFER_BIT, compute=VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
        transition(input,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                   VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,0,transfer,VK_ACCESS_TRANSFER_WRITE_BIT);
        VkBufferImageCopy copy{};
        copy.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
        copy.imageExtent={extent.width,extent.height,1};
        vkCmdCopyBufferToImage(cmd,staging,input,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&copy);
        transition(input,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_IMAGE_LAYOUT_GENERAL,
                   transfer,VK_ACCESS_TRANSFER_WRITE_BIT,compute,VK_ACCESS_SHADER_READ_BIT);
        bool generated=backend.Record(cmd);
        if (generated) {
            transition(backend.OutputImage(),VK_IMAGE_LAYOUT_GENERAL,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                       compute,VK_ACCESS_SHADER_WRITE_BIT,transfer,VK_ACCESS_TRANSFER_READ_BIT);
            vkCmdCopyImageToBuffer(cmd,backend.OutputImage(),VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,staging,1,&copy);
            VkMemoryBarrier host{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
            host.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT; host.dstAccessMask=VK_ACCESS_HOST_READ_BIT;
            vkCmdPipelineBarrier(cmd,transfer,VK_PIPELINE_STAGE_HOST_BIT,0,1,&host,0,nullptr,0,nullptr);
        }
        check(vkEndCommandBuffer(cmd),"end");
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submit.commandBufferCount=1; submit.pCommandBuffers=&cmd;
        check(vkResetFences(device,1,&fence),"reset fence");
        check(vkQueueSubmit(queue,1,&submit,fence),"submit");
        if (vkWaitForFences(device,1,&fence,VK_TRUE,120000000000ULL)!=VK_SUCCESS) {
            std::fputs("GPU wait failed; terminating standalone test\n",stderr);
#ifdef UFG_NATIVE_TITLE
            ufg_lsfg_wait_for_manual_close();
#else
            std::_Exit(2);
#endif
        }
        if (generated) check(vmaInvalidateAllocation(allocator,staging_memory,0,bytes()),"invalidate");
        return generated;
    }

    void compare(int offset,int step) const {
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
        if (generated >= std::min(repeat,next)) throw std::runtime_error("output did not beat both repeated frames");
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
            if (generated) fixture.compare(offset,step);
        }
    }
    std::printf("UFG_LSFG_PASS inputs=%llu generated=%llu sessions=2\n",
                static_cast<unsigned long long>(fixture.backend.Frames()),
                static_cast<unsigned long long>(fixture.backend.Generated()));
}

#ifdef UFG_NATIVE_TITLE
extern "C" const char* ufg_lsfg_native_probe(VkInstance instance, VkPhysicalDevice physical,
                                            VkDevice device, VkQueue queue, uint32_t family) {
    constexpr auto path="/data/ufg-lsfg/Lossless.dll";
    if (FILE* f=std::fopen(path,"rb")) std::fclose(f);
    else return "DLL UNAVAILABLE";
    try {
        auto shaders=read_modules(path);
        Fixture fixture({2560,1440});
        fixture.owns_device=false;
        fixture.instance=instance;
        fixture.physical=physical;
        fixture.device=device;
        fixture.queue=queue;
        fixture.family=family;
        fixture.create_resources(shaders);
        run_sessions(fixture);
        return "PASS - 4 OUTPUTS";
    } catch (const std::exception& e) {
        std::fprintf(stderr,"UFG_LSFG_FAIL %s\n",e.what());
        return "FAIL - SEE LOG";
    }
}
#else
int main(int argc,char** argv) {
    try {
        bool full=argc==3 && std::string_view(argv[2])=="--1440p";
        if (argc!=2 && !full) throw std::runtime_error("usage: ufg_lsfg_host /path/to/Lossless.dll [--1440p]");
        auto shaders=read_modules(argv[1]);
        Fixture fixture(full ? VkExtent2D{2560,1440} : VkExtent2D{320,192});
        fixture.start(shaders);
        run_sessions(fixture);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"FAIL %s\n",e.what());
        return 1;
    }
}
#endif
