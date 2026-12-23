#pragma once

#include "vk_ptr.h"

#include <vulkan/vulkan.h>

#include <vector>

namespace ve
{
struct image_metadata
{
    size_t width{};
    size_t height{};
    size_t size{};
    VkFormat format{};
    std::vector<size_t> mip_offsets = { 0zu };

    uint8_t mip_levels() const noexcept { return static_cast<uint8_t>(mip_offsets.size()); }
};

struct vk_image : public vk_allocated_ptr<VkImage>
{
    using vk_allocated_ptr<VkImage>::destroy;

    image_metadata metadata{};
};

struct vk_viewed_image : public vk_image
{
    void destroy()
    {
        view.destroy();
        vk_image::destroy();
    }

    vk_unique_ptr<VkImageView> view{};
};

struct vk_sampled_image : public vk_viewed_image
{
    void destroy()
    {
        sampler.destroy();
        vk_viewed_image::destroy();
    }

    vk_unique_ptr<VkSampler> sampler{};
};
}
