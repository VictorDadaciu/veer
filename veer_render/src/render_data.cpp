#include "render_data.h"

#include "vk_context.h"

namespace ve
{
error_code detail::frame_data::init(size_t max_count)
{
    SAFE_JUST_INIT(instances, max_count);
    SAFE_JUST_INIT(cameras, 2);
    return error_code::success;
}

void detail::frame_data::destroy()
{
    cameras.destroy();
    instances.destroy();
}

error_code render_data::init(size_t max_count)
{
    for (auto& frame : frames)
        SAFE_JUST_INIT(frame, max_count);
    SAFE_JUST_INIT(shadow);
    return error_code::success;
}

void render_data::destroy()
{
    for (auto& frame : frames)
        frame.destroy();
    shadow.destroy();
}

VkDeviceAddress render_data::add(const instance_data& instance)
{
    return current().instances.push_back(instance);
}

VkDeviceAddress render_data::add(const camera_data& camera)
{
    return current().cameras.push_back(camera);
}

detail::frame_data& render_data::current() noexcept { return frames[vk_context::get().current_frame_index]; }

const detail::frame_data& render_data::current() const noexcept { return frames[vk_context::get().current_frame_index]; }

void render_data::reset()
{
    current().instances.clear();
    current().cameras.clear();
}

void render_data::commit()
{
    current().instances.commit();
    current().cameras.commit();
}
}
