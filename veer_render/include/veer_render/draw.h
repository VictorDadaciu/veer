#pragma once

#include "assets.h"
#include "render_data.h"
#include "shader.h"
#include "vk_command.h"

#include <veer_core/math_utils.h>

#include <spiel/table.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace ve
{
namespace props
{
    SPIEL_DERIVE_PROP(position3, SPIEL_PROP_ROOT(glm::vec3));
    SPIEL_DERIVE_PROP(rotation3, SPIEL_PROP_ROOT(glm::vec3));
    SPIEL_DERIVE_PROP(scale3,    SPIEL_PROP_ROOT(glm::vec3));
}

namespace labels
{
    SPIEL_DEFINE_LABEL(casts_shadows);
    SPIEL_DEFINE_LABEL(receives_shadows);
}

template <spl::Table T>
glm::mat4 get_transform(T& table, size_t i) noexcept
{
    glm::mat4 ret{1.f};
    if constexpr (T::has_property(^^props::position3))
    {
        auto view = spl::view<props::position3>(table);
        const glm::vec3 pos = static_cast<glm::vec3>(view[i]);
        ret = glm::translate(ret, pos);
    }
    if constexpr (T::has_property(^^props::rotation3))
    {
        auto view = spl::view<props::rotation3>(table);
        const glm::vec3 rot = static_cast<glm::vec3>(view[i]);
        ret = glm::rotate(ret, rot.x, ve::constants<glm::vec3>::right);
        ret = glm::rotate(ret, rot.y, ve::constants<glm::vec3>::up);
        ret = glm::rotate(ret, rot.z, ve::constants<glm::vec3>::forward);
    }
    if constexpr (T::has_property(^^props::scale3))
    {
        auto view = spl::view<props::scale3>(table);
        const glm::vec3 scale = static_cast<glm::vec3>(view[i]);
        ret = glm::scale(ret, scale);
    }
    return ret;
}

SYSTEM simple_draw
{
    void PROCESS(spl::Table auto& table, vk_command_buffer& cb)
    {
        uint32_t last_mesh_id = std::numeric_limits<size_t>::max();
        ve::mesh* last_mesh{};
        uint32_t last_shader_id = std::numeric_limits<size_t>::max();
        ve::vk_pipeline* last_shader{};

        auto& data = ve::render_data::get();
        for (size_t i = 0zu; i < table.count(); ++i)
        {
            auto c_shader = table.views.shaders[i];
            if (c_shader != last_shader_id)
            {
                last_shader_id = c_shader;
                last_shader = &ve::shader::get(last_shader_id);
                cb.bind_pipeline(*last_shader);
                VkDeviceAddress address = data.mat_address();
                cb.push_constants(last_shader->layout, VK_SHADER_STAGE_VERTEX_BIT, &address);
            }
            auto c_mesh = table.views.meshes[i];
            if (c_mesh != last_mesh_id)
            {
                last_mesh_id = c_mesh;
                last_mesh = &assets::mesh(last_mesh_id);
                cb.bind_mesh(*last_mesh);
            }
            {
                VkDeviceAddress address = data.add_mat(get_transform(table, i));
                cb.push_constants(last_shader->layout, VK_SHADER_STAGE_VERTEX_BIT, &address, sizeof(VkDeviceAddress));
            }
            auto c_tex = table.views.texes[i];
            {
                VkDeviceAddress address = data.add_tex(c_tex);
                cb.push_constants(last_shader->layout, VK_SHADER_STAGE_VERTEX_BIT, &address, 2 * sizeof(VkDeviceAddress));
            }
            cb.draw_mesh(*last_mesh);
        }
    }
};

SYSTEM draw_terrain
{
    void PROCESS(spl::Table auto& table, vk_command_buffer& cb)
    {
        const auto& mesh = assets::mesh(0);
        cb.bind_mesh(mesh);
        const auto& terrain_shader = shader::get(1);
        cb.bind_pipeline(terrain_shader);
        auto& data = ve::render_data::get();
        {
            VkDeviceAddress address = data.mat_address();
            cb.push_constants(terrain_shader.layout, VK_SHADER_STAGE_VERTEX_BIT, &address);
        }
        {
            VkDeviceAddress address = data.add_tex(0);
            cb.push_constants(terrain_shader.layout, VK_SHADER_STAGE_VERTEX_BIT, &address, 2 * sizeof(VkDeviceAddress));
        }
        for (size_t i = 0zu; i < table.count(); ++i)
        {
            VkDeviceAddress address = data.add_mat(get_transform(table, i));
            cb.push_constants(terrain_shader.layout, VK_SHADER_STAGE_VERTEX_BIT, &address, sizeof(VkDeviceAddress));
            cb.draw_mesh(mesh);
        }
    }
};
}
