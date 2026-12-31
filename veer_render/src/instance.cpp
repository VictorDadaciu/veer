#include "internal/vk/instance.h"

#include <veer_core/log.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

#include <vector>

namespace
{
using namespace ve;

const std::vector<const char*> validation_layers = {
    "VK_LAYER_KHRONOS_validation"
};

VkDebugUtilsMessengerEXT debug_messenger;

bool check_validation_layer_support()
{
    uint32_t layer_count;
    vkEnumerateInstanceLayerProperties(&layer_count, nullptr);
    std::vector<VkLayerProperties> available_layers(layer_count);
    vkEnumerateInstanceLayerProperties(&layer_count, available_layers.data());

    for (const char* layer_name : validation_layers)
    {
        bool layer_found{};
        for (const auto& layer_props : available_layers)
        {
            if (strcmp(layer_name, layer_props.layerName) == 0)
            {
                layer_found = true;
                break;
            }
        }

        if (!layer_found)
        {
            warn("Validation layer support not found");
            return false;
        }
    }
    return true;
}

std::vector<const char*> get_required_extensions(bool debugging)
{
    uint32_t sdl_extension_count = 0;
    const char* const* sdl_extensions{SDL_Vulkan_GetInstanceExtensions(&sdl_extension_count)};
    std::vector<const char*> extensions(sdl_extensions, sdl_extensions + sdl_extension_count);
    if (debugging)
        extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    return extensions;
}

const char* severity_as_string(VkDebugUtilsMessageSeverityFlagBitsEXT severity)
{
    if (severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
        return "ERROR";
    if (severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT)
        return "WARNING";
    if (severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT)
        return "INFO";
    return "VERBOSE";
}

VKAPI_ATTR VkBool32 VKAPI_CALL debug_callback(VkDebugUtilsMessageSeverityFlagBitsEXT msg_severity, VkDebugUtilsMessageTypeFlagsEXT msg_type, const VkDebugUtilsMessengerCallbackDataEXT* callback_data, void*)
{
    if (msg_severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT && msg_type & VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT)
        debug("VULKAN VALIDATION {}: \n\n{}\n", severity_as_string(msg_severity), callback_data->pMessage);
    return VK_FALSE;
}

VkDebugUtilsMessengerCreateInfoEXT debug_utils_messenger_create_info() noexcept
{
    return {
        .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
        .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
                            VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                            VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
        .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                        VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                        VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
        .pfnUserCallback = debug_callback
    };
}

VkResult create_debug_utils_messenger(VkInstance instance)
{
    VkDebugUtilsMessengerCreateInfoEXT create_info{debug_utils_messenger_create_info()};
    auto func = (PFN_vkCreateDebugUtilsMessengerEXT) vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT");
    if (func) return func(instance, &create_info, nullptr, &debug_messenger);
    else return VK_ERROR_EXTENSION_NOT_PRESENT;
}

void destroy_debug_utils_messenger(VkInstance instance)
{
    auto func = (PFN_vkDestroyDebugUtilsMessengerEXT) vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT");
    if (func) func(instance, debug_messenger, nullptr);
}
}

namespace vk
{
instance_builder& instance_builder::set_name(const char* name) { m_name = name; return *this; }
instance_builder& instance_builder::enable_debugging(bool debugging) noexcept { m_debugging = debugging; return *this; }

ve::expect<instance> instance_builder::build()
{
    VkApplicationInfo app_info{
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName = m_name.c_str(),
        .apiVersion = VK_API_VERSION_1_3
    };

    auto extensions{get_required_extensions(m_debugging)};
    extensions.push_back(VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME);
    VkInstanceCreateInfo instance_create_info{
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo = &app_info,
        .enabledExtensionCount = static_cast<uint32_t>(extensions.size()),
        .ppEnabledExtensionNames = extensions.data()
    };

    auto debug_create_info = debug_utils_messenger_create_info();
    if (m_debugging && check_validation_layer_support())
    {
        instance_create_info.enabledLayerCount = static_cast<uint32_t>(validation_layers.size());
        instance_create_info.ppEnabledLayerNames = validation_layers.data();
        instance_create_info.pNext = &debug_create_info;
    }

    VkInstance vk;
    if (LEGACY_FAILED(vkCreateInstance(&instance_create_info, nullptr, &vk)))
        return std::unexpected(error(error_code::initialization, "Failed to initialize Vulkan instance"));
    vk::instance ret(vk);

    if (m_debugging && LEGACY_FAILED(create_debug_utils_messenger(ret)))
    {
        error("Failed to create validation layer messenger");
        m_debugging = false;
    }
    ret.m_debugging = m_debugging;

    uint32_t device_count{0};
    if (LEGACY_FAILED(vkEnumeratePhysicalDevices(ret, &device_count, nullptr)))
        return std::unexpected(error(error_code::initialization, "Failed to enumerate pyhysical devices"));
    std::vector<VkPhysicalDevice> devices(device_count);
    if (LEGACY_FAILED(vkEnumeratePhysicalDevices(ret, &device_count, devices.data())))
        return std::unexpected(error(error_code::initialization, "Failed to enumerate pyhysical devices"));

    ret.m_devices.reserve(device_count);
    for (const auto& device : devices)
    {
        VkPhysicalDeviceProperties2 props{
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2
        };
        vkGetPhysicalDeviceProperties2(device, &props);

        VkPhysicalDeviceVulkan13Features vk13_features{
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES
        };
        VkPhysicalDeviceVulkan12Features vk12_features{
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
            .pNext = &vk13_features
        };
        VkPhysicalDeviceVulkan11Features vk11_features{
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,
            .pNext = &vk12_features
        };
        VkPhysicalDeviceFeatures2 vk_features2{
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
            .pNext = &vk11_features
        };
        vkGetPhysicalDeviceFeatures2(device, &vk_features2);
        ret.m_devices.push_back({device, ret, props, vk_features2});
    }

    for (auto& device : ret.m_devices)
    {
        uint32_t family_count{0};
        vkGetPhysicalDeviceQueueFamilyProperties2(device, &family_count, nullptr);
        std::vector<VkQueueFamilyProperties2> family_props(family_count);
        vkGetPhysicalDeviceQueueFamilyProperties2(device, &family_count, family_props.data());
        device.m_families.reserve(family_count);
        size_t i{};
        for (const auto& prop : family_props)
            device.m_families.push_back({prop, device, i++});
    }
    return ret;
}

instance::~instance()
{
    if (m_debugging) destroy_debug_utils_messenger(m_vk);
}
}
