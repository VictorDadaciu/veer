#include "assets.h"

#include "internal/staging_buffer_async.h"
#include "vk_context.h"

#include "internal/asset_manager.h"
#include "internal/gltf.h"
#include "internal/ktx2.h"

#include <veer_core/file.h>
#include <veer_core/log.h>

#include <assert.h>

namespace ve::assets
{
asset_load_return_t async_load(const std::string& path)
{
    if (!file::exists(path))
        return std::unexpected(error(error_code::file_not_exists, "Asset file \"{}\" doesn't exist", path));
    std::string extension = file::extension(path);
    info("Loading asset file at \"{}\"...", path);

    auto& mgr = ve::asset_manager::get();
    if (extension == ".glb" || extension == ".gltf")
    {
        return mgr.load_gltf_file(path);
    }
    else if (extension == ".ktx2")
    {
        return mgr.load_ktx2_file(path);
    }
    else
    {
        return std::unexpected(error(error_code::wrong_file_type, "Invalid asset file type \"{}\"", path));
    }
}

ve::mesh& mesh(size_t index) noexcept { return ve::asset_manager::get().mesh(index); }
ve::texture& texture(size_t index) noexcept { return ve::asset_manager::get().texture(index); }

void unload_all() noexcept
{
    ve::asset_manager::get().clear();
}
}

namespace ve
{
asset_load_return_t asset_manager::load_ktx2_file(const std::string& path)
{
    std::vector<asset_load_metadata> res{};
    {
        ktx2_texture_wrapper tex{};
        SAFE_CALL_RETURN_EXPECTED(tex.load(path));

        chunks<ve::texture>::insert_return_t ret;
        {
            std::unique_lock<std::mutex> lock(m_texture_mutex);
            ret = m_textures.insert();
        }
        if (failed(tex.initialize_texture(*ret.first)))
        {
            m_textures.erase(ret.second);
            return std::unexpected(error(error_code::file_read, "Failed to read texture file \"{}\"", path));
        }

        VkDescriptorImageInfo desc_image_info{
            .sampler = ret.first->sampler,
            .imageView = ret.first->view,
            .imageLayout = VK_IMAGE_LAYOUT_READ_ONLY_OPTIMAL
        };
        VkWriteDescriptorSet write_desc_set{
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet = vk_context::get().texture_array_desc_set,
            .dstBinding = 0,
            .dstArrayElement = ret.second,
            .descriptorCount = 1,
            .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 
            .pImageInfo = &desc_image_info
        };
        vkUpdateDescriptorSets(vk_context::get().device, 1, &write_desc_set, 0, nullptr);

        res.push_back({
            .name = file::stem(path),
            .index = ret.second,
            .type = asset_type::texture
        });
        info("Successfully loaded texture from \"{}\"", path);
    }
    return res;
}

asset_load_return_t asset_manager::load_gltf_file(const std::string& path)
{
    std::vector<asset_load_metadata> res{};
    {
        gltf_model_wrapper model{};
        SAFE_CALL_RETURN_EXPECTED(model.load(path));
        if (model.meshes_count == 0)
            return std::unexpected(error(error_code::file_read, "Asset file \"{}\" is invalid: has no meshes", path));

        trace("Loaded .gltf file");
        for (size_t i = 0; i < model.meshes_count; ++i)
        {
            chunks<ve::mesh>::insert_return_t ret;
            {
                std::unique_lock<std::mutex> lock(m_mesh_mutex);
                ret = m_meshes.insert();
            }
            ret.first->m_index_diff = ret.second;
            if (failed(model.initialize_mesh(*ret.first, i)))
            {
                m_meshes.erase(ret.second);
                continue;
            }

            res.push_back({
                .name = ret.first->name,
                .index = ret.second,
                .type = asset_type::mesh,
            });
        }
        info("Successfully loaded {} mesh(es) from \"{}\"", model.meshes_count, path);
    }
    return res;
}

ve::mesh& asset_manager::mesh(size_t i) noexcept
{
    std::unique_lock<std::mutex> lock(m_mesh_mutex);
    auto* m = m_meshes[i];
    if (!m) return *m_meshes[0];
    return *m_meshes[i - m->m_index_diff];
}

ve::texture& asset_manager::texture(size_t i) noexcept
{
    std::unique_lock<std::mutex> lock(m_texture_mutex);
    auto* t = m_textures[i];
    if (!t) return *m_textures[0];
    return *m_textures[i - t->m_index_diff];
}

void asset_manager::update_asset_indices()
{
    std::vector<asset_ref> updates = staging_buffer_async::get().updates();
    {
        std::scoped_lock lock(m_texture_mutex, m_mesh_mutex);
        for (auto ref : updates)
            std::visit([this](auto ref) { ref.get().m_index_diff = 0; }, ref);
    }
}
}
