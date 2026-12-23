#pragma once

#include "utils.h"

#include <spiel/utils.h>

#include <vector>

namespace ve
{
// TODO: test
template <typename T, uint16_t ChunkCapacity = 32u> requires (spl::is_power_of_2(ChunkCapacity))
class chunks
{
    struct chunk
    {
        T* operator[](uint16_t) noexcept;
        const T* operator[](uint16_t) const noexcept;

        bool empty() const noexcept { return m_count == 0; }
        bool full()  const noexcept { return m_count == ChunkCapacity; }

        spl::aligned_bytes m_data{};
        uint16_t m_count{};
    }; 

public:
    inline static constexpr size_t ChunkSize = ChunkCapacity * sizeof(T);

    using insert_return_t = typename std::pair<T*, uint32_t>;

    chunks();
    chunks(const chunks&) = delete;
    chunks(chunks&&) noexcept = default;

    chunks& operator=(const chunks&) = delete;
    chunks& operator=(chunks&&) noexcept = default;

    ~chunks() { clear(); };

    void clear();

    uint32_t capacity() const noexcept { return m_chunks.size() * ChunkCapacity; };

    [[nodiscard]] insert_return_t insert() requires (std::is_default_constructible_v<T>);
    [[nodiscard]] insert_return_t insert(const T&) requires (std::is_copy_constructible_v<T>);
    [[nodiscard]] insert_return_t insert(T&&) requires (std::is_move_constructible_v<T>);

    void erase(uint32_t);
    void erase(const T& e) { erase(index(e)); };
    void erase(const T* e) { assert(e); erase(*e); };

    T* operator[](uint32_t) noexcept;
    const T* operator[](uint32_t) const noexcept;

    void for_each(auto&&);

    uint32_t index(const T&) const noexcept;
    uint32_t index(const T* e) const noexcept { assert(e); return index(*e); };

    bool valid(uint32_t i) const noexcept { assert(i < capacity()); return m_skiplist[i] == 0; };
    bool valid(const T& e) const noexcept { return valid(index(e)); };
    bool valid(const T* e) const noexcept { assert(e); return valid(*e); };

private:
    template <bool Added>
    void recalculate_skiplist(int64_t) noexcept;
    insert_return_t get_first_invalid(uint32_t=0zu) noexcept;
    uint32_t find_first_invalid_index(uint32_t=0zu) const noexcept;
    uint32_t find_first_valid_index(uint32_t=0zu) const noexcept;

    std::vector<chunk> m_chunks{};
    std::vector<int64_t> m_skiplist{};
};
}

#include "detail/chunks.inl"
