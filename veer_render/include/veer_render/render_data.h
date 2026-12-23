#pragma once

#include "static_storage_buffer.h"

#include <array>

#include <glm/glm.hpp>

namespace ve
{
namespace detail
{
    struct frame_data
    {
        error_code init(size_t);
        void destroy();
        
        static_storage_buffer<glm::mat4> matrices{};
        static_storage_buffer<uint32_t> tex_indices{};
    };
}

class render_data
{
public:
    _VEER_SINGLETON(render_data);

    error_code init(size_t = 1024zu);
    void destroy();

    VkDeviceAddress mat_address() const noexcept;
    VkDeviceAddress tex_address() const noexcept;
    VkDeviceAddress add_mat(const glm::mat4&);
    VkDeviceAddress add_tex(uint32_t);

    void reset();
    void commit();
    
private:
    detail::frame_data& current() noexcept;
    const detail::frame_data& current() const noexcept;

    std::array<detail::frame_data, vk::frames_in_flight> frames;
};
}
