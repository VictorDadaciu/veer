#pragma once

#include <spiel/utils.h>

#include <cstddef>

namespace ve
{

// TODO: test
class arena_buffer
{
public:
    arena_buffer(size_t=1024);
    arena_buffer(const arena_buffer&);
    arena_buffer(arena_buffer&&) noexcept;

    arena_buffer& operator=(const arena_buffer&);
    arena_buffer& operator=(arena_buffer&&) noexcept;

    ~arena_buffer() = default;

    std::byte* append(std::byte*, size_t, size_t=0zu);
    std::byte* append(const std::byte*, size_t, size_t=0zu);

    void reserve(size_t);
    void clear();

    std::byte* begin() noexcept { return m_begin.get(); }
    const std::byte* begin() const noexcept { return m_begin.get(); }
    size_t size() const noexcept { return static_cast<size_t>(m_next - m_begin.get()); }
    size_t capacity() const noexcept { return static_cast<size_t>(m_end - m_begin.get()); }
    bool empty() const noexcept { return size() == 0zu; }

private:
    void grow(size_t);

    spl::aligned_bytes m_begin{};
    std::byte* m_next{};
    std::byte* m_end{};
};
}
