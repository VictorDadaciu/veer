#include "graphics.h"

#include "internal/staging_buffer_async.h"
#include "shader.h"
#include "render_data.h"
#include "vk_context.h"
#include "window.h"

#include "internal/asset_manager.h"
#include "internal/game_clock.h"
#include "internal/input_manager.h"

#include <veer_core/log.h>
#include <veer_core/math_utils.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <SDL3/SDL.h>
#include <SDL3/SDL_mouse.h>

namespace ve::gfx
{
namespace
{
error_code prepare_main_lit_cb(window& win)
{
    auto& frame = vk_context::get().current_frame();
    auto& link = win.swapchain.current_link();
    auto& cb = frame.main_lit_cb;
    SAFE_CALL(cb.reset());
    SAFE_CALL(cb.begin());
    {
        const VkImageMemoryBarrier2 barriers[]{
            {
                .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
                .srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                .srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                .dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                .dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
                .newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                .image = link.image,
                .subresourceRange{
                    .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                    .levelCount = 1,
                    .layerCount = 1
                }
            },
            {
                .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
                .srcStageMask = VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                .srcAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                .dstStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT,
                .dstAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
                .newLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
                .image = win.swapchain.depth_image,
                .subresourceRange{
                    .aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT,
                    .levelCount = 1,
                    .layerCount = 1
                }
            }
        };
        VkDependencyInfo dependency{
            .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
            .imageMemoryBarrierCount = 2,
            .pImageMemoryBarriers = barriers
        };
        cb.pipeline_barrier(dependency);
    }
    {
        VkRenderingAttachmentInfo color_attachment_info{
            .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
            .imageView = link.image_view,
            .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .clearValue{
                .color{0.02f, 0.02f, 0.02f, 1.f}
            }
        };
        VkRenderingAttachmentInfo depth_attachment_info{
            .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
            .imageView = win.swapchain.depth_image.view,
            .imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .clearValue{
                .depthStencil = {1.f, 0}
            }
        };
        auto extent = vk::to_extent_2d(win.size());
        VkRenderingInfo rendering_info{
            .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
            .renderArea{
                .extent = extent
            },
            .layerCount = 1,
            .colorAttachmentCount = 1,
            .pColorAttachments = &color_attachment_info,
            .pDepthAttachment = &depth_attachment_info
        };
        cb.begin_render(rendering_info);

        VkViewport vp{
            .width = static_cast<float>(extent.width),
            .height = static_cast<float>(extent.height),
            .minDepth = 0.f,
            .maxDepth = 1.f,
        };
        VkRect2D scissor{
            .extent = extent
        };
        cb.set_viewport_and_scissor(vp, scissor);
        cb.bind_pipeline(shader::get(1));
    }
    return error_code::success;
}

error_code prepare_main_shadow_cb(window& win)
{
    auto& frame = vk_context::get().current_frame();
    auto& link = win.swapchain.current_link();
    auto& cb = frame.main_shadow_cb;
    SAFE_CALL(cb.reset());
    SAFE_CALL(cb.begin());
    {
        const VkImageMemoryBarrier2 barriers[]{
            {
                .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
                .srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                .srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                .dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                .dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                .oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                .newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                .image = link.image,
                .subresourceRange{
                    .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                    .levelCount = 1,
                    .layerCount = 1
                }
            },
            {
                .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
                .srcStageMask = VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                .srcAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                .dstStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT,
                .dstAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                .oldLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
                .newLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
                .image = win.swapchain.depth_image,
                .subresourceRange{
                    .aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT,
                    .levelCount = 1,
                    .layerCount = 1
                }
            },
            {
                .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
                .srcStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                .srcAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                .dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                .dstAccessMask = VK_ACCESS_2_SHADER_READ_BIT,
                .oldLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
                .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                .image = render_data::get().shadow,
                .subresourceRange{
                    .aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT,
                    .levelCount = 1,
                    .layerCount = 1
                }
            }
        };
        VkDependencyInfo dependency{
            .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
            .imageMemoryBarrierCount = 3,
            .pImageMemoryBarriers = barriers,
        };
        cb.pipeline_barrier(dependency);
    }
    {
        VkRenderingAttachmentInfo color_attachment_info{
            .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
            .imageView = link.image_view,
            .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            .loadOp = VK_ATTACHMENT_LOAD_OP_LOAD,
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE
        };
        VkRenderingAttachmentInfo depth_attachment_info{
            .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
            .imageView = win.swapchain.depth_image.view,
            .imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
            .loadOp = VK_ATTACHMENT_LOAD_OP_LOAD,
            .storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE
        };
        auto extent = vk::to_extent_2d(win.size());
        VkRenderingInfo rendering_info{
            .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
            .renderArea{
                .extent = extent
            },
            .layerCount = 1,
            .colorAttachmentCount = 1,
            .pColorAttachments = &color_attachment_info,
            .pDepthAttachment = &depth_attachment_info
        };
        cb.begin_render(rendering_info);

        VkViewport vp{
            .width = static_cast<float>(extent.width),
            .height = static_cast<float>(extent.height),
            .minDepth = 0.f,
            .maxDepth = 1.f,
        };
        VkRect2D scissor{
            .extent = extent
        };
        cb.set_viewport_and_scissor(vp, scissor);
        cb.bind_pipeline(shader::get(3));
    }
    return error_code::success;
}

error_code prepare_shadow_pass_cb(const window& win)
{
    auto& frame = vk_context::get().current_frame();
    auto& cb = frame.shadow_pass_cb;
    SAFE_CALL(cb.reset());
    SAFE_CALL(cb.begin());
    {
        const VkImageMemoryBarrier2 barriers[]{
            {
                .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
                .srcStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                .srcAccessMask = VK_ACCESS_2_SHADER_READ_BIT,
                .dstStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                .dstAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
                .newLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
                .image = render_data::get().shadow,
                .subresourceRange{
                    .aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT,
                    .levelCount = 1,
                    .layerCount = 1
                }
            }
        };
        VkDependencyInfo dependency{
            .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
            .imageMemoryBarrierCount = 1,
            .pImageMemoryBarriers = barriers
        };
        cb.pipeline_barrier(dependency);
    }
    {
        VkRenderingAttachmentInfo depth_attachment_info{
            .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
            .imageView = render_data::get().shadow.view,
            .imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .clearValue{
                .depthStencil = {1.f, 0}
            }
        };
        VkRenderingInfo rendering_info{
            .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
            .renderArea{
                .extent = {
                    shadow_map::size,
                    shadow_map::size
                }
            },
            .layerCount = 1,
            .pDepthAttachment = &depth_attachment_info
        };
        cb.begin_render(rendering_info);

        VkViewport vp{
            .width = static_cast<float>(shadow_map::size),
            .height = static_cast<float>(shadow_map::size),
            .minDepth = 0.f,
            .maxDepth = 1.f,
        };
        VkRect2D scissor{
            .extent = {
                shadow_map::size,
                shadow_map::size,
            }
        };
        cb.set_viewport_and_scissor(vp, scissor);
    }

    cb.bind_pipeline(shader::get(2));

    VkDeviceAddress light_address = render_data::get().add({
        .proj = glm::ortho(-16.f, 16.f, -16.f, 16.f, -128.f, 0.f),
        .view = glm::lookAtLH(glm::vec3(-20.f), constants<glm::vec3>::origin, constants<glm::vec3>::up)
    });
    cb.push_constants(shader::get(2).layout, VK_SHADER_STAGE_VERTEX_BIT, &light_address);
    return error_code::success;
}
}

error_code init()
{
    if (!SDL_Init(SDL_INIT_VIDEO))
        return error(error_code::initialization, "Failed to initialize SDL3");
    
    SAFE_JUST_INIT(vk_context::get());
    SAFE_JUST_INIT(render_data::get(), 5000);
    SAFE_JUST_INIT(asset_manager::get());
    SAFE_JUST_INIT(staging_buffer_async::get(), 1024);
    SAFE_JUST_INIT(input_manager::get());
    return error_code::success;
}

error_code prepare_next_frame(window& win)
{
    auto& frame = vk_context::get().current_frame();

    frame.render_start_fence.wait();
    frame.render_start_fence.reset();

    win.swapchain.acquire_next(frame.image_acquired_semaphore);

    render_data::get().reset();
    asset_manager::get().update_asset_indices();

    SAFE_CALL(prepare_main_lit_cb(win));
    SAFE_CALL(prepare_main_shadow_cb(win));
    SAFE_CALL(prepare_shadow_pass_cb(win));
    return error_code::success;
}

error_code end_draw(window& win)
{
    vk_context::get().current_frame().shadow_pass_cb.end_render();
    vk_context::get().current_frame().main_lit_cb.end_render();
    SAFE_CALL(vk_context::get().current_frame().shadow_pass_cb.end());
    SAFE_CALL(vk_context::get().current_frame().main_lit_cb.end());
    auto& cb = vk_context::get().current_frame().main_shadow_cb;
    cb.end_render();

    const auto& link = win.swapchain.current_link();
    VkImageMemoryBarrier2 barrier_present{
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
        .srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        .srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
        .dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        .dstAccessMask = 0,
        .oldLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
        .newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
        .image = link.image,
        .subresourceRange{
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .levelCount = 1,
            .layerCount = 1
        }
    };
    VkDependencyInfo barrier_present_dependency_info{
        .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .imageMemoryBarrierCount = 1,
        .pImageMemoryBarriers = &barrier_present
    };
    cb.pipeline_barrier(barrier_present_dependency_info);

    SAFE_CALL(cb.end());

    const auto& ctx = vk_context::get();
    const auto& frame = ctx.current_frame();
    VkSemaphoreSubmitInfo wait_info{
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
        .semaphore = frame.image_acquired_semaphore,
        .stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT
    };
    VkSemaphoreSubmitInfo signal_info{
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
        .semaphore = link.render_complete_semaphore,
        .stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT
    };
    VkCommandBufferSubmitInfo command_infos[]{
        {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
            .commandBuffer = vk_context::get().current_frame().shadow_pass_cb
        },
        {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
            .commandBuffer = vk_context::get().current_frame().main_lit_cb
        },
        {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
            .commandBuffer = vk_context::get().current_frame().main_shadow_cb
        },
    };
    VkSubmitInfo2 submit_info{
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
        .waitSemaphoreInfoCount = 1,
        .pWaitSemaphoreInfos = &wait_info,
        .commandBufferInfoCount = 3,
        .pCommandBufferInfos = command_infos,
        .signalSemaphoreInfoCount = 1,
        .pSignalSemaphoreInfos = &signal_info,
    };
    SAFE_CALL(cb.submit(ctx.queue, submit_info, frame.render_start_fence));

    VkPresentInfoKHR present_info{
        .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = link.render_complete_semaphore.read(),
        .swapchainCount = 1,
        .pSwapchains = win.swapchain.read(),
        .pImageIndices = &win.swapchain.current_image_index
    };
    // TODO: something is happening... suboptimally
    vkQueuePresentKHR(ctx.queue, &present_info);
    return error_code::success;
}

void advance_frame() noexcept
{
    staging_buffer_async::get().flush();
    auto& ctx = vk_context::get();
    ctx.current_frame_index = (ctx.current_frame_index + 1) % vk::frames_in_flight;
    auto& gc = game_clock::get();
    gc.advance_frame();
}

void destroy()
{
    vk_context::get().device.wait_idle();
    trace("Destroying all shader-related resources...");
    shader::destroy_all();
    trace("Destroying staging buffer...");
    staging_buffer_async::get().destroy();
    trace("Destroying all assets...");
    assets::unload_all();
    trace("Destroying render data...");
    render_data::get().destroy();
    trace("Destroying vulkan context...");
    vk_context::get().destroy();
    trace("Quitting SDL3...");
    SDL_Quit();
}
}
