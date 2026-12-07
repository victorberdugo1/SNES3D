#pragma once

#include <cstddef>
#include <cstdint>

constexpr uint64_t kHashBasis = 14695981039346656037ull;

inline uint64_t hashBytes(const void* data, size_t size, uint64_t hash = kHashBasis)
{
    const auto* bytes = static_cast<const uint8_t*>(data);
    for (size_t i = 0; i < size; ++i)
        hash = (hash ^ bytes[i]) * 1099511628211ull;
    return hash;
}
