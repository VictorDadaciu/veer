#include "vk_command.h"

#include "vk_context.h"

#include <veer_core/log.h>

#include <assert.h>

namespace ve
{
error_code vk_command_pool::init(VkCommandPoolCreateFlags flags)
{
    VkCommandPoolCreateInfo command_pool_create_info{
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .flags = flags,
        .queueFamilyIndex = vk_context::get().queue.family
    };

    if (LEGACY_FAILED(vkCreateCommandPool(vk_context::get().device, &command_pool_create_info, nullptr, &vk)))
        return error(error_code::initialization, "Failed to initialize command pool");

    return error_code::success;
}

expect<vk_weak_ptr<VkCommandBuffer>> vk_command_pool::allocate_cmd_buffer(bool is_primary) const
{
    VkCommandBufferAllocateInfo command_buffer_allocate_info{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = vk,
        .level = is_primary ? VK_COMMAND_BUFFER_LEVEL_PRIMARY : VK_COMMAND_BUFFER_LEVEL_SECONDARY,
        .commandBufferCount = 1,
    };

    vk_weak_ptr<VkCommandBuffer> cmd_buf{};
    if (LEGACY_FAILED(vkAllocateCommandBuffers(vk_context::get().device, &command_buffer_allocate_info, cmd_buf.write())))
        return std::unexpected(error(error_code::allocation, "Failed to allocate command buffer"));

    return cmd_buf;
}

expect<std::vector<vk_weak_ptr<VkCommandBuffer>>> vk_command_pool::allocate_cmd_buffers(uint32_t n, bool is_primary) const
{
    assert(n > 0);
    VkCommandBufferAllocateInfo command_buffer_allocate_info{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = vk,
        .level = is_primary ? VK_COMMAND_BUFFER_LEVEL_PRIMARY : VK_COMMAND_BUFFER_LEVEL_SECONDARY,
        .commandBufferCount = n,
    };

    std::vector<vk_weak_ptr<VkCommandBuffer>> cmd_bufs(n);
    if (LEGACY_FAILED(vkAllocateCommandBuffers(vk_context::get().device, &command_buffer_allocate_info, cmd_bufs.data()->write())))
        return std::unexpected(error(error_code::allocation, "Failed to allocate {} command buffers", n));
    return cmd_bufs;
}

error_code vk_command_buffer::reset()
{
    if (LEGACY_FAILED(vkResetCommandBuffer(vk, 0)))
        return error(error_code::command_record, "Failed to reset command buffer");
    return error_code::success;
}

error_code vk_command_buffer::begin(bool single_submit)
{
    VkCommandBufferBeginInfo cmd_buffer_begin_info{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = single_submit ? VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT : 0u,
    };
    if (LEGACY_FAILED(vkBeginCommandBuffer(vk, &cmd_buffer_begin_info)))
        return error(error_code::command_record, "Failed to begin command buffer recording");
    return error_code::success;
}

void vk_command_buffer::begin_render(const VkRenderingInfo& info)
{
    vkCmdBeginRendering(vk, &info);
}

void vk_command_buffer::set_viewport_and_scissor(const VkViewport& vp, const VkRect2D& scissor)
{
    vkCmdSetViewport(vk, 0, 1, &vp);
    vkCmdSetScissor(vk, 0, 1, &scissor);
}

void vk_command_buffer::bind_pipeline(const vk_pipeline& pipeline)
{
    vkCmdBindPipeline(vk, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    const auto& ctx = vk_context::get();
    vkCmdBindDescriptorSets(vk, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline.layout, 0, 1, ctx.texture_array_desc_set.read(), 0, nullptr);
}

error_code vk_command_buffer::push_constants(const vk_weak_ptr<VkPipelineLayout> layout, VkShaderStageFlags stages, const void* data, size_t size, size_t offset)
{
    if (size == 0zu)
        return warn(error_code::command_record, "Must specify >0 size when pushing constant");
    vkCmdPushConstants(vk, layout, stages, offset, size, data);
    return error_code::success;
}

void vk_command_buffer::bind_mesh(const mesh& m)
{
    auto& primitive = m.primitives[0];
    std::vector<VkBuffer> buffers(primitive.vertex_attribute_views.size(), m);
    std::vector<VkDeviceSize> offsets {
        primitive.vertex_attribute_views.at(POSITION_ATTRIBUTE_NAME).byte_offset,
        primitive.vertex_attribute_views.at(NORMAL_ATTRIBUTE_NAME).byte_offset,
        primitive.vertex_attribute_views.at(TEXCOORD_0_ATTRIBUTE_NAME).byte_offset
    };
    vkCmdBindVertexBuffers(vk, 0, 3, buffers.data(), offsets.data());
    if (primitive.is_indexed())
    {
        auto& index_view = primitive.index_attribute_view;
        vkCmdBindIndexBuffer(vk, m, index_view.byte_offset, index_view.comp.index_type());
    }
}

void vk_command_buffer::draw_mesh(const mesh& m, size_t instance_id)
{
    const auto& primitive = m.primitives[0];
    if (primitive.is_indexed())
    {
        auto& index_view = primitive.index_attribute_view;
        vkCmdDrawIndexed(vk, index_view.element_count, 1, 0, 0, instance_id);
    }
    else
    {
        vkCmdDraw(vk, primitive.vertex_count, 1, 0, instance_id);
    }
}

void vk_command_buffer::end_render()
{
    vkCmdEndRendering(vk);
}

error_code vk_command_buffer::end()
{
    if (LEGACY_FAILED(vkEndCommandBuffer(vk)))
        return error(error_code::command_record, "Failed to end command buffer recording");
    return error_code::success;
}

error_code vk_command_buffer::submit(const vk_queue& queue, vk_weak_ptr<VkFence> fence)
{
    std::unique_lock<std::recursive_mutex> lock(queue.mutex);
    VkCommandBufferSubmitInfo cmd_buffer_submit_info{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
        .commandBuffer = vk
    };
    VkSubmitInfo2 submit_info{
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
        .commandBufferInfoCount = 1,
        .pCommandBufferInfos = &cmd_buffer_submit_info,
    };
    return submit(queue, submit_info, fence);
}

error_code vk_command_buffer::submit(const vk_queue& queue, const VkSubmitInfo2& info, vk_weak_ptr<VkFence> fence)
{
    std::unique_lock<std::recursive_mutex> lock(queue.mutex);
    if (LEGACY_FAILED(vkQueueSubmit2(queue, 1, &info, fence)))
        return error(error_code::render_submit, "Failed to submit command buffer");
    return error_code::success;
}

error_code vk_command_buffer::present(const vk_queue& queue, const VkPresentInfoKHR& info)
{
    std::unique_lock<std::recursive_mutex> lock(queue.mutex);
    if (LEGACY_FAILED(vkQueuePresentKHR(queue, &info)))
        return error(error_code::render_submit, "Failed to present command to render target");
    return error_code::success;
}

void vk_command_buffer::copy_buffer(const vk_buffer& source, const vk_buffer& target, size_t size)
{
    VkBufferCopy2 region{
        .sType = VK_STRUCTURE_TYPE_BUFFER_COPY_2,
        .size = size,
    };
    VkCopyBufferInfo2 copy_buffer_info{
        .sType = VK_STRUCTURE_TYPE_COPY_BUFFER_INFO_2,
        .srcBuffer = source,
        .dstBuffer = target,
        .regionCount = 1u,
        .pRegions = &region
    };
    vkCmdCopyBuffer2(vk, &copy_buffer_info);
}

void vk_command_buffer::pipeline_barrier(const VkDependencyInfo& dependency_info)
{
    vkCmdPipelineBarrier2(vk, &dependency_info);
}

void vk_command_buffer::copy_buffer_to_image(const VkCopyBufferToImageInfo2& copy_to_image_info)
{
    vkCmdCopyBufferToImage2(vk, &copy_to_image_info);
}
}
