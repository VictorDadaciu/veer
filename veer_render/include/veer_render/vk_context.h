#pragma once

#include "vk_command.h"
#include "vk_sync.h"
#include "vk_queue.h"
#include "vk_ptr.h"

#include <veer_core/utils.h>

#include <vulkan/vulkan.h>

#include <vk_mem_alloc.h>

#include <array>
#include <cassert>
#include <mutex>
#include <unordered_map>

namespace ve
{
struct vk_instance : public vk_unique_ptr<VkInstance>
{
    error_code init();
    void destroy();
};

struct vk_physical_device : public vk_weak_ptr<VkPhysicalDevice>
{
    error_code init(VkPhysicalDevice);

    std::string name{};
};

struct vk_device : public vk_unique_ptr<VkDevice>
{
    error_code init();

    void wait_idle() noexcept { vkDeviceWaitIdle(this->vk); }
};

struct vk_allocator : public vk_unique_ptr<VmaAllocator>
{
    error_code init();
};

struct vk_descriptor_set_layout : public vk_unique_ptr<VkDescriptorSetLayout>
{
    error_code init(size_t=1);
};

struct vk_descriptor_pool : public vk_unique_ptr<VkDescriptorPool>
{
    error_code init(size_t=1);

    [[nodiscard]] expect<vk_weak_ptr<VkDescriptorSet>> allocate_descriptor_set(vk_weak_ptr<VkDescriptorSetLayout>);
    [[nodiscard]] expect<std::vector<vk_weak_ptr<VkDescriptorSet>>> allocate_descriptor_sets(vk_weak_ptr<VkDescriptorSetLayout>, size_t=1);
};

struct vk_frame_context
{
    VEER_DECLARE_NO_COPY_NO_MOVE(vk_frame_context);

    error_code init();
    void destroy();

    vk_command_pool pool{};
    // TODO: command buffers will need to be somewhere else, but will do for now
    vk_command_buffer shadow_pass_cb{};
    vk_command_buffer main_shadow_cb{};
    vk_command_buffer main_lit_cb{};
    vk_fence render_start_fence{};
    vk_semaphore image_acquired_semaphore{};
};

struct vk_context
{
    VEER_DECLARE_NO_COPY_NO_MOVE(vk_context);

    error_code init();
    void destroy();

    vk_physical_device& gpu() noexcept { assert(gpu_index < gpus.size()); return gpus[gpu_index]; }
    const vk_physical_device& gpu() const noexcept { assert(gpu_index < gpus.size()); return gpus[gpu_index]; }

    vk_frame_context& current_frame() noexcept { return frames[current_frame_index]; }
    const vk_frame_context& current_frame() const noexcept { return frames[current_frame_index]; }

    const vk_frame_context& prev_frame() const noexcept { return frames[1 - current_frame_index]; }
    const vk_frame_context& next_frame() const noexcept { return frames[1 - current_frame_index]; }

    [[nodiscard]] decltype(auto) allocate_cmd_buffer(bool is_primary=true) const { return current_frame().pool.allocate_cmd_buffer(is_primary); }
    [[nodiscard]] decltype(auto) allocate_cmd_buffers(uint32_t n, bool is_primary=true) const { return current_frame().pool.allocate_cmd_buffers(n, is_primary); }

    vk_instance instance{};
    std::vector<vk_physical_device> gpus{};
    vk_device device{};
    vk_queue queue{};
    vk_allocator allocator{};
    vk_descriptor_pool desc_pool{};
    vk_descriptor_set_layout texture_array_desc_set_layout{};
    vk_weak_ptr<VkDescriptorSet> texture_array_desc_set{};
    std::array<vk_frame_context, vk::frames_in_flight> frames{};
    uint8_t gpu_index{};
    uint8_t current_frame_index{};

    _VEER_SINGLETON(vk_context);

private:
    error_code select_gpu();
};
}
