#include "internal/vk/queue.h"

#include "internal/vk/instance.h"
#include "internal/vk/physical_device.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

namespace vk
{
bool queue_family::is(type family_type) const noexcept
{
    switch (family_type)
    {
        case type::graphics:    return m_props->queueFamilyProperties.queueFlags & VK_QUEUE_GRAPHICS_BIT;
        case type::compute:     return m_props->queueFamilyProperties.queueFlags & VK_QUEUE_COMPUTE_BIT;
        case type::transfer:    return m_props->queueFamilyProperties.queueFlags & VK_QUEUE_TRANSFER_BIT;
        case type::present:     return SDL_Vulkan_GetPresentationSupport(m_device.instance(), m_device, m_index) == 0;
        default: assert(false);
    }
    assert(false);
    return false;
}

bool operator==(const vk::queue_family& a, const vk::queue_family& b) noexcept { return a.m_device == b.m_device && a.m_index == b.m_index; }

const vk::instance& queue::instance() const noexcept { return m_family.physical_device().instance(); }

void queue::wait() const noexcept
{
    vkQueueWaitIdle(m_vk);
}
}
