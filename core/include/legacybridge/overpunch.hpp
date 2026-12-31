#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include "legacybridge/types.hpp"

namespace legacybridge {

struct OverpunchResult {
    bool ok = false;
    std::int64_t scaled_value = 0;  // Exact fixed-point value (scale = kWeightScale)
    bool is_negative_zero = false;  // True only when magnitude is 0 and sign is negative (e.g. "000000}")
    std::optional<ErrorCode> error;
    std::size_t relative_offset = 0;  // Offset inside the 7-byte weight slice where error occurred
};

// Decodes a 7-byte ASCII-transcoded trailing signed zoned-decimal field (PIC S9(5)V99).
// - Operates on raw bytes (no null-termination assumptions, no signed-char UB).
// - Rejects plain unsigned ASCII digits '0'..'9' in byte 6 (V1 strict mode).
// - Never throws; returns explicit ErrorCode + relative byte offset on failure.
OverpunchResult decode_trailing_overpunch(std::span<const std::byte> field) noexcept;

}  // namespace legacybridge
