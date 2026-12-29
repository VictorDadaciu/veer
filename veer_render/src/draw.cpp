#include "draw.h"

#include "vk_context.h"

namespace ve
{
vk_command_buffer& get_main_lit_cb(const window&)
{
    return vk_context::get().current_frame().main_lit_cb;
}

vk_command_buffer& get_main_shadow_cb(const window&)
{
    return vk_context::get().current_frame().main_shadow_cb;
}

vk_command_buffer& get_shadow_pass_cb(const window&)
{
    return vk_context::get().current_frame().shadow_pass_cb;
}
}
