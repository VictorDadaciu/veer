#pragma once

namespace ve
{
namespace
{
    template <uint16_t D> requires (spl::is_power_of_2(D))
    constexpr std::pair<uint16_t, uint16_t> div(uint32_t n)
    {
        return { n / D, n % D};
    }
}

template <typename T, uint16_t ChunkCapacity> requires (spl::is_power_of_2(ChunkCapacity))
chunks<T, ChunkCapacity>::chunks()
{
    m_chunks.emplace_back(std::move(spl::allocate_aligned_bytes<alignof(T)>(ChunkSize)), 0);
    m_skiplist = std::vector<int64_t>(ChunkCapacity, -1);
}

template <typename T, uint16_t ChunkCapacity> requires (spl::is_power_of_2(ChunkCapacity))
void chunks<T, ChunkCapacity>::clear()
{
    for_each([](T& e){
        std::destroy_at(std::addressof(e));
    });
    for (auto& chunk : m_chunks) chunk.m_count = 0;
    for (int64_t& skip : m_skiplist) skip = -1;
}

template <typename T, uint16_t ChunkCapacity> requires (spl::is_power_of_2(ChunkCapacity))
T* chunks<T, ChunkCapacity>::chunk::operator[](uint16_t i) noexcept
{
    assert(i < ChunkCapacity);
    return reinterpret_cast<T*>(m_data.get()) + i;
}

template <typename T, uint16_t ChunkCapacity> requires (spl::is_power_of_2(ChunkCapacity))
const T* chunks<T, ChunkCapacity>::chunk::operator[](uint16_t i) const noexcept
{
    assert(i < ChunkCapacity);
    return reinterpret_cast<T*>(m_data.get()) + i;
}

template <typename T, uint16_t ChunkCapacity> requires (spl::is_power_of_2(ChunkCapacity))
chunks<T, ChunkCapacity>::insert_return_t chunks<T, ChunkCapacity>::insert() requires (std::is_default_constructible_v<T>)
{
    auto ret = get_first_invalid();
    std::construct_at(ret.first);
    recalculate_skiplist<true>(ret.second);
    return ret;
}

template <typename T, uint16_t ChunkCapacity> requires (spl::is_power_of_2(ChunkCapacity))
chunks<T, ChunkCapacity>::insert_return_t chunks<T, ChunkCapacity>::insert(const T& to_insert) requires (std::is_copy_constructible_v<T>)
{
    auto ret = get_first_invalid();
    std::construct_at(ret.first, to_insert);
    recalculate_skiplist<true>(ret.second);
    return ret;
}

template <typename T, uint16_t ChunkCapacity> requires (spl::is_power_of_2(ChunkCapacity))
chunks<T, ChunkCapacity>::insert_return_t chunks<T, ChunkCapacity>::insert(T&& to_insert) requires (std::is_move_constructible_v<T>)
{
    auto ret = get_first_invalid();
    std::construct_at(ret.first, std::move(to_insert));
    recalculate_skiplist<true>(ret.second);
    return ret;
}

template <typename T, uint16_t ChunkCapacity> requires (spl::is_power_of_2(ChunkCapacity))
template <bool Added>
void chunks<T, ChunkCapacity>::recalculate_skiplist(int64_t i) noexcept
{
    if constexpr (Added)
    {
        int64_t new_skip{};
        do m_skiplist[i--] = new_skip++; while (i > -1 && m_skiplist[i] != 0);
    }
    else
    {
        if (m_skiplist[i + 1] == -1)
        {
            do m_skiplist[i--] = -1; while (i > -1 && m_skiplist[i] != 0);
        }
        else
        {
            int64_t new_skip{m_skiplist[i + 1] + 1};
            do m_skiplist[i--] = new_skip++; while (i > -1 && m_skiplist[i] != 0);
        }
    }
}

template <typename T, uint16_t ChunkCapacity> requires (spl::is_power_of_2(ChunkCapacity))
uint32_t chunks<T, ChunkCapacity>::index(const T& element) const noexcept
{
    const T* address = std::addressof(element);
    for (uint32_t i = 0; i < m_chunks.size(); ++i)
    {
        const T* begin = reinterpret_cast<const T*>(m_chunks[i].m_data.get());
        if (begin <= address && address < begin + ChunkCapacity)
            return address - begin;
    }
    return std::numeric_limits<uint32_t>::max();
}

template <typename T, uint16_t ChunkCapacity> requires (spl::is_power_of_2(ChunkCapacity))
T* chunks<T, ChunkCapacity>::operator[](uint32_t i) noexcept
{
    assert(i < capacity());
    if (m_skiplist[i] != 0) return nullptr;
    auto [chunk_index, internal_index] = div<ChunkCapacity>(i);
    return m_chunks[chunk_index][internal_index];
}

template <typename T, uint16_t ChunkCapacity> requires (spl::is_power_of_2(ChunkCapacity))
const T* chunks<T, ChunkCapacity>::operator[](uint32_t i) const noexcept
{
    assert(i < capacity());
    if (m_skiplist[i] != 0) return nullptr;
    auto [chunk_index, internal_index] = div<ChunkCapacity>(i);
    return m_chunks[chunk_index][internal_index];
}

template <typename T, uint16_t ChunkCapacity> requires (spl::is_power_of_2(ChunkCapacity))
void chunks<T, ChunkCapacity>::erase(uint32_t i)
{
    assert(i < capacity());
    if (!valid(i)) return;
    auto [chunk_index, internal_index] = div<ChunkCapacity>(i);
    std::destroy_at(m_chunks[chunk_index][internal_index]);
    --m_chunks[chunk_index].m_count;
    recalculate_skiplist<false>(i);
}

template <typename T, uint16_t ChunkCapacity> requires (spl::is_power_of_2(ChunkCapacity))
void chunks<T, ChunkCapacity>::for_each(auto&& func)
{
    int64_t i = m_skiplist[0];
    if (i < 0) return;
    while (m_skiplist[i] == 0)
    {
        auto [chunk_index, internal_index] = div<ChunkCapacity>(i);
        func(*m_chunks[chunk_index][internal_index]);
        i = find_first_valid_index(i + 1);
    }
}

template <typename T, uint16_t ChunkCapacity> requires (spl::is_power_of_2(ChunkCapacity))
uint32_t chunks<T, ChunkCapacity>::find_first_valid_index(uint32_t from) const noexcept
{
    return std::max(from, from + static_cast<uint32_t>(m_skiplist[from]));
}

template <typename T, uint16_t ChunkCapacity> requires (spl::is_power_of_2(ChunkCapacity))
uint32_t chunks<T, ChunkCapacity>::find_first_invalid_index(uint32_t from) const noexcept
{
    for (uint16_t i = 0; i < m_chunks.size(); ++i)
    {
        if (m_chunks[i].full())
            continue;
        uint32_t from = i * ChunkCapacity;
        uint32_t to = from + ChunkCapacity;
        for (; from < to; ++from)
            if (m_skiplist[from] != 0)
                return from;
    }
    assert(false);
    return capacity() - ChunkCapacity; // first of last chunk
}

template <typename T, uint16_t ChunkCapacity> requires (spl::is_power_of_2(ChunkCapacity))
chunks<T, ChunkCapacity>::insert_return_t chunks<T, ChunkCapacity>::get_first_invalid(uint32_t from) noexcept
{
    auto i = find_first_invalid_index();
    {
        uint32_t cap = capacity();
        if (i == cap - 1) // literally the last index
        {
            m_chunks.emplace_back(std::move(spl::allocate_aligned_bytes<alignof(T)>(ChunkSize)), 0);
            m_skiplist.resize(cap + ChunkCapacity, -1);
        }
    }
    auto [chunk_index, internal_index] = div<ChunkCapacity>(i);
    return { m_chunks[chunk_index][internal_index], i };
}
}
