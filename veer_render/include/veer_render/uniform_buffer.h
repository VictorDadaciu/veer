#pragma once

#include "vk_buffer.h"
#include "vk_context.h"

#include <veer_core/error_code.h>
#include <veer_core/log.h>

#include <vulkan/vulkan.h>

#include <vk_mem_alloc.h>

#include <cassert>
#include <type_traits>

namespace ve
{
template<typename T>
concept Trivial =
    std::is_trivially_default_constructible_v<T> &&
    std::is_trivially_copy_constructible_v<T> &&
    std::is_trivially_move_constructible_v<T> &&
    std::is_trivially_destructible_v<T>;

template<Trivial T>
struct uniform_buffer : public persistently_mapped_buffer
{
    error_code init(size_t capacity=1024)
    {
        m_capacity = capacity;

        m_data = std::move(std::make_unique<T[]>(m_capacity));
        size = sizeof(T) * m_capacity;
        VkBufferCreateInfo buffer_create_info{
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .size = size,
            .usage = VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT
        };
        VmaAllocationCreateInfo buffer_alloc_create_info{
            .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
                VMA_ALLOCATION_CREATE_HOST_ACCESS_ALLOW_TRANSFER_INSTEAD_BIT |
                VMA_ALLOCATION_CREATE_MAPPED_BIT,
            .usage = VMA_MEMORY_USAGE_AUTO
        };
        VmaAllocationInfo alloc_info{};
        if (LEGACY_FAILED(vmaCreateBuffer(vk_context::get().allocator, &buffer_create_info, &buffer_alloc_create_info, &vk, alloc.write(), &alloc_info)))
            return error(error_code::allocation, "Failed to allocate uniform buffer");
        mapped = reinterpret_cast<std::byte*>(alloc_info.pMappedData);

        VkBufferDeviceAddressInfo ubo_bda_info{
            .sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
            .buffer = *this
        };
        m_address = vkGetBufferDeviceAddress(vk_context::get().device, &ubo_bda_info);
        return error_code::success;
    }

    size_t count() const noexcept { return m_count; }
    size_t capacity() const noexcept { return m_capacity; }

    void clear() noexcept
    {
        m_count = 0zu;
    }

    void commit()
    {
        memcpy(mapped, m_data.get(), m_count * sizeof(T));
    }

    [[nodiscard]]
    VkDeviceAddress push_back(const T& value)
    {
        assert(m_count < m_capacity);
        m_data[m_count] = value;
        return m_address + m_count++ * sizeof(T);
    }

    void destroy()
    {
        clear();
        m_capacity = 0zu;
        persistently_mapped_buffer::destroy();
    }

    VkDeviceAddress address() const noexcept { return m_address; }

private:
    std::unique_ptr<T[]> m_data{};
    VkDeviceAddress m_address{};
    size_t m_count{};
    size_t m_capacity{};
};
}
