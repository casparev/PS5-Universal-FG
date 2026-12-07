/* Standalone Vulkan diagnostic. No game capture, hooks, patches or LSFG. */
#include "probe.h"
#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>

#define CHECK(expr) do { VkResult r_ = (expr); if (r_ != VK_SUCCESS) { \
    fprintf(stderr, "%s failed: %d\n", #expr, (int)r_); goto cleanup; } } while (0)

int main(void) {
    const uint32_t width = 1920, height = 1080;
    const uint64_t limit = UINT64_C(128) * 1024 * 1024;
    uint64_t total = 0, ticks[2] = {0};
    double elapsed = 0;
    int rc = 2;
    VkInstance instance = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkPhysicalDevice physical = VK_NULL_HANDLE, *devices = NULL;
    VkQueue queue = VK_NULL_HANDLE;
    VkQueueFamilyProperties *families = NULL;
    VkPhysicalDeviceProperties props;
    VkPhysicalDeviceMemoryProperties memprops;
    VkImage images[UFG_IMAGE_COUNT] = {0};
    VkDeviceMemory memory[UFG_IMAGE_COUNT] = {0};
    VkQueryPool queries = VK_NULL_HANDLE;
    VkCommandPool pool = VK_NULL_HANDLE;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    uint32_t count = 0, family = 0, bits = 0;
    VkApplicationInfo app = {.sType=VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName="UFG standalone probe", .apiVersion=VK_API_VERSION_1_0};
    VkInstanceCreateInfo ici = {.sType=VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo=&app};
    CHECK(vkCreateInstance(&ici, NULL, &instance));
    CHECK(vkEnumeratePhysicalDevices(instance, &count, NULL));
    if (!count || !(devices=calloc(count,sizeof(*devices)))) goto cleanup;
    CHECK(vkEnumeratePhysicalDevices(instance, &count, devices));
    for (uint32_t i=0; i<count && !physical; ++i) {
        uint32_t n=0;
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &n, NULL);
        if (!n) continue;
        families=calloc(n,sizeof(*families));
        if (!families) goto cleanup;
        vkGetPhysicalDeviceQueueFamilyProperties(devices[i], &n, families);
        for (uint32_t j=0; j<n; ++j) {
            if (families[j].queueCount && families[j].timestampValidBits &&
                (families[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) {
                physical=devices[i]; family=j; bits=families[j].timestampValidBits;
                break;
            }
        }
        free(families); families=NULL;
    }
    if (!physical) { fputs("No graphics queue with timestamps\n",stderr); goto cleanup; }
    vkGetPhysicalDeviceProperties(physical,&props);
    vkGetPhysicalDeviceMemoryProperties(physical,&memprops);
    float priority=1.0f;
    VkDeviceQueueCreateInfo qci={.sType=VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex=family,.queueCount=1,.pQueuePriorities=&priority};
    VkDeviceCreateInfo dci={.sType=VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .queueCreateInfoCount=1,.pQueueCreateInfos=&qci};
    CHECK(vkCreateDevice(physical,&dci,NULL,&device));
    vkGetDeviceQueue(device,family,0,&queue);
    VkImageCreateInfo image={.sType=VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType=VK_IMAGE_TYPE_2D,.format=VK_FORMAT_R8G8B8A8_UNORM,
        .extent={width,height,1},.mipLevels=1,.arrayLayers=1,
        .samples=VK_SAMPLE_COUNT_1_BIT,.tiling=VK_IMAGE_TILING_OPTIMAL,
        .usage=VK_IMAGE_USAGE_TRANSFER_DST_BIT|VK_IMAGE_USAGE_STORAGE_BIT,
        .sharingMode=VK_SHARING_MODE_EXCLUSIVE,.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED};
    for (unsigned i=0;i<UFG_IMAGE_COUNT;++i) {
        CHECK(vkCreateImage(device,&image,NULL,&images[i]));
        VkMemoryRequirements req;
        vkGetImageMemoryRequirements(device,images[i],&req);
        if (!ufg_budget_add(&total,req.size,limit)) {
            fputs("Image allocation budget exceeded\n",stderr); goto cleanup;
        }
        uint32_t type=UINT32_MAX;
        for (uint32_t j=0;j<memprops.memoryTypeCount;++j) {
            if ((req.memoryTypeBits & (UINT32_C(1)<<j)) &&
                (memprops.memoryTypes[j].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)) {
                type=j; break;
            }
        }
        if (type==UINT32_MAX) { fputs("No suitable local memory type\n",stderr); goto cleanup; }
        VkMemoryAllocateInfo ai={.sType=VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
            .allocationSize=req.size,.memoryTypeIndex=type};
        CHECK(vkAllocateMemory(device,&ai,NULL,&memory[i]));
        CHECK(vkBindImageMemory(device,images[i],memory[i],0));
    }
    VkQueryPoolCreateInfo qi={.sType=VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,
        .queryType=VK_QUERY_TYPE_TIMESTAMP,.queryCount=2};
    CHECK(vkCreateQueryPool(device,&qi,NULL,&queries));
    VkCommandPoolCreateInfo pi={.sType=VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .queueFamilyIndex=family};
    CHECK(vkCreateCommandPool(device,&pi,NULL,&pool));
    VkCommandBufferAllocateInfo ci={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool=pool,.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY,.commandBufferCount=1};
    CHECK(vkAllocateCommandBuffers(device,&ci,&cmd));
    VkCommandBufferBeginInfo bi={.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
    CHECK(vkBeginCommandBuffer(cmd,&bi));
    vkCmdResetQueryPool(cmd,queries,0,2);
    vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,queries,0);
    VkImageSubresourceRange range={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
    VkClearColorValue color={.float32={0.2f,0.3f,0.4f,1.0f}};
    for (unsigned i=0;i<UFG_IMAGE_COUNT;++i) {
        VkImageMemoryBarrier barrier={.sType=VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
            .oldLayout=VK_IMAGE_LAYOUT_UNDEFINED,.newLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            .srcQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,
            .dstAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT,.image=images[i],.subresourceRange=range};
        vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,
            0,0,NULL,0,NULL,1,&barrier);
        vkCmdClearColorImage(cmd,images[i],VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,&color,1,&range);
    }
    vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,queries,1);
    CHECK(vkEndCommandBuffer(cmd));
    VkSubmitInfo si={.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO,.commandBufferCount=1,.pCommandBuffers=&cmd};
    CHECK(vkQueueSubmit(queue,1,&si,VK_NULL_HANDLE));
    CHECK(vkQueueWaitIdle(queue));
    CHECK(vkGetQueryPoolResults(device,queries,0,2,sizeof(ticks),ticks,sizeof(uint64_t),
        VK_QUERY_RESULT_64_BIT|VK_QUERY_RESULT_WAIT_BIT));
    if (!ufg_timestamp_ms(ticks[0],ticks[1],bits,props.limits.timestampPeriod,&elapsed))
        goto cleanup;
    printf("device=%s size=%ux%u allocation_bytes=%" PRIu64 " clear_ms=%.6f\n",
        props.deviceName,width,height,total,elapsed);
    puts("Standalone clear only; LSFG, capture, presentation and hardware compatibility unverified.");
    rc=0;
cleanup:
    free(families); free(devices);
    if (device) {
        (void)vkDeviceWaitIdle(device);
        if (pool) vkDestroyCommandPool(device,pool,NULL);
        if (queries) vkDestroyQueryPool(device,queries,NULL);
        for (unsigned i=0;i<UFG_IMAGE_COUNT;++i) {
            if (images[i]) vkDestroyImage(device,images[i],NULL);
            if (memory[i]) vkFreeMemory(device,memory[i],NULL);
        }
        vkDestroyDevice(device,NULL);
    }
    if (instance) vkDestroyInstance(instance,NULL);
    return rc;
}
