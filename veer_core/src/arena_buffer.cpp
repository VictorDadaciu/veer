#include "arena_buffer.h"

#include "chunks.h"

#include <cstring>

namespace ve
{
arena_buffer::arena_buffer(size_t capacity)
{
    m_begin = spl::allocate_aligned_bytes(capacity);
    m_next = m_begin.get();
    m_end = m_begin.get() + capacity;
    
}

arena_buffer::arena_buffer(const arena_buffer& other)
{
    size_t size = other.size();
    size_t capacity = other.capacity();
    m_begin = spl::allocate_aligned_bytes(capacity);
    m_next = m_begin.get() + size;
    m_end = m_begin.get() + capacity;
    memcpy(m_begin.get(), other.m_begin.get(), size);
}

arena_buffer::arena_buffer(arena_buffer&& other) noexcept
    : m_begin(std::move(other.m_begin)), m_next(other.m_next), m_end(other.m_end)
{
    other.m_begin = nullptr;
    other.m_next = nullptr;
    other.m_end = nullptr;
}

arena_buffer& arena_buffer::operator=(const arena_buffer& other)
{
    size_t size = other.size();
    size_t capacity = other.capacity();
    m_begin = std::move(spl::allocate_aligned_bytes(capacity));
    m_next = m_begin.get() + size;
    m_end = m_begin.get() + capacity;
    memcpy(m_begin.get(), other.m_begin.get(), size);
    return *this;
}

arena_buffer& arena_buffer::operator=(arena_buffer&& other) noexcept
{
    m_begin = std::move(other.m_begin);
    m_next = other.m_next;
    m_end = other.m_end;
    other.m_begin = nullptr;
    other.m_next = nullptr;
    other.m_end = nullptr;
    return *this;
}

std::byte* arena_buffer::append(std::byte* data, size_t s, size_t alignment)
{
    return append(const_cast<const std::byte*>(data), s, alignment);
}

std::byte* arena_buffer::append(const std::byte* data, size_t s, size_t alignment)
{
    if (alignment > 0zu)
    {
        alignment = spl::next_power_of_2(alignment);
        std::uintptr_t next_aligned = reinterpret_cast<std::uintptr_t>(m_next);
        next_aligned = (next_aligned + alignment - 1) & -alignment;
        m_next = reinterpret_cast<std::byte*>(next_aligned);
    }
    reserve(size() + s);
    memcpy(m_next, data, s);
    auto ret = m_next;
    m_next += s;
    return ret;
}

void arena_buffer::grow(size_t at_least_to)
{
    size_t new_capacity = 2zu * capacity();
    while (new_capacity < at_least_to) new_capacity *= 2;
    arena_buffer temp(new_capacity);
    temp.append(m_begin.get(), size());
    *this = std::move(temp);
}

void arena_buffer::reserve(size_t at_least)
{
    if (m_begin.get() + at_least > m_end)
        grow(at_least);
}

void arena_buffer::clear()
{
    m_next = m_begin.get();
}
}
