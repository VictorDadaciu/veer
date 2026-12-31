#pragma once

#include "wrapper.h"

#include <veer_core/error_code.h>

namespace vk
{
class sampler_builder;
class sampler
{
public:
    _VEER_COMMON_WRAPPER(VkSampler, sampler);

    VkFilter min_filter() const noexcept { return m_min_filter; }
    VkFilter mag_filter() const noexcept { return m_mag_filter; }
    VkSamplerMipmapMode mipmap_mode() const noexcept { return m_mipmap_mode; }
    VkSamplerAddressMode address_mode_u() const noexcept { return m_u; }
    VkSamplerAddressMode address_mode_v() const noexcept { return m_v; }
    VkSamplerAddressMode address_mode_w() const noexcept { return m_w; }
    float anisotropy() const noexcept { return m_anisotropy; }
    VkCompareOp compare_op() const noexcept { return m_compare; }
    float min_lod() const noexcept { return m_min_lod; }
    float max_lod() const noexcept { return m_max_lod; }
    VkBorderColor border_color() const noexcept { return m_border_color; }

    ~sampler() = default;

private:
    friend sampler_builder;

    sampler(VkSampler vk,
        VkFilter min_f,
        VkFilter mag_f,
        VkSamplerMipmapMode mip_mode,
        VkSamplerAddressMode u,
        VkSamplerAddressMode v,
        VkSamplerAddressMode w,
        float anisotropy,
        VkCompareOp compare,
        float min_l,
        float max_l,
        VkBorderColor border_color) :
    m_vk(vk),
    m_min_filter(min_f),
    m_mag_filter(mag_f),
    m_mipmap_mode(mip_mode),
    m_u(u),
    m_v(v),
    m_w(w),
    m_anisotropy(anisotropy),
    m_compare(compare),
    m_min_lod(min_l),
    m_max_lod(max_l),
    m_border_color(border_color) {}

    unique_ptr<VkSampler> m_vk;
    VkFilter m_min_filter;
    VkFilter m_mag_filter;
    VkSamplerMipmapMode m_mipmap_mode;
    VkSamplerAddressMode m_u;
    VkSamplerAddressMode m_v;
    VkSamplerAddressMode m_w;
    float m_anisotropy;
    VkCompareOp m_compare;
    float m_min_lod;
    float m_max_lod;
    VkBorderColor m_border_color;
};

class sampler_builder
{
public:
    sampler_builder& set_min_filter(VkFilter) noexcept;
    sampler_builder& set_mag_filter(VkFilter) noexcept;
    sampler_builder& set_mipmap_mode(VkSamplerMipmapMode) noexcept;
    sampler_builder& set_address_mode_u(VkSamplerAddressMode) noexcept;
    sampler_builder& set_address_mode_v(VkSamplerAddressMode) noexcept;
    sampler_builder& set_address_mode_w(VkSamplerAddressMode) noexcept;
    sampler_builder& set_anisotropy(float) noexcept;
    sampler_builder& set_compare_op(VkCompareOp) noexcept;
    sampler_builder& set_min_lod(float) noexcept;
    sampler_builder& set_max_lod(float) noexcept;
    sampler_builder& set_border_color(VkBorderColor) noexcept;

    ve::expect<vk::sampler> build();

private:
    VkFilter m_min_filter{};
    VkFilter m_mag_filter{};
    VkSamplerMipmapMode m_mipmap_mode{};
    VkSamplerAddressMode m_u{};
    VkSamplerAddressMode m_v{};
    VkSamplerAddressMode m_w{};
    float m_anisotropy{};
    VkCompareOp m_compare{};
    float m_min_lod{};
    float m_max_lod{};
    VkBorderColor m_border_color{};
};
}
