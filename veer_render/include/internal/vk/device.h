#pragma once

#include "queue.h"
#include "wrapper.h"

#include <veer_core/error_code.h>

#include <string>
#include <vector>

namespace vk
{
class physical_device;
class device_builder;
class device
{
public:
    _VEER_COMMON_WRAPPER(VkDevice, device);

    const vk::instance& instance() const noexcept;
    const vk::physical_device& physical_device() const noexcept { return m_physical_device; }
    const vk::queues& queues() const noexcept { return m_queues; }

    void wait() const noexcept;

    ~device() = default;

private:
    friend device_builder;

    device(VkDevice vk, const vk::physical_device& physical)
    : m_vk(vk), m_physical_device(physical) {}

    unique_ptr<VkDevice> m_vk;
    const vk::physical_device& m_physical_device;
    vk::queues m_queues;
};

class device_builder
{
public:
    device_builder& set_physical_device(const vk::physical_device&) noexcept;
    device_builder& add_extension(const char*);
    device_builder& add_queue(const queue_family&, float);

    ve::expect<device> build();

private:
    struct queue_create_info
    {
        std::reference_wrapper<const vk::queue_family> family;
        std::vector<float> priorities;
    };

    const vk::physical_device* m_physical_device{};
    std::vector<std::string> m_extensions;
    std::vector<queue_create_info> m_queue_cis;
};
}
