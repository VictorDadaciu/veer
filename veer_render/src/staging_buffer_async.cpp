#include "internal/staging_buffer_async.h"

#include "vk_context.h"

#include "internal/asset_manager.h"

#include <veer_core/log.h>

namespace ve
{
error_code staging_buffer_async::reallocate_buffer()
{
    debug("Reallocating staging buffer to: {} bytes", size);
    persistently_mapped_buffer::destroy();
    VkBufferCreateInfo buffer_ci{
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = size,
        .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
    };
    VmaAllocationCreateInfo buffer_alloc_ci{
        .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
                VMA_ALLOCATION_CREATE_MAPPED_BIT,
        .usage = VMA_MEMORY_USAGE_AUTO
    };
    VmaAllocationInfo alloc_info{};
    if (LEGACY_FAILED(vmaCreateBuffer(vk_context::get().allocator, &buffer_ci, &buffer_alloc_ci, &vk, alloc.write(), &alloc_info)))
        return error(error_code::allocation, "Failed to allocate staging buffer");
    mapped = reinterpret_cast<std::byte*>(alloc_info.pMappedData);
    return error_code::success;
}

error_code staging_buffer_async::reallocate_buffer_if_needed(const copy_info_collector& collector)
{
    size_t at_least = collector.arena.size();
    if (at_least <= size)
        return error_code::success;
    size = at_least;
    return reallocate_buffer();
}

std::vector<asset_ref> staging_buffer_async::transfer_collector(vk_command_buffer& cb, const copy_info_collector& collector)
{
    std::vector<asset_ref> dests;
    memcpy(mapped, collector.arena.begin(), collector.arena.size());
    for (auto& info : collector.copy_infos)
    {
        error_code res = std::visit([&](auto ref){ return handle_transfer_cmds(cb, ref.get(), info.span); }, info.dest);
        if (failed(res))
            return {};
        dests.push_back(info.dest);
    }
    return dests;
}

error_code staging_buffer_async::init(size_t s)
{
    size = s;
    SAFE_CALL(reallocate_buffer());
    SAFE_JUST_INIT(m_fence);
    
    m_thread = std::thread([this]() {
        // TODO: handle errors
        m_transfer_pool.init(VK_COMMAND_POOL_CREATE_TRANSIENT_BIT);

        copy_info_collector to_transfer;
        while (true)
        {
            {
                std::unique_lock<std::mutex> lock(m_transfer_mutex);
                m_cv.wait(lock,
                        [this]() {
                            return !m_flushed.empty() || m_stop;
                        });

                if (m_stop) return;
                
                while (!m_flushed.empty() && to_transfer.empty())
                {
                    to_transfer = std::move(m_flushed.front());
                    m_flushed.pop_front();
                }

                if (to_transfer.empty())
                    continue;
            }
            trace("Will start transfer of {} bytes", to_transfer.arena.size());

            m_fence.reset();

            if (failed(reallocate_buffer_if_needed(to_transfer)))
            {
                to_transfer.clear();
                continue;
            }

            vk_command_buffer cb = begin_transfer();
            if (!cb)
            {
                to_transfer.clear();
                continue;
            }

            std::vector<asset_ref> to_update = transfer_collector(cb, to_transfer);
            if (to_update.empty())
            {
                to_transfer.clear();
                continue;
            }

            if (failed(submit_transfer(cb)))
            {
                to_transfer.clear();
                continue;
            }

            to_transfer.clear();
            wait_until_finished_transfering();
            {
                std::unique_lock<std::mutex> lock(m_updates_mutex);
                m_updates.append_range(to_update);
            }
        }
    });

    return error_code::success;
}

void staging_buffer_async::destroy()
{
    {
        std::unique_lock<std::mutex> lock(m_transfer_mutex);
        m_stop = true;
    }
    m_cv.notify_all();
    m_thread.join();
    wait_until_finished_transfering();
    clear();
    m_fence.destroy();
    m_transfer_pool.destroy();
    persistently_mapped_buffer::destroy();
}

void staging_buffer_async::clear()
{
    m_collector.arena.clear();
    m_collector.copy_infos.clear();
}

void staging_buffer_async::wait_until_finished_transfering() noexcept
{
    m_fence.wait();
}

bool staging_buffer_async::is_transfering() const noexcept
{
    return !m_fence.is_signaled();
}

error_code staging_buffer_async::flush()
{
    {
        std::unique_lock<std::mutex> lock(m_transfer_mutex);
        if (m_collector.copy_infos.size() == 0zu)
            return error_code::success;
        m_flushed.push_back(std::move(m_collector));
        m_collector.arena.clear();
        m_collector.copy_infos.clear();
    }
    m_cv.notify_one();
    return error_code::success;
}

error_code staging_buffer_async::transfer_to(std::byte* data, size_t size, ve::texture& dest)
{
    std::unique_lock<std::mutex> lock(m_transfer_mutex);
    m_collector.copy_infos.push_back(copy_info {
        .dest = dest,
        .span = {
            .offset = static_cast<size_t>(m_collector.arena.append(data, size, 64zu) - m_collector.arena.begin()),
            .size = size,
        }
    });
    return error_code::success;
}

error_code staging_buffer_async::transfer_to(std::byte* data, size_t size, ve::mesh& dest)
{
    std::unique_lock<std::mutex> lock(m_transfer_mutex);
    m_collector.copy_infos.push_back(copy_info {
        .dest = dest,
        .span = {
            .offset = static_cast<size_t>(m_collector.arena.append(data, size, 64zu) - m_collector.arena.begin()),
            .size = size,
        }
    });
    return error_code::success;
}

error_code staging_buffer_async::handle_transfer_cmds(vk_command_buffer& cb, ve::mesh& m, const offset_span& span)
{
    VkBufferCopy2 region{
        .sType = VK_STRUCTURE_TYPE_BUFFER_COPY_2,
        .srcOffset = span.offset,
        .size = span.size,
    };
    VkCopyBufferInfo2 copy_bi{
        .sType = VK_STRUCTURE_TYPE_COPY_BUFFER_INFO_2,
        .srcBuffer = vk,
        .dstBuffer = m,
        .regionCount = 1u,
        .pRegions = &region
    };
    vkCmdCopyBuffer2(cb, &copy_bi);
    return error_code::success;
}

error_code staging_buffer_async::handle_transfer_cmds(vk_command_buffer& cb, ve::texture& tex, const offset_span& span)
{
    auto& mip_offsets = tex.metadata.mip_offsets;
    VkImageMemoryBarrier2 barrier_tex_image{
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
        .srcStageMask = VK_PIPELINE_STAGE_2_NONE,
        .srcAccessMask = VK_ACCESS_2_NONE,
        .dstStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
        .dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
        .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        .newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        .image = tex,
        .subresourceRange = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .levelCount = static_cast<uint32_t>(mip_offsets.size()),
            .layerCount = 1
        }
    };
    VkDependencyInfo barrier_tex_info{
        .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .imageMemoryBarrierCount = 1,
        .pImageMemoryBarriers = &barrier_tex_image
    };
    cb.pipeline_barrier(barrier_tex_info);

    std::vector<VkBufferImageCopy2> copy_regions{};
    for (uint8_t i = 0; i < mip_offsets.size(); ++i)
        copy_regions.push_back({
            .sType = VK_STRUCTURE_TYPE_BUFFER_IMAGE_COPY_2,
            .bufferOffset = span.offset + mip_offsets[i],
            .imageSubresource{
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .mipLevel = i,
                .layerCount = 1
            },
            .imageExtent{
                .width = static_cast<uint32_t>(tex.metadata.width >> i),
                .height = static_cast<uint32_t>(tex.metadata.height >> i),
                .depth = 1
            }
        });
    VkCopyBufferToImageInfo2 copy_buf_to_image_info{
        .sType = VK_STRUCTURE_TYPE_COPY_BUFFER_TO_IMAGE_INFO_2,
        .srcBuffer = vk,
        .dstImage = tex,
        .dstImageLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        .regionCount = static_cast<uint32_t>(copy_regions.size()),
        .pRegions = copy_regions.data()
    };
    vkCmdCopyBufferToImage2(cb, &copy_buf_to_image_info);
    VkImageMemoryBarrier2 barrier_tex_read{
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
        .srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
        .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
        .dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
        .dstAccessMask = VK_ACCESS_SHADER_READ_BIT,
        .oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        .newLayout = VK_IMAGE_LAYOUT_READ_ONLY_OPTIMAL,
        .image = tex,
        .subresourceRange = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .levelCount = static_cast<uint32_t>(mip_offsets.size()),
            .layerCount = 1
        }
    };
    barrier_tex_info.pImageMemoryBarriers = &barrier_tex_read;
    cb.pipeline_barrier(barrier_tex_info);
    return error_code::success;
}

// TODO: print error codes
vk_command_buffer staging_buffer_async::begin_transfer()
{
    vk_command_buffer cb;
    {
        auto res = m_transfer_pool.allocate_cmd_buffer();
        if (!res)
        {
            error("Failed to construct transfer command buffer, aborting transfer...");
            return nullptr;
        }
        cb = std::move(*res);
    }

    if (failed(cb.begin()))
    {
        error("Failed to begin transfer command buffer, aborting transfer...");
        return nullptr;
    }
    return cb;
}

error_code staging_buffer_async::submit_transfer(vk_command_buffer& cb)
{
    error_code res = cb.end();
    if (failed(res))
        return error(res, "Failed to end transfer command buffer, aborting transfer...");
    res = cb.submit(vk_context::get().queue, m_fence);
    if (failed(res))
        return error(res, "Failed to submit transfer command buffer, aborting transfer...");
    return error_code::success;
}

std::vector<asset_ref> staging_buffer_async::updates()
{
    std::unique_lock<std::mutex> lock(m_updates_mutex);
    std::vector<asset_ref> ret{};
    std::swap(ret, m_updates);
    return ret;
}
}
