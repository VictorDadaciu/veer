#pragma once

#include <vulkan/vulkan.h>

#include <vk_mem_alloc.h>

#include <cassert>
#include <cstdint>
#include <type_traits>
#include <utility>

class SDL_Window;
namespace vk
{
void destroy(VkInstance);
void destroy(VkDevice);
void destroy(VmaAllocator);
void destroy(VkDescriptorSetLayout);
void destroy(VkDescriptorPool);
void destroy(VkImageView);
void destroy(VkSurfaceKHR);
void destroy(VkSwapchainKHR);
void destroy(VkFence);
void destroy(VkSemaphore);
void destroy(SDL_Window*);
void destroy(VkSampler);
void destroy(VkCommandPool);
void destroy(VkBuffer, VmaAllocation);
void destroy(VkImage, VmaAllocation);
void destroy(VkShaderModule);
void destroy(VkPipelineLayout);
void destroy(VkPipeline);

template<typename VkRes>
    requires (std::is_pointer_v<VkRes>)
class wrapper
{
public:
    wrapper(VkRes ptr = nullptr) noexcept : vk(ptr) {}
    wrapper(const wrapper& other) noexcept : vk(other.vk) {}
    wrapper(wrapper&& other) noexcept : vk(other.vk) { other.vk = nullptr; }

    wrapper& operator=(VkRes ptr) noexcept
    {
        this->vk = ptr;
        return *this;
    }

    wrapper& operator=(const wrapper& other) noexcept
    {
        this->vk = other.vk;
        return *this;
    }

    wrapper& operator=(wrapper&& other) noexcept
    {
        this->vk = other.vk;
        other.vk = nullptr;
        return *this;
    }

    friend bool operator==(const wrapper& a, const wrapper& b) noexcept { return a.vk == b.vk; }
    friend bool operator==(const wrapper& a, VkRes b) noexcept { return a.vk == b; }
    friend bool operator==(const wrapper& a, nullptr_t b) noexcept { return a.vk == b; }

    ~wrapper() = default;

    operator VkRes() noexcept { return this->vk; }
    operator const VkRes() const noexcept { return this->vk; }
    VkRes operator*() noexcept { return this->vk; }
    const VkRes operator*() const noexcept { return this->vk; }
    VkRes* operator&() noexcept { return &this->vk; }
    const VkRes* operator&() const noexcept { return &this->vk; }

    operator bool() const noexcept { return vk; }

protected:
    VkRes vk{};
};

template<typename VkRes>
    requires (std::is_pointer_v<VkRes>)
class unique_ptr : public wrapper<VkRes>
{
public:
    unique_ptr(VkRes ptr=nullptr) noexcept : wrapper<VkRes>(ptr) {}
    unique_ptr(const wrapper<VkRes>& other) = delete;
    unique_ptr(wrapper<VkRes>&& other) noexcept : wrapper<VkRes>(std::move(other)) {}
    unique_ptr(unique_ptr<VkRes>&& other) noexcept : wrapper<VkRes>(std::move(other)) {}

    unique_ptr& operator=(VkRes ptr) = delete;
    unique_ptr& operator=(const wrapper<VkRes>& other) = delete;
    unique_ptr& operator=(const unique_ptr<VkRes>& other) = delete;

    unique_ptr& operator=(wrapper<VkRes>&& other) noexcept
    {
        wrapper<VkRes>::operator=(std::move(other));
        return *this;
    }

    unique_ptr& operator=(unique_ptr<VkRes>&& other) noexcept
    {
        wrapper<VkRes>::operator=(std::move(other));
        return *this;
    }

    friend bool operator==(const unique_ptr& a, const unique_ptr& b) noexcept { return a.vk == b.vk; }
    friend bool operator==(const unique_ptr& a, VkRes b) noexcept { return a.vk == b; }
    friend bool operator==(const unique_ptr& a, nullptr_t b) noexcept { return a.vk == b; }

    void reset(VkRes other = nullptr)
    {
        if (!this->vk) return;
        destroy(this->vk);
        this->vk = other;
    }

    ~unique_ptr() { reset(); }
};

template<typename VkRes>
    requires (std::is_pointer_v<VkRes>)
class allocated_ptr : public wrapper<VkRes>
{
public:
    allocated_ptr(VkRes ptr=nullptr, VmaAllocation allocation=nullptr) noexcept : wrapper<VkRes>(ptr), alloc(allocation)
    {
        assert((this->vk == nullptr) == (alloc == nullptr));
    }
    allocated_ptr(const wrapper<VkRes>& other) = delete;
    allocated_ptr(wrapper<VkRes>&& other) = delete;
    allocated_ptr(allocated_ptr<VkRes>&& other) noexcept : wrapper<VkRes>(std::move(other)), alloc(std::move(other.alloc)) {}

    allocated_ptr& operator=(VkRes ptr) = delete;
    allocated_ptr& operator=(const wrapper<VkRes>& other) = delete;
    allocated_ptr& operator=(wrapper<VkRes>&& other) = delete;

    allocated_ptr& operator=(allocated_ptr<VkRes>&& other) noexcept
    {
        wrapper<VkRes>::operator=(std::move(other));
        alloc = std::move(other.alloc);
        return *this;
    }

    friend bool operator==(const allocated_ptr& a, const allocated_ptr& b) noexcept { return a.vk == b.vk; }
    friend bool operator==(const allocated_ptr& a, VkRes b) noexcept { return a.vk == b; }
    friend bool operator==(const allocated_ptr& a, nullptr_t b) noexcept { return a.vk == b; }

    wrapper<VmaAllocation>& allocation() noexcept { return alloc; }
    const wrapper<VmaAllocation>& allocation() const noexcept { return alloc; }

    void reset(VkRes other = nullptr, VmaAllocation other_alloc = nullptr)
    {
        if (!this->vk) return;
        destroy(this->vk, alloc);
        this->vk = other;
        alloc = other_alloc;
        assert((this->vk == nullptr) == (alloc == nullptr));
    }

    ~allocated_ptr() { reset(); }

protected:
    wrapper<VmaAllocation> alloc{};
};
}

#define _VEER_COMMON_WRAPPER(vk_type, veer_type)                                                                        \
    veer_type(const vk::veer_type&) = delete;                                                                           \
    veer_type(vk::veer_type&&) = default;                                                                               \
    vk::veer_type& operator=(const veer_type&) = delete;                                                                \
    vk::veer_type& operator=(veer_type&&) = default;                                                                    \
    operator vk_type() noexcept { return m_vk; }                                                                        \
    operator const vk_type() const noexcept { return m_vk; }                                                            \
    vk_type operator*() noexcept { return m_vk; }                                                                       \
    const vk_type operator*() const noexcept  { return m_vk; }                                                          \
    vk_type* operator&() noexcept { return &m_vk; }                                                                     \
    const vk_type* operator&() const noexcept { return &m_vk; }                                                         \
    operator bool() const noexcept { return m_vk; }                                                                     \
    friend bool operator==(const vk::veer_type& a, const vk::veer_type& b) noexcept { return a.m_vk == b.m_vk; }
