#pragma once

#include "vk_ptr.h"

#include <veer_core/error_code.h>
#include <veer_core/utils.h>

#include <array>
#include <string>
#include <vector>

namespace ve
{
struct vk_shader_module : public vk_unique_ptr<VkShaderModule>
{
    VEER_DECLARE_NO_COPY(vk_shader_module);
    vk_shader_module(vk_shader_module&& other) = default;
    vk_shader_module& operator=(vk_shader_module&&) = default;

    error_code init(const std::string&);
    using vk_unique_ptr<VkShaderModule>::destroy;
};

struct vk_pipeline : vk_unique_ptr<VkPipeline>
{
    error_code init(const std::string&, VkShaderStageFlags);
    error_code init(const vk_shader_module&, VkShaderStageFlags);
    
    void destroy();

    vk_unique_ptr<VkPipelineLayout> layout{};
};
}
