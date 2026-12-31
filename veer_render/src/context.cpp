#include "internal/vk/context.h"

#include <veer_core/log.h>

namespace vk
{
ve::error_code context::set(vk::instance&& inst)
{
    destroy_after_instance();
    m_instance = std::make_unique<vk::instance>(std::move(inst));
    return ve::error_code::success;
}

ve::error_code context::set(vk::device&& dev)
{
    assert(dev.instance() == *m_instance);
    destroy_after_device();
    m_device = std::make_unique<vk::device>(std::move(dev));

    SAFE_CALL(create_allocator());
    return ve::error_code::success;
}

void context::destroy()
{
    destroy_after_instance();
    m_instance.reset();
}

void context::destroy_after_instance()
{
    destroy_after_device();
    m_device.reset();
}

void context::destroy_after_device()
{
    if (m_device && *m_device)
        m_device->wait();
    m_allocator.reset();
}

ve::error_code context::create_allocator()
{
    VmaVulkanFunctions vk_funcs{
        .vkGetInstanceProcAddr = vkGetInstanceProcAddr,
        .vkGetDeviceProcAddr = vkGetDeviceProcAddr,
        .vkCreateImage = vkCreateImage,
    };
    VmaAllocatorCreateInfo allocator_ci{
        .flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT, 
        .physicalDevice = m_device->physical_device(),
        .device = *m_device,
        .pVulkanFunctions = &vk_funcs,
        .instance = *m_instance
    };

    VmaAllocator vma_allocator;
    if (LEGACY_FAILED(vmaCreateAllocator(&allocator_ci, &vma_allocator)))
        return ve::error(ve::error_code::initialization, "Failed to initialize VMA allocator");
    m_allocator.reset(new vk::allocator(vma_allocator));
    return ve::error_code::success;
}
}
