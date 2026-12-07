#ifndef UFG_LSFG_BLIT_H
#define UFG_LSFG_BLIT_H
/* The source is RGBA8 and the target BGRA8. Vulkan converts channel order. */
static inline void ufg_blit_generated(VkCommandBuffer cmd,VkImage source,VkImage target,
                                     uint32_t width,uint32_t height){
    VkImageBlit blit={0};
    blit.srcSubresource.aspectMask=blit.dstSubresource.aspectMask=VK_IMAGE_ASPECT_COLOR_BIT;
    blit.srcSubresource.layerCount=blit.dstSubresource.layerCount=1;
    blit.srcOffsets[1].x=blit.dstOffsets[1].x=(int32_t)width;
    blit.srcOffsets[1].y=blit.dstOffsets[1].y=(int32_t)height;
    blit.srcOffsets[1].z=blit.dstOffsets[1].z=1;
    vkCmdBlitImage(cmd,source,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                   target,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&blit,VK_FILTER_NEAREST);
}
#endif
