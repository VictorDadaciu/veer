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

[[nodiscard]] error_code prepare_next_frame(window&);
[[nodiscard]] error_code end_draw(window&);

void advance_frame() noexcept;
}
