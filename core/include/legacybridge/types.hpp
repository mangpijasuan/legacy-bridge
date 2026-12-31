#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace legacybridge {

inline constexpr std::size_t kNominalRecordBytes = 44;
inline constexpr std::size_t kWeightFieldOffset = 25;
inline constexpr std::size_t kWeightFieldLength = 7;
inline constexpr int kWeightScale = 2;

enum class ErrorCode {
    EmptyRecord,
    RecordTruncated,
    RecordOversized,
    InvalidTerminator,
    InvalidRecordType,
    InvalidTrackingId,
    InvalidDate,
    InvalidTime,
    InvalidWeightLength,
    InvalidWeightDigit,
    InvalidOverpunch,
    InvalidUnit,
    InvalidHub,
    InvalidSequence,
};

enum class WarningCode {
    NegativeWeight,
    NegativeZero,
};

enum class Unit {
    Kgs,
    Lbs,
};

enum class Terminator {
    Crlf,
    Lf,
    Eof,
};

enum class ParseStatus {
    Ok,
    Quarantine,
};

struct ErrorDetail {
    ErrorCode code;
    std::optional<std::string_view> field;
    std::size_t byte_offset = 0;
};

struct WarningDetail {
    WarningCode code;
    std::string_view field;
    std::size_t byte_offset = 0;
};

struct TelemetryRecord {
    std::string record_type;
    std::string tracking_id;
    std::string date;          // ISO-8601 YYYY-MM-DD
    std::string time;          // HH:MM:SS (UTC assumed in V1)
    std::int64_t weight_scaled = 0;
    int weight_scale = kWeightScale;
    Unit unit = Unit::Kgs;
    std::string hub;
    std::uint16_t sequence = 0;
};

struct ParseResult {
    ParseStatus status = ParseStatus::Quarantine;
    std::optional<TelemetryRecord> record;
    std::vector<WarningDetail> warnings;
    std::vector<ErrorDetail> errors;
};

constexpr std::string_view to_string(ErrorCode code) noexcept {
    switch (code) {
        case ErrorCode::EmptyRecord:         return "EMPTY_RECORD";
        case ErrorCode::RecordTruncated:     return "RECORD_TRUNCATED";
        case ErrorCode::RecordOversized:     return "RECORD_OVERSIZED";
        case ErrorCode::InvalidTerminator:   return "INVALID_TERMINATOR";
        case ErrorCode::InvalidRecordType:   return "INVALID_RECORD_TYPE";
        case ErrorCode::InvalidTrackingId:   return "INVALID_TRACKING_ID";
        case ErrorCode::InvalidDate:         return "INVALID_DATE";
        case ErrorCode::InvalidTime:         return "INVALID_TIME";
        case ErrorCode::InvalidWeightLength: return "INVALID_WEIGHT_LENGTH";
        case ErrorCode::InvalidWeightDigit:  return "INVALID_WEIGHT_DIGIT";
        case ErrorCode::InvalidOverpunch:    return "INVALID_OVERPUNCH";
        case ErrorCode::InvalidUnit:         return "INVALID_UNIT";
        case ErrorCode::InvalidHub:          return "INVALID_HUB";
        case ErrorCode::InvalidSequence:     return "INVALID_SEQUENCE";
    }
    return "UNKNOWN_ERROR";
}

constexpr std::string_view to_string(WarningCode code) noexcept {
    switch (code) {
        case WarningCode::NegativeWeight: return "NEGATIVE_WEIGHT";
        case WarningCode::NegativeZero:   return "NEGATIVE_ZERO";
    }
    return "UNKNOWN_WARNING";
}

}  // namespace legacybridge
