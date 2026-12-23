#pragma once

#include "vk_ptr.h"

#include <veer_core/error_code.h>

#include <vulkan/vulkan.h>

#include <mutex>

namespace ve
{
struct vk_queue : public vk_weak_ptr<VkQueue>
{
    vk_queue() = default;
    vk_queue(const vk_queue&) = delete;
    vk_queue(vk_queue&&) = delete;

    vk_queue& operator=(const vk_queue&) = delete;
    vk_queue& operator=(vk_queue&&) = delete;

    error_code init();

    uint32_t family{};
    mutable std::recursive_mutex mutex;
};
}
