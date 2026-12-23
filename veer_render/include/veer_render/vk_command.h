#pragma once

#include "mesh.h"
#include "texture.h"
#include "vk_pipeline.h"
#include "vk_sync.h"
#include "vk_ptr.h"
#include "vk_queue.h"

#include <veer_core/error_code.h>
#include <veer_core/utils.h>

#include <vulkan/vulkan.h>

#include <type_traits>
#include <vector>

namespace ve
{
struct vk_command_buffer : public vk_weak_ptr<VkCommandBuffer>
{
    error_code reset();

    error_code begin(bool=true);

    error_code submit(const vk_queue&, vk_weak_ptr<VkFence> = nullptr);
    error_code submit(const vk_queue&, const VkSubmitInfo2&, vk_weak_ptr<VkFence> = nullptr);
    error_code present(const vk_queue&, const VkPresentInfoKHR&);

    void copy_buffer(const vk_buffer&, const vk_buffer&, size_t);
    void copy_buffer(const vk_buffer& source, const vk_buffer& target) { copy_buffer(source, target, target.size); }

    void pipeline_barrier(const VkDependencyInfo&);
    void copy_buffer_to_image(const VkCopyBufferToImageInfo2&);

    void begin_render(const VkRenderingInfo&);
    void set_viewport_and_scissor(const VkViewport&, const VkRect2D&);

    void bind_pipeline(const vk_pipeline&);

    error_code push_constants(const vk_weak_ptr<VkPipelineLayout>, VkShaderStageFlags, const void*, size_t, size_t=0zu);

    template<typename data_t>
        requires (!std::is_same_v<data_t, void>)
    void push_constants(const vk_weak_ptr<VkPipelineLayout> layout, VkShaderStageFlags stages, const data_t* data, size_t offset=0zu)
    {
        push_constants(layout, stages, data, sizeof(data_t), offset);
    }

    void bind_mesh(const mesh&);
    void draw_mesh(const mesh&, size_t=0zu);

    void end_render();

    error_code end();

    using parent_type = vk_weak_ptr<VkCommandBuffer>;
    using parent_type::parent_type;
    using parent_type::operator=;
};

struct vk_command_pool : public vk_unique_ptr<VkCommandPool>
{
    error_code init(VkCommandPoolCreateFlags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT);

    [[nodiscard]]
    expect<vk_weak_ptr<VkCommandBuffer>> allocate_cmd_buffer(bool is_primary=true) const;
    [[nodiscard]]
    expect<std::vector<vk_weak_ptr<VkCommandBuffer>>> allocate_cmd_buffers(uint32_t, bool is_primary=true) const;
};
}
