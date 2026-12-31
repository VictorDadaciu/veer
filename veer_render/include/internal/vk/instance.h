#pragma once

#include "physical_device.h"
#include "wrapper.h"

#include <veer_core/error_code.h>

#include <string>

namespace vk
{
class instance_builder;
class instance
{
public:
    _VEER_COMMON_WRAPPER(VkInstance, instance);

    bool is_debugging() const noexcept { return m_debugging; }

    physical_devices& devices() noexcept { return m_devices; }
    const physical_devices& devices() const noexcept { return m_devices; }

    ~instance();

private:
    friend instance_builder;

    instance(VkInstance inst) : m_vk(inst) {}

    unique_ptr<VkInstance> m_vk;
    bool m_debugging;
    physical_devices m_devices;
};

class instance_builder
{
public:
    instance_builder& set_name(const char*);
    instance_builder& enable_debugging(bool) noexcept;

    ve::expect<instance> build();

private:
    std::string m_name{};
    bool m_debugging{};
};
}
