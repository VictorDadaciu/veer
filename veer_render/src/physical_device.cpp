#include "internal/vk/physical_device.h"

#include <cassert>

namespace vk
{
const char* physical_device::name() const noexcept { return m_props->properties.deviceName; }

physical_device::gpu_type physical_device::type() const noexcept
{
    switch (m_props->properties.deviceType)
    {
        case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:      return gpu_type::discrete;
        case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:    return gpu_type::integrated;
        case VK_PHYSICAL_DEVICE_TYPE_CPU:               return gpu_type::cpu;
        case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:       return gpu_type::digital;
        default:                                        return gpu_type::other;
    }
    assert(false);
    return gpu_type::other;
}
}
