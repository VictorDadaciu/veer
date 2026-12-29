#include "vk_pipeline.h"

#include "shader.h"
#include "vk_context.h"

#include <veer_core/log.h>

#include <glm/glm.hpp>

#include <slang/slang.h>
#include <slang/slang-com-ptr.h>

namespace ve
{
error_code vk_shader_module::init(const std::string& code)
{
    VkShaderModuleCreateInfo shader_module_create_info{
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = static_cast<uint32_t>(code.size()),
        .pCode = reinterpret_cast<const uint32_t*>(code.c_str())
    };
    if (LEGACY_FAILED(vkCreateShaderModule(vk_context::get().device, &shader_module_create_info, nullptr, &vk)))
        return error(error_code::initialization, "Failed to create vulkan shader module");

    return error_code::success;
}

error_code vk_pipeline::init(const std::string& code, VkShaderStageFlags stages)
{
    vk_shader_module SAFE_INIT(module, code);
    SAFE_CALL(init(module, stages));
    return error_code::success;
}

error_code vk_pipeline::init(const vk_shader_module& module, VkShaderStageFlags stages)
{
    VkPushConstantRange ranges[] = {
        {
            .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
            .size = 2 * sizeof(VkDeviceAddress)
        }
    };

    VkPipelineLayoutCreateInfo pipeline_layout_create_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = 1,
        .pSetLayouts = vk_context::get().texture_array_desc_set_layout.read(),
        .pushConstantRangeCount = 1,
        .pPushConstantRanges = ranges
    };
    
    if (LEGACY_FAILED(vkCreatePipelineLayout(vk_context::get().device, &pipeline_layout_create_info, nullptr, layout.write())))
        return error(error_code::initialization, "Failed to initialize pipeline layout");

    const VkVertexInputBindingDescription bindings[] = {
        {
            .binding = 0, // POSITION
            .stride = sizeof(glm::vec3),
            .inputRate = VK_VERTEX_INPUT_RATE_VERTEX
        },
        {
            .binding = 1, // NORMAL
            .stride = sizeof(glm::vec3),
            .inputRate = VK_VERTEX_INPUT_RATE_VERTEX
        },
        {
            .binding = 2, // UV
            .stride = sizeof(glm::vec2),
            .inputRate = VK_VERTEX_INPUT_RATE_VERTEX
        }
    };

    const VkVertexInputAttributeDescription attributes[] = {
        {
            .location = 0,
            .binding = 0,
            .format = VK_FORMAT_R32G32B32_SFLOAT,
            .offset = 0
        },
        {
            .location = 1,
            .binding = 1,
            .format = VK_FORMAT_R32G32B32_SFLOAT,
            .offset = 0
        },
        {
            .location = 2,
            .binding = 2,
            .format = VK_FORMAT_R32G32_SFLOAT,
            .offset = 0
        }
    };

    VkPipelineVertexInputStateCreateInfo vertex_input_state{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .vertexBindingDescriptionCount = 3,
        .pVertexBindingDescriptions = bindings,
        .vertexAttributeDescriptionCount = 3,
        .pVertexAttributeDescriptions = attributes
    };

    VkPipelineInputAssemblyStateCreateInfo input_assembly_state{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST
    };

    VkPipelineViewportStateCreateInfo viewport_state{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .viewportCount = 1,
        .scissorCount = 1
    };
    const VkDynamicState dynamic_states[] { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
    VkPipelineDynamicStateCreateInfo dynamic_state{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
        .dynamicStateCount = 2,
        .pDynamicStates = dynamic_states
    };

    VkPipelineDepthStencilStateCreateInfo depth_stencil_state {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
        .depthTestEnable = VK_TRUE,
        .depthWriteEnable = VK_TRUE,
        .depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL
    };

    VkFormat color_format = VK_FORMAT_B8G8R8A8_SRGB;
    VkPipelineRenderingCreateInfo rendering_create_info{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
        .depthAttachmentFormat = VK_FORMAT_D32_SFLOAT_S8_UINT // swapchain depth format
    };
    if (stages & VK_SHADER_STAGE_FRAGMENT_BIT)
    {
        rendering_create_info.colorAttachmentCount = 1;
        rendering_create_info.pColorAttachmentFormats = &color_format; // swapchain image format
    }

    VkPipelineColorBlendAttachmentState blend_attachment{
        .colorWriteMask = 0xF
    };
    VkPipelineColorBlendStateCreateInfo color_blend_state{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .attachmentCount = 1,
        .pAttachments = &blend_attachment
    };
    VkPipelineRasterizationStateCreateInfo rasterization_state{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .cullMode = VK_CULL_MODE_BACK_BIT,
        .lineWidth = 1.0f
    };
    if (stages & VK_SHADER_STAGE_FRAGMENT_BIT)
        rasterization_state.cullMode = VK_CULL_MODE_FRONT_BIT;

    VkPipelineMultisampleStateCreateInfo multisample_state{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT
    };

    std::vector<VkPipelineShaderStageCreateInfo> stage_infos;
    if (stages & VK_SHADER_STAGE_VERTEX_BIT)
        stage_infos.push_back({
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_VERTEX_BIT,
            .module = module,
            .pName = "main"
        });
    if (stages & VK_SHADER_STAGE_FRAGMENT_BIT)
        stage_infos.push_back({
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
            .module = module,
            .pName = "main"
        });

    VkGraphicsPipelineCreateInfo pipeline_create_info{
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .pNext = &rendering_create_info,
        .stageCount = static_cast<uint32_t>(stage_infos.size()),
        .pStages = stage_infos.data(),
        .pVertexInputState = &vertex_input_state,
        .pInputAssemblyState = &input_assembly_state,
        .pViewportState = &viewport_state,
        .pRasterizationState = &rasterization_state,
        .pMultisampleState = &multisample_state,
        .pDepthStencilState = &depth_stencil_state,
        .pColorBlendState = &color_blend_state,
        .pDynamicState = &dynamic_state,
        .layout = layout
    };
    if (LEGACY_FAILED(vkCreateGraphicsPipelines(vk_context::get().device, VK_NULL_HANDLE, 1, &pipeline_create_info, nullptr, &vk)))
        return error(error_code::initialization, "Failed to create graphics pipeline");
    return error_code::success;
}

void vk_pipeline::destroy()
{
    layout.destroy();
    vk_unique_ptr<VkPipeline>::destroy();
}
}
