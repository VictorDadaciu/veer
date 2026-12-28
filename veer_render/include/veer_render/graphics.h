#pragma once

#include "vk_command.h"

#include <veer_core/error_code.h>

#include <glm/glm.hpp>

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
}
