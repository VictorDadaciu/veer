#pragma once

#include "wrapper.h"

#include <veer_core/error_code.h>

#include <vector>

namespace vk
{
class image_builder;
class image
{
public:
    _VEER_COMMON_WRAPPER(VkImage, image);

    uint32_t width() const noexcept { return m_extents.width; }
    uint32_t height() const noexcept { return m_extents.height; }
    uint32_t depth() const noexcept { return m_extents.depth; }
    const VkExtent3D& extents() const noexcept { return m_extents; }
    VkImageLayout layout() const noexcept { return m_layout; }
    VkImageType type() const noexcept { return m_type; }
    VkFormat format() const noexcept { return m_format; }
    uint8_t mip_levels() const noexcept { return m_mip_levels; }

    ~image() = default;

private:
    friend image_builder;

    image(VkImage vk,
        VmaAllocation alloc,
        const VkExtent3D& extents,
        VkFlags usage,
        VkImageLayout layout,
        VkImageType type,
        VkFormat format,
        uint8_t mips) :
    m_vk(vk, alloc),
    m_extents(extents),
    m_usages(usage),
    m_layout(layout),
    m_type(type),
    m_format(format),
    m_mip_levels(mips)
    {}

    vk::allocated_ptr<VkImage> m_vk;
    VkExtent3D m_extents{};
    VkFlags m_usages{};
    VkImageLayout m_layout{};
    VkImageType m_type{};
    VkFormat m_format{};
    uint8_t m_mip_levels{};

};

class image_view_builder;
class image_view
{
public:
    _VEER_COMMON_WRAPPER(VkImageView, image_view);

    const vk::image& image() const noexcept { return m_image; }
    VkImageViewType type() const noexcept { return m_type; }
    VkFormat format() const noexcept { return m_format; }
    VkImageAspectFlags aspects() const noexcept { return m_aspects; }
    uint8_t mip_levels() const noexcept { return m_mip_levels; }

    ~image_view() = default;

private:
    friend image_view_builder;

    image_view(VkImageView vk,
        const vk::image& image,
        VkImageViewType type,
        VkFormat format,
        VkImageAspectFlags aspects,
        uint8_t mips) :
    m_vk(vk),
    m_image(image),
    m_type(type),
    m_format(format),
    m_aspects(aspects),
    m_mip_levels(mips)
    {}

    unique_ptr<VkImageView> m_vk;
    const vk::image& m_image;
    VkImageViewType m_type;
    VkFormat m_format;
    VkImageAspectFlags m_aspects;
    uint8_t m_mip_levels;
};

class image_builder
{
public:
    image_builder& add_usage(VkImageUsageFlagBits) noexcept;
    image_builder& set_width(uint32_t) noexcept;
    image_builder& set_height(uint32_t) noexcept;
    image_builder& set_extents(const VkExtent3D&) noexcept;
    image_builder& set_mip_levels(uint8_t) noexcept;
    image_builder& set_array_layers(uint8_t) noexcept;
    image_builder& set_samples(VkSampleCountFlagBits) noexcept;
    image_builder& set_tiling(VkImageTiling) noexcept;
    image_builder& set_initial_layout(VkImageLayout) noexcept;
    image_builder& set_type(VkImageType) noexcept;
    image_builder& set_format(VkFormat) noexcept;

    ve::expect<vk::image> build();

private:
    VkExtent3D m_extents{ 0, 0, 1 };
    VkFlags m_usages{};
    VkSampleCountFlagBits m_samples{VK_SAMPLE_COUNT_1_BIT};
    VkImageTiling m_tiling{};
    VkImageLayout m_initial_layout{};
    VkImageType m_type{VK_IMAGE_TYPE_2D};
    VkFormat m_format{};
    uint8_t m_mip_levels{};
    uint8_t m_array_layers{1u};
};

class image_view_builder
{
public:
    image_view_builder& set_image(const vk::image&) noexcept;
    image_view_builder& set_type(VkImageViewType) noexcept;
    image_view_builder& set_format(VkFormat) noexcept;
    image_view_builder& add_aspect(VkImageAspectFlags) noexcept;
    image_view_builder& set_mip_levels(uint8_t) noexcept;
    image_view_builder& set_layers(uint8_t) noexcept;

    ve::expect<vk::image_view> build();

private:
    const vk::image* m_image{};
    VkImageViewType m_type{VK_IMAGE_VIEW_TYPE_2D};
    VkFormat m_format{};
    VkImageAspectFlags m_aspects{};
    uint8_t m_mip_levels{};
    uint8_t m_layers{1};
};
}
