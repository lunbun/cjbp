#pragma once

#include <cstdint>

#include "inline.h"

namespace cjbp {

enum class [[nodiscard]] Result : uint8_t { kOk = 0, kErrEOF, kErrMemory, kErrCorrupt, kErrFileNotFound, kErrFilesystem, kErrUnimplemented };

#define CJBP_RET_IF_ERR(expr)       \
    do {                            \
        Result _result = (expr);    \
        if (_result != Result::kOk) \
            return _result;         \
    } while (0)

inline const char *ResultToString(Result result) {
    switch (result) {
        case Result::kOk: return "Ok";
        case Result::kErrEOF: return "Error EOF";
        case Result::kErrMemory: return "Error Memory";
        case Result::kErrCorrupt: return "Error Corrupt";
        case Result::kErrFileNotFound: return "Error File Not Found";
        case Result::kErrFilesystem: return "Error Filesystem";
        case Result::kErrUnimplemented: return "Error Unimplemented";
        default: return "Unknown Result";
    }
}

using u1 = uint8_t;
using u2 = uint16_t;
using u4 = uint32_t;

// Big endian binary input stream
//
// NB: InputStream provides methods that may take references to the underlying data.
//  The caller must ensure that the underlying data is appropriately valid.
class InputStream {
public:
    InputStream(const u1 *data, const u1 *end) : cur_(data), end_(end) { }

    Result PeekU1(u1 &out) const;

    Result NextU1(u1 &out);
    Result NextU2(u2 &out);
    Result NextU4(u4 &out);

    // Returns a reference to the next `length` bytes in the stream.
    Result NextBytes(size_t length, const u1 *&out);

private:
    const u1 *cur_;
    const u1 *end_;
};

CJBP_INLINE Result InputStream::PeekU1(u1 &out) const {
    if (cur_ + 1 > end_)
        return Result::kErrEOF;
    out = *cur_;
    return Result::kOk;
}

CJBP_INLINE Result InputStream::NextU1(u1 &out) {
    if (cur_ + 1 > end_)
        return Result::kErrEOF;
    out = *(cur_++);
    return Result::kOk;
}

CJBP_INLINE Result InputStream::NextU2(u2 &out) {
    if (cur_ + 2 > end_)
        return Result::kErrEOF;
    out = static_cast<u2>(cur_[0]) << 8 | cur_[1];
    cur_ += 2;
    return Result::kOk;
}

CJBP_INLINE Result InputStream::NextU4(u4 &out) {
    if (cur_ + 4 > end_)
        return Result::kErrEOF;
    out = static_cast<u4>(cur_[0]) << 24 | static_cast<u4>(cur_[1]) << 16 | static_cast<u4>(cur_[2]) << 8 | cur_[3];
    cur_ += 4;
    return Result::kOk;
}

CJBP_INLINE Result InputStream::NextBytes(size_t length, const u1 *&out) {
    if (cur_ + length > end_)
        return Result::kErrEOF;
    out = cur_;
    cur_ += length;
    return Result::kOk;
}

}  // namespace cjbp
