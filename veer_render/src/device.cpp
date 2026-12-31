#include "internal/vk/device.h"

#include "internal/vk/physical_device.h"

#include <veer_core/log.h>

namespace vk
{
const vk::instance& device::instance() const noexcept { return m_physical_device.instance(); }

void device::wait() const noexcept
{
    vkDeviceWaitIdle(m_vk);
}

device_builder& device_builder::set_physical_device(const vk::physical_device& dev) noexcept { m_physical_device = std::addressof(dev); return *this; }
device_builder& device_builder::add_extension(const char* ext) { m_extensions.push_back(ext); return *this; }
device_builder& device_builder::add_queue(const queue_family& family, float priority)
{
    priority = std::clamp(priority, 0.f, 1.f);
    for (auto& queue_ci : m_queue_cis)
    {
        if (queue_ci.family == family)
        {
            queue_ci.priorities.push_back(priority);
            return *this;
        }
    }
    m_queue_cis.push_back({
        .family = family,
        .priorities = { priority }
    });
    return *this;
}

ve::expect<vk::device> device_builder::build()
{
    assert(!m_queue_cis.empty());
    assert(m_physical_device);

    m_extensions.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);

    std::vector<VkDeviceQueueCreateInfo> queue_cis;
    queue_cis.reserve(m_queue_cis.size());
    for (const auto& queue_ci : m_queue_cis)
        queue_cis.push_back({
            .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
            .queueFamilyIndex = static_cast<uint32_t>(queue_ci.family.get().index()),
            .queueCount = static_cast<uint32_t>(queue_ci.priorities.size()),
            .pQueuePriorities = queue_ci.priorities.data()
        });

    std::vector<const char*> c_exts(m_extensions.size());
    for (size_t i = 0zu; i < c_exts.size(); ++i)
        c_exts[i] = m_extensions[i].c_str();
    VkDeviceCreateInfo device_ci{
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .pNext = m_physical_device->m_features.get(),
        .queueCreateInfoCount = static_cast<uint32_t>(queue_cis.size()),
        .pQueueCreateInfos = queue_cis.data(),
        .enabledExtensionCount = static_cast<uint32_t>(c_exts.size()),
        .ppEnabledExtensionNames = c_exts.data(),
    };

    VkDevice vk_device;
    if (LEGACY_FAILED(vkCreateDevice(*m_physical_device, &device_ci, nullptr, &vk_device)))
        return std::unexpected(ve::error(ve::error_code::initialization, "Failed to create logical device"));
    vk::device ret(vk_device, *m_physical_device);
    for (const auto& queue_ci : m_queue_cis)
    {
        for (size_t i = 0zu; i < queue_ci.priorities.size(); ++i)
        {
            VkDeviceQueueInfo2 queue_info{
                .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_INFO_2,
                .queueFamilyIndex = static_cast<uint32_t>(queue_ci.family.get().index()),
                .queueIndex = static_cast<uint32_t>(i)
            };
            VkQueue vk_queue;
            vkGetDeviceQueue2(vk_device, &queue_info, &vk_queue);
            ret.m_queues.push_back(vk::queue(vk_queue, ret, queue_ci.family.get()));
        }
    }
    return ret;
}
}
