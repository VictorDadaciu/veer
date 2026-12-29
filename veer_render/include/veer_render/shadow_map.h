#pragma once

#include "vk_ptr.h"

#include <veer_core/error_code.h>

#include <vulkan/vulkan.h>

namespace ve
{
struct shadow_map : public vk_allocated_ptr<VkImage>
{
    static constexpr size_t descriptor_index = 1024;
    static constexpr size_t size = 2048;

    error_code init();
    void destroy();

    vk_unique_ptr<VkImageView> view{};
    vk_unique_ptr<VkSampler> sampler{};
};
}
