#include "legacybridge/overpunch.hpp"

namespace legacybridge {
namespace {

struct OverpunchDigit {
    std::int64_t digit;
    bool negative;
};

[[maybe_unused]] std::optional<OverpunchDigit> decode_overpunch_byte(std::byte raw_byte) noexcept {
    const auto b = static_cast<unsigned char>(raw_byte);

    // Positive
    if (b == '{') {
        return OverpunchDigit{0, false};
    }
    if (b >= 'A' && b <= 'I') {
        return OverpunchDigit{static_cast<std::int64_t>(b - 'A' + 1), false};
    }

    // Negative
    if (b == '}') {
        return OverpunchDigit{0, true};
    }
    if (b >= 'J' && b <= 'R') {
        return OverpunchDigit{static_cast<std::int64_t>(b - 'J' + 1), true};
    }

    return std::nullopt;
}

}  // namespace

OverpunchResult decode_trailing_overpunch(std::span<const std::byte> field) noexcept {
    // TODO 2: Implement the full deterministic decoder with zero UB and zero silent truncation:
    //   1. If field.size() != kWeightFieldLength, fail with ErrorCode::InvalidWeightLength
    //      and relative_offset = field.size().
    //   2. For i in [0, kWeightFieldLength - 1): validate raw byte is ASCII '0'..'9' (0x30..0x39).
    //      On failure, return ErrorCode::InvalidWeightDigit with relative_offset = i.
    //      Accumulate magnitude into std::int64_t.
    //   3. Call decode_overpunch_byte(field[kWeightFieldLength - 1]).
    //      On std::nullopt, return ErrorCode::InvalidOverpunch with relative_offset = kWeightFieldLength - 1.
    //   4. Combine magnitude * 10 + last.digit.
    //      If last.negative and value == 0 -> return ok=true, scaled_value=0, is_negative_zero=true.
    //      If last.negative and value > 0  -> return ok=true, scaled_value=-value, is_negative_zero=false.
    //      Otherwise                       -> return ok=true, scaled_value=value, is_negative_zero=false.
    (void)field;
    return OverpunchResult{
        .ok = false,
        .scaled_value = 0,
        .is_negative_zero = false,
        .error = ErrorCode::InvalidOverpunch,
        .relative_offset = 0,
    };
}

}  // namespace legacybridge
