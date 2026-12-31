#include "internal/vk/image.h"

#include "internal/vk/context.h"

#include <veer_core/log.h>

#include <spiel/utils.h>

namespace vk
{
image_builder& image_builder::add_usage(VkImageUsageFlagBits u) noexcept
{
    m_usages |= u;
    return *this;
}

image_builder& image_builder::set_width(uint32_t w) noexcept
{
    m_extents.width = w;
    return *this;
}

image_builder& image_builder::set_height(uint32_t h) noexcept
{
    m_extents.width = h;
    return *this;
}

image_builder& image_builder::set_extents(const VkExtent3D& e) noexcept
{
    m_extents = e;
    return *this;
}

image_builder& image_builder::set_mip_levels(uint8_t ml) noexcept
{
    m_mip_levels = ml;
    return *this;
}

image_builder& image_builder::set_array_layers(uint8_t al) noexcept
{
    m_array_layers = al;
    return *this;
}

image_builder& image_builder::set_samples(VkSampleCountFlagBits s) noexcept
{
    m_samples = s;
    return *this;
}

image_builder& image_builder::set_type(VkImageType t) noexcept
{
    m_type = t;
    return *this;
}

image_builder& image_builder::set_tiling(VkImageTiling t) noexcept
{
    m_tiling = t;
    return *this;
}

image_builder& image_builder::set_initial_layout(VkImageLayout l) noexcept
{
    m_initial_layout = l;
    return *this;
}

image_builder& image_builder::set_format(VkFormat f) noexcept
{
    m_format = f;
    return *this;
}

ve::expect<vk::image> image_builder::build()
{
    assert(m_format);
    assert(m_samples);
    assert(m_usages);

    VkImageCreateInfo image_ci{
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = m_type,
        .format = m_format,
        .extent = m_extents,
        .mipLevels = m_mip_levels,
        .arrayLayers = m_array_layers,
        .samples = m_samples,
        .tiling = m_tiling,
        .usage = m_usages,
        .initialLayout = m_initial_layout
    };
    VmaAllocationCreateInfo alloc_ci{
        .usage = VMA_MEMORY_USAGE_AUTO
    };

    VkImage vk;
    VmaAllocation alloc;
    if (LEGACY_FAILED(vmaCreateImage(vk::context::get().allocator(), &image_ci, &alloc_ci, &vk, &alloc, nullptr)))
        return std::unexpected(ve::error(ve::error_code::allocation, "Failed to allocate image"));
    return vk::image(vk, alloc, m_extents, m_usages, m_initial_layout, m_type, m_format, m_mip_levels);
}

image_view_builder& image_view_builder::set_image(const vk::image& i) noexcept
{
    m_image = std::addressof(i);
    return *this;
}

image_view_builder& image_view_builder::set_type(VkImageViewType t) noexcept
{
    m_type = t;
    return *this;
}

image_view_builder& image_view_builder::set_format(VkFormat f) noexcept
{
    m_format = f;
    return *this;
}

image_view_builder& image_view_builder::add_aspect(VkImageAspectFlags af) noexcept
{
    m_aspects |= af;
    return *this;
}

image_view_builder& image_view_builder::set_mip_levels(uint8_t ml) noexcept
{
    m_mip_levels = ml;
    return *this;
}

image_view_builder& image_view_builder::set_layers(uint8_t l) noexcept
{
    m_layers = l;
    return *this;
}

ve::expect<vk::image_view> image_view_builder::build()
{
    assert(m_image && *m_image);
    assert(m_aspects);
    VkImageViewCreateInfo view_ci{
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = *m_image,
        .viewType = m_type,
        .format = m_format ? m_format : m_image->format(),
        .subresourceRange = {
            .aspectMask = m_aspects,
            .levelCount = m_mip_levels,
            .layerCount = m_layers
        }
    };

    VkImageView vk;
    if (LEGACY_FAILED(vkCreateImageView(vk::context::get().device(), &view_ci, nullptr, &vk)))
        return std::unexpected(ve::error(ve::error_code::initialization, "Failed to iniitalize texture's image view"));
    return vk::image_view(vk, *m_image, m_type, m_format, m_aspects, m_mip_levels);
}
}
