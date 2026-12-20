#pragma once

#include "assets.h"
#include "render_data.h"
#include "shader.h"
#include "vk_command.h"

#include <veer_core/error_code.h>
#include <veer_core/math_utils.h>

#include <spiel/table.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace ve
{
struct window;
}

namespace ve::gfx
{
[[nodiscard]] error_code init();
void destroy();

[[nodiscard]] expect<vk_command_buffer> prepare_next_frame(window&);
[[nodiscard]] error_code end_draw(window&, vk_command_buffer&);

void advance_frame() noexcept;

void update_camera(const glm::mat4&, const glm::mat4&);

SYSTEM draw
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
            auto w = table[i];
            if (w.shader != last_shader_id)
            {
                last_shader_id = w.shader;
                last_shader = &ve::shader::get(last_shader_id);
                cb.bind_pipeline(*last_shader);
                VkDeviceAddress address = data.mat_address();
                cb.push_constants(last_shader->layout, VK_SHADER_STAGE_VERTEX_BIT, &address);
            }
            if (w.mesh != last_mesh_id)
            {
                last_mesh_id = w.mesh;
                last_mesh = &assets::mesh(last_mesh_id);
                cb.bind_mesh(*last_mesh);
            }
            {
                // glm::mat4 rot_mat = glm::rotate(ve::constants<glm::mat4>::identity, w.rot.x, ve::constants<glm::vec3>::right) *
                        // glm::rotate(ve::constants<glm::mat4>::identity, w.rot.y, ve::constants<glm::vec3>::up)*
                        // glm::rotate(ve::constants<glm::mat4>::identity, w.rot.z, ve::constants<glm::vec3>::forward);
                glm::mat4 move_mat = glm::translate(ve::constants<glm::mat4>::identity, w.pos);
                VkDeviceAddress address = data.add_mat(move_mat); // * rot_mat);
                cb.push_constants(last_shader->layout, VK_SHADER_STAGE_VERTEX_BIT, &address, sizeof(VkDeviceAddress));
            }
            {
                VkDeviceAddress address = data.add_tex(w.tex);
                cb.push_constants(last_shader->layout, VK_SHADER_STAGE_VERTEX_BIT, &address, 2 * sizeof(VkDeviceAddress));
            }
            cb.draw_mesh(*last_mesh);
        }
        data.commit();
    }
};
}
