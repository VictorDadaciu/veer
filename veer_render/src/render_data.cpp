#include "render_data.h"

#include "vk_context.h"

namespace ve
{
error_code detail::frame_data::init(size_t max_count)
{
    SAFE_JUST_INIT(matrices, max_count);
    SAFE_JUST_INIT(tex_indices, max_count);
    return error_code::success;
}

void detail::frame_data::destroy()
{
    tex_indices.destroy();
    matrices.destroy();
}

error_code render_data::init(size_t max_count)
{
    for (auto& frame : frames)
        SAFE_JUST_INIT(frame, max_count);
    return error_code::success;
}

void render_data::destroy()
{
    for (auto& frame : frames)
        frame.destroy();
}

VkDeviceAddress render_data::mat_address() const noexcept
{
    return current().matrices.address();
}

VkDeviceAddress render_data::tex_address() const noexcept
{
    return current().tex_indices.address();
}

VkDeviceAddress render_data::add_mat(const glm::mat4& mat)
{
    return current().matrices.push_back(mat);
}

VkDeviceAddress render_data::add_tex(uint32_t tex)
{
    return current().tex_indices.push_back(tex);
}

detail::frame_data& render_data::current() noexcept { return frames[vk_context::get().current_frame_index]; }

const detail::frame_data& render_data::current() const noexcept { return frames[vk_context::get().current_frame_index]; }

void render_data::reset()
{
    current().matrices.clear();
    current().tex_indices.clear();
}

void render_data::commit()
{
    current().matrices.commit();
    current().tex_indices.commit();
}
}
