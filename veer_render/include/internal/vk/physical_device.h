#pragma once

#include "queue.h"
#include "wrapper.h"

#include <veer_core/error_code.h>

#include <memory>
#include <vector>

namespace vk
{
class instance;
class instance_builder;
class device;
class device_builder;
class physical_device
{
public:
    enum class gpu_type
    {
        discrete,
        integrated,
        cpu,
        digital,
        other
    };

    _VEER_COMMON_WRAPPER(VkPhysicalDevice, physical_device);

    const char* name() const noexcept;
    gpu_type type() const noexcept;

    const vk::instance& instance() const noexcept { return m_instance; }

    ~physical_device() = default;

private:
    friend instance_builder;
    friend device;
    friend device_builder;

    physical_device(VkPhysicalDevice vk,
        const vk::instance& inst,
        const VkPhysicalDeviceProperties2& props,
        const VkPhysicalDeviceFeatures2& features) :
    m_vk(vk),
    m_instance(inst),
    m_props(std::make_unique<VkPhysicalDeviceProperties2>(props)),
    m_features(std::make_unique<VkPhysicalDeviceFeatures2>(features)) {}

    wrapper<VkPhysicalDevice> m_vk;
    const vk::instance& m_instance;
    std::unique_ptr<VkPhysicalDeviceProperties2> m_props;
    std::unique_ptr<VkPhysicalDeviceFeatures2> m_features;
    queue_families m_families;
};

using physical_devices = std::vector<physical_device>;
}
