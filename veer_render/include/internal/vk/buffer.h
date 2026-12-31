#pragma once

#include "wrapper.h"

#include <veer_core/error_code.h>

namespace vk
{
class buffer_builder;
class buffer
{
public:
    _VEER_COMMON_WRAPPER(VkBuffer, buffer);

    size_t size() const noexcept { return m_size; }
    VkBufferUsageFlags usage() const noexcept { return m_usage; }
    VmaAllocationCreateFlags allocation_info() const noexcept { return m_usage; }
    const std::byte* address() const noexcept { return m_address; }

    ~buffer() = default;

private:
    friend buffer_builder;

    buffer(VkBuffer vk,
        VmaAllocation alloc,
        size_t size,
        VkBufferUsageFlags usage,
        VmaAllocationCreateFlags alloc_flags,
        const std::byte* address) :
    m_vk(vk, alloc),
    m_size(size),
    m_usage(usage),
    m_alloc_flags(alloc_flags),
    m_address(address) {}

    allocated_ptr<VkBuffer> m_vk;
    size_t m_size;
    VkBufferUsageFlags m_usage;
    VmaAllocationCreateFlags m_alloc_flags;
    const std::byte* m_address;
};

class buffer_builder
{
public:
    buffer_builder& set_size(size_t) noexcept;
    buffer_builder& add_usage(VkBufferUsageFlagBits) noexcept;
    buffer_builder& add_allocation_flag(VmaAllocationCreateFlagBits) noexcept;

    ve::expect<vk::buffer> build();

private:
    size_t m_size{};
    VkBufferUsageFlags m_usage{};
    VmaAllocationCreateFlags m_alloc_flags{};
};
}
