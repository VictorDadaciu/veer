#pragma once

#include "assets.h"

#include <veer_core/chunks.h>

#include <spiel/utils.h>

#include <array>
#include <string>
#include <mutex>
#include <vector>

namespace ve
{
struct asset_manager
{
    _VEER_SINGLETON(asset_manager);

    error_code init() noexcept
    {
        // TODO: load default assets
        return error_code::success;
    }

    ~asset_manager() = default;

    void clear()
    {
        m_meshes.clear();
        m_textures.clear();
    }
    
    asset_load_return_t load_gltf_file(const std::string&);
    asset_load_return_t load_ktx2_file(const std::string&);

    ve::mesh& mesh(size_t i) noexcept;
    ve::texture& texture(size_t) noexcept;

    void update_asset_indices();

private:
    chunks<ve::mesh> m_meshes;
    chunks<ve::texture> m_textures;
    alignas(spl::cache_line_size) std::mutex m_mesh_mutex;
    alignas(spl::cache_line_size) std::mutex m_texture_mutex;
};

}
