#pragma once

#include "vk_image.h"

#include <veer_core/error_code.h>
#include <veer_core/utils.h>

#include <vulkan/vulkan.h>

#include <cstdint>

namespace ve
{
struct asset_manager;
class staging_buffer_async;

struct texture : public vk_sampled_image
{
    error_code init();
    using vk_sampled_image::destroy;

private:
    friend asset_manager;
    friend staging_buffer_async;

    size_t m_index_diff{};
};
}
