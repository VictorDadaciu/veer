#pragma once

#include "wrapper.h"

namespace vk
{
class instance;
class context;
class device;
class allocator
{
public:
    _VEER_COMMON_WRAPPER(VmaAllocator, allocator);

    ~allocator() = default;

private:
    friend context;

    allocator(VmaAllocator vk) : m_vk(vk) {}

    unique_ptr<VmaAllocator> m_vk;
};
}
