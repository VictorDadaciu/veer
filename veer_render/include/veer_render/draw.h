#pragma once

#include "assets.h"
#include "camera.h"
#include "render_data.h"
#include "shader.h"
#include "window.h"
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

vk_command_buffer& get_main_lit_cb(const window&);
vk_command_buffer& get_main_shadow_cb(const window&);
vk_command_buffer& get_shadow_pass_cb(const window&);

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
    void PROCESS(spl::Table auto& table, const window& win, const simple_fps_camera& cam)
    {
        auto& cb = get_main_lit_cb(win);
        auto& data = ve::render_data::get();
        auto& lit = shader::get(1);
        cb.bind_pipeline(lit);
        {
            VkDeviceAddress address = cam.address();
            cb.push_constants(lit.layout, VK_SHADER_STAGE_VERTEX_BIT, &address);
        }
        for (size_t i = 0zu; i < table.count(); ++i)
        {
            auto& mesh = assets::mesh(table.views.meshes[i]);
            cb.bind_mesh(mesh);
            {
                VkDeviceAddress address = data.add({
                    .transform = get_transform(table, i),
                    .albedo = table.views.texes[i]
                });
                cb.push_constants(lit.layout, VK_SHADER_STAGE_VERTEX_BIT, &address, sizeof(VkDeviceAddress));
            }
            cb.draw_mesh(mesh);
        }
    }
};

SYSTEM [[=spl::needs<labels::casts_shadows>, =spl::rejects<labels::receives_shadows>]]
draw_blockers
{
    void PROCESS(spl::Table auto& table, const window& win, const simple_fps_camera& cam)
    {
        auto& shadow_pass_cb = get_shadow_pass_cb(win);
        auto& lit_cb = get_main_lit_cb(win);

        {
            auto cam_address = cam.address();
            lit_cb.push_constants(shader::get(3).layout, VK_SHADER_STAGE_VERTEX_BIT, &cam_address);
        }
        for (size_t i = 0zu; i < table.count(); ++i)
        {
            {
                VkDeviceAddress address = render_data::get().add({
                    .transform = get_transform(table, i),
                    .albedo = table.views.texes[i]
                });
                shadow_pass_cb.push_constants(shader::get(2).layout, VK_SHADER_STAGE_VERTEX_BIT, &address, sizeof(VkDeviceAddress));
                lit_cb.push_constants(shader::get(1).layout, VK_SHADER_STAGE_VERTEX_BIT, &address, sizeof(VkDeviceAddress));
            }

            auto& mesh = assets::mesh(table.views.meshes[i]);
            shadow_pass_cb.bind_mesh(mesh);
            lit_cb.bind_mesh(mesh);

            shadow_pass_cb.draw_mesh(mesh);
            lit_cb.draw_mesh(mesh);
        }
    }
};

SYSTEM [[=spl::needs<labels::receives_shadows>, =spl::rejects<labels::casts_shadows>]]
draw_terrain
{
    void PROCESS(spl::Table auto& table, const window& win, const simple_fps_camera& cam)
    {
        auto& main_lit_cb = get_main_shadow_cb(win);
        auto& mesh = assets::mesh(0);
        main_lit_cb.bind_mesh(mesh);

        {
            auto cam_address = cam.address();
            main_lit_cb.push_constants(shader::get(1).layout, VK_SHADER_STAGE_VERTEX_BIT, &cam_address);
        }
        for (size_t i = 0zu; i < table.count(); ++i)
        {
            {
                VkDeviceAddress address = render_data::get().add({
                    .transform = get_transform(table, i),
                    .albedo = 0
                });
                main_lit_cb.push_constants(shader::get(1).layout, VK_SHADER_STAGE_VERTEX_BIT, &address, sizeof(VkDeviceAddress));
            }
            main_lit_cb.draw_mesh(mesh);
        }
    }
};
}
