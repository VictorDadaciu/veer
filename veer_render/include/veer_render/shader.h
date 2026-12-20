#pragma once

#include "vk_pipeline.h"

#include <veer_core/error_code.h>
#include <veer_core/utils.h>

namespace ve::shader
{
[[nodiscard]] expect<size_t> load(const std::string&);
[[nodiscard]] vk_pipeline& get(size_t);

void destroy_all();
}
