#pragma once

#include <cstdint>

namespace cjbp {

enum class [[nodiscard]] Result : uint8_t { kOk = 0, kErrEOF, kErrMemory, kErrCorrupt, kErrFileNotFound, kErrUnimplemented };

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
        case Result::kErrUnimplemented: return "Error Unimplemented";
        default: return "Unknown Result";
    }
}

using u1 = uint8_t;
using u2 = uint16_t;
using u4 = uint32_t;

}  // namespace cjbp
