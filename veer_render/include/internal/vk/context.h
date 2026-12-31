#pragma once

#include "allocator.h"
#include "instance.h"
#include "device.h"

#include <veer_core/error_code.h>

#include <memory>

namespace vk
{
class context
{
public:
    context(const context&) = delete;
    context(context&&) = default;
    context& operator=(const context&) = delete;
    context& operator=(context&&) = default;

    inline static context& get() noexcept
    {
        static context s_instance;
        return s_instance;
    }

    const vk::instance& instance() const noexcept { return *m_instance; }
    ve::error_code set(vk::instance&&);

    const vk::device& device() const noexcept { return *m_device; }
    ve::error_code set(vk::device&&);

    const vk::allocator& allocator() const noexcept { return *m_allocator; }

    void destroy();

    ~context() { destroy(); };

private:
    context() = default;

    void destroy_after_instance();
    void destroy_after_device();

    ve::error_code create_allocator();

    std::unique_ptr<vk::instance>   m_instance{};
    std::unique_ptr<vk::device>     m_device{};
    std::unique_ptr<vk::allocator>  m_allocator{};
};
}
