#pragma once

#include "assets.h"
#include "vk_command.h"
#include "vk_sync.h"

#include <veer_core/arena_buffer.h>
#include <veer_core/error_code.h>
#include <veer_core/utils.h>

#include <spiel/utils.h>

#include <vulkan/vulkan.h>

#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <variant>
#include <vector>

namespace ve
{
using tex_ref  = std::reference_wrapper<ve::texture>;
using mesh_ref = std::reference_wrapper<ve::mesh>;
using asset_ref = std::variant<tex_ref, mesh_ref>;

struct copy_info final
{
    asset_ref dest;
    offset_span span;
};

struct copy_info_collector
{
    arena_buffer arena;
    std::vector<copy_info> copy_infos;

    void clear()
    {
        arena.clear();
        copy_infos.clear();
    }

    bool empty() const noexcept
    {
        return arena.empty() || copy_infos.empty();
    }
};

class staging_buffer_async : public persistently_mapped_buffer
{
public:
    _VEER_SINGLETON(staging_buffer_async);

    error_code init(size_t);
    void destroy();

    error_code transfer_to(std::byte*, size_t, texture&);
    error_code transfer_to(std::byte*, size_t, mesh&);
    std::vector<asset_ref> updates();

    error_code flush();
    void clear();

    void wait_until_finished_transfering() noexcept;
    bool is_transfering() const noexcept;

private:
    error_code reallocate_buffer();

    // on thread
    vk_command_buffer begin_transfer();
    error_code submit_transfer(vk_command_buffer&);
    error_code reallocate_buffer_if_needed(const copy_info_collector&);
    std::vector<asset_ref> transfer_collector(vk_command_buffer&, const copy_info_collector&);
    error_code handle_transfer_cmds(vk_command_buffer&, ve::mesh&, const offset_span&);
    error_code handle_transfer_cmds(vk_command_buffer&, ve::texture&, const offset_span&);

    copy_info_collector m_collector;
    std::deque<copy_info_collector> m_flushed;
    std::vector<asset_ref> m_updates;

    vk_command_pool m_transfer_pool{};
    vk_fence m_fence{};
    bool m_stop{};
    alignas(spl::cache_line_size) std::thread m_thread{};
    alignas(spl::cache_line_size) std::mutex m_transfer_mutex{};
    alignas(spl::cache_line_size) std::mutex m_updates_mutex{};
    alignas(spl::cache_line_size) std::condition_variable m_cv{};
};
}
