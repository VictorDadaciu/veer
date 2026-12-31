#pragma once

#include "wrapper.h"

#include <memory>
#include <vector>

namespace vk
{
class instance;
class instance_builder;
class physical_device;
class queue_family
{
public:
    enum class type : uint8_t
    {
        graphics,
        compute,
        transfer,
        present
    };

    queue_family(const queue_family&) = delete;
    queue_family(queue_family&&) = default;
    queue_family& operator=(const queue_family&) = delete;
    queue_family& operator=(queue_family&&) = default;

    friend bool operator==(const vk::queue_family&, const vk::queue_family&) noexcept;

    bool is(type) const noexcept;
    size_t index() const noexcept { return m_index; }
    const vk::physical_device& physical_device() const noexcept { return m_device; }

    ~queue_family() = default;

private:
    friend instance_builder;

    queue_family(const VkQueueFamilyProperties2& props, const vk::physical_device& device, size_t index)
    : m_props(std::make_unique<VkQueueFamilyProperties2>(props)), m_device(device), m_index(index) {}

    std::unique_ptr<VkQueueFamilyProperties2> m_props;
    const vk::physical_device& m_device;
    size_t m_index;
};

using queue_families = std::vector<queue_family>;

class device;
class device_builder;
class queue
{
public:
    _VEER_COMMON_WRAPPER(VkQueue, queue);

    bool is(queue_family::type family_type) const noexcept { return m_family.is(family_type); }

    const vk::instance& instance() const noexcept;
    const vk::physical_device& physical_device() const noexcept { return m_family.physical_device(); }
    const vk::queue_family& family() const noexcept { return m_family; }

    void wait() const noexcept;

    ~queue() = default;

private:
    friend device_builder;

    queue(VkQueue vk, const vk::device& dev, const vk::queue_family& family) : m_vk(vk), m_device(dev), m_family(family) {}

    wrapper<VkQueue> m_vk;
    const vk::device& m_device;
    const vk::queue_family& m_family;
};

using queues = std::vector<queue>;
}
