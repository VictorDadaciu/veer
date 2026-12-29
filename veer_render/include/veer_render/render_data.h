#pragma once

#include "shadow_map.h"
#include "static_storage_buffer.h"

#include <array>

#include <glm/glm.hpp>

namespace ve
{
struct camera_data
{
    glm::mat4 proj;
    glm::mat4 view;
};

struct instance_data
{
    glm::mat4 transform;
    uint32_t albedo;
};

namespace detail
{
    struct frame_data
    {
        error_code init(size_t);
        void destroy();
        
        static_storage_buffer<camera_data> cameras{};
        static_storage_buffer<instance_data> instances{};
    };
}

class render_data
{
public:
    _VEER_SINGLETON(render_data);

    error_code init(size_t = 1024zu);
    void destroy();

    VkDeviceAddress add(const camera_data&);
    VkDeviceAddress add(const instance_data&);

    void reset();
    void commit();
    
    shadow_map shadow;

private:
    detail::frame_data& current() noexcept;
    const detail::frame_data& current() const noexcept;

    std::array<detail::frame_data, vk::frames_in_flight> frames;
};
}
