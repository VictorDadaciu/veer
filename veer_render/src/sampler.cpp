#include "internal/vk/sampler.h"

#include "internal/vk/context.h"

#include <veer_core/log.h>

namespace vk
{
sampler_builder& sampler_builder::set_min_filter(VkFilter f) noexcept
{
    m_min_filter = f;
    return *this;
}

sampler_builder& sampler_builder::set_mag_filter(VkFilter f) noexcept
{
    m_mag_filter = f;
    return *this;
}

sampler_builder& sampler_builder::set_mipmap_mode(VkSamplerMipmapMode m) noexcept
{
    m_mipmap_mode = m;
    return *this;
}

sampler_builder& sampler_builder::set_address_mode_u(VkSamplerAddressMode u) noexcept
{
    m_u = u;
    return *this;
}

sampler_builder& sampler_builder::set_address_mode_v(VkSamplerAddressMode v) noexcept
{
    m_v = v;
    return *this;
}

sampler_builder& sampler_builder::set_address_mode_w(VkSamplerAddressMode w) noexcept
{
    m_w = w;
    return *this;
}

sampler_builder& sampler_builder::set_anisotropy(float a) noexcept
{
    m_anisotropy = a;
    return *this;
}

sampler_builder& sampler_builder::set_compare_op(VkCompareOp co) noexcept
{
    m_compare = co;
    return *this;
}

sampler_builder& sampler_builder::set_min_lod(float l) noexcept
{
    m_min_lod = l;
    return *this;
}

sampler_builder& sampler_builder::set_max_lod(float l) noexcept
{
    m_max_lod = l;
    return *this;
}

sampler_builder& sampler_builder::set_border_color(VkBorderColor bc) noexcept
{
    m_border_color = bc;
    return *this;
}

ve::expect<vk::sampler> sampler_builder::build()
{
    VkSamplerCreateInfo sampler_ci{
        .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter = m_mag_filter,
        .minFilter = m_min_filter,
        .mipmapMode = m_mipmap_mode,
        .addressModeU = m_u,
        .addressModeV = m_v,
        .addressModeW = m_w,
        .anisotropyEnable = m_anisotropy > 0.f,
        .maxAnisotropy = m_anisotropy,
        .compareEnable = m_compare > 0,
        .compareOp = m_compare,
        .minLod = m_min_lod,
        .maxLod = m_max_lod,
        .borderColor = m_border_color,
    };
    VkSampler vk;
    if (LEGACY_FAILED(vkCreateSampler(vk::context::get().device(), &sampler_ci, nullptr, &vk)))
        return std::unexpected(ve::error(ve::error_code::initialization, "Failed to create texture sampler"));
    return vk::sampler(vk, m_min_filter, m_mag_filter, m_mipmap_mode, m_u, m_v, m_w, m_anisotropy, m_compare, m_min_lod, m_max_lod, m_border_color);
}
}
