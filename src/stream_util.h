// Utilities for reading streams in a big-endian format.

#pragma once

#include <cstdint>
#include <istream>
#include <variant>

#include "cjbp/endian_util.h"
#include "cjbp/inline.h"
#include "cjbp/types.h"

namespace cjbp {

template<typename T>
CJBP_INLINE Result ReadBigEndian(std::istream &s, T &out) {
    if constexpr (std::is_integral_v<T> && std::is_unsigned_v<T>) {
        T value;
        s.read(reinterpret_cast<char *>(&value), sizeof(T));

        if (s.fail()) {
            return Result::kErrEOF;
        }
        out = byteswap(value);
        return Result::kOk;
    } else if constexpr (sizeof(T) == sizeof(uint8_t)) {
        return ReadBigEndian<uint8_t>(s, reinterpret_cast<uint8_t &>(out));
    } else if constexpr (sizeof(T) == sizeof(uint16_t)) {
        return ReadBigEndian<uint16_t>(s, reinterpret_cast<uint16_t &>(out));
    } else if constexpr (sizeof(T) == sizeof(uint32_t)) {
        return ReadBigEndian<uint32_t>(s, reinterpret_cast<uint32_t &>(out));
    } else if constexpr (sizeof(T) == sizeof(uint64_t)) {
        return ReadBigEndian<uint64_t>(s, reinterpret_cast<uint64_t &>(out));
    } else {
        static_assert(false, "ReadBigEndian: Unsupported type");
        __builtin_unreachable();
    }
}

}  // namespace cjbp
