#include "internal/vk/buffer.h"

#include "internal/vk/context.h"

#include <veer_core/log.h>

namespace vk
{
buffer_builder& buffer_builder::set_size(size_t s) noexcept
{
    m_size = s;
    return *this;
}

buffer_builder& buffer_builder::add_usage(VkBufferUsageFlagBits u) noexcept
{
    m_usage |= u;
    return *this;
}

buffer_builder& buffer_builder::add_allocation_flag(VmaAllocationCreateFlagBits f) noexcept
{
    m_alloc_flags |= f;
    return *this;
}

ve::expect<vk::buffer> buffer_builder::build()
{
    assert(m_size);
    assert(m_usage);
    VkBufferCreateInfo buffer_ci{
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = m_size,
        .usage = m_usage,
    };
    VmaAllocationCreateInfo alloc_ci{
        .flags = m_alloc_flags,
        .usage = VMA_MEMORY_USAGE_AUTO
    };
    VkBuffer vk;
    VmaAllocation alloc;
    VmaAllocationInfo info{};
    if (LEGACY_FAILED(vmaCreateBuffer(vk::context::get().allocator(), &buffer_ci, &alloc_ci, &vk, &alloc, &info)))
        return std::unexpected(ve::error(ve::error_code::allocation, "Failed to allocate staging buffer"));
    std::byte* address{};
    if (m_alloc_flags & VMA_ALLOCATION_CREATE_MAPPED_BIT)
        address = reinterpret_cast<std::byte*>(info.pMappedData);
    return vk::buffer(vk, alloc, m_size, m_usage, m_alloc_flags, address);
}
}
