#include "shadow_map.h"

#include "vk_context.h"

#include <veer_core/log.h>

namespace ve
{
error_code shadow_map::init()
{
    VkImageCreateInfo depth_image_ci{
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = VK_FORMAT_D32_SFLOAT_S8_UINT,
        .extent {
            .width = size,
            .height = size,
            .depth = 1
        },
        .mipLevels = 1,
        .arrayLayers = 1,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED
    };

    VmaAllocationCreateInfo alloc_ci{
        .flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT,
        .usage = VMA_MEMORY_USAGE_GPU_ONLY
    };
    if (LEGACY_FAILED(vmaCreateImage(vk_context::get().allocator, &depth_image_ci, &alloc_ci, &vk, alloc.write(), nullptr)))
        return error(error_code::allocation, "Failed to create shadow map image");
    
    VkImageViewCreateInfo depth_view_ci{
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = vk,
        .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format = VK_FORMAT_D32_SFLOAT_S8_UINT,
        .subresourceRange {
            .aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT,
            .levelCount = 1,
            .layerCount = 1
        }
    };
    if (LEGACY_FAILED(vkCreateImageView(vk_context::get().device, &depth_view_ci, nullptr, view.write())))
        return error(error_code::initialization, "Failed to create shadow map image view");

    VkSamplerCreateInfo sampler_ci{
        .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
        .borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE,
    };
    if (LEGACY_FAILED(vkCreateSampler(vk_context::get().device, &sampler_ci, nullptr, sampler.write())))
        return error(error_code::initialization, "Failed to create texture sampler");

    VkDescriptorImageInfo desc_image_info{
        .sampler = sampler,
        .imageView = view,
        .imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL
    };
    VkWriteDescriptorSet write_desc_set{
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet = vk_context::get().texture_array_desc_set,
        .dstBinding = 0,
        .dstArrayElement = descriptor_index,
        .descriptorCount = 1,
        .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 
        .pImageInfo = &desc_image_info
    };
    vkUpdateDescriptorSets(vk_context::get().device, 1, &write_desc_set, 0, nullptr);
    return error_code::success;
}

void shadow_map::destroy()
{
    sampler.destroy();
    view.destroy();
    vk_allocated_ptr<VkImage>::destroy();
}
}
