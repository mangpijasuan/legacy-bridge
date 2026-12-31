#include <array>
#include <cstddef>
#include <span>
#include <string_view>

#include <catch2/catch_test_macros.hpp>

#include "legacybridge/overpunch.hpp"

using legacybridge::decode_trailing_overpunch;
using legacybridge::ErrorCode;
using legacybridge::kWeightFieldLength;

namespace {

std::span<const std::byte> as_bytes(std::string_view sv) noexcept {
    return std::as_bytes(std::span{sv.data(), sv.size()});
}

bool is_valid_overpunch_byte(unsigned char b) noexcept {
    return b == '{' || b == '}' ||
           (b >= 'A' && b <= 'I') ||
           (b >= 'J' && b <= 'R');
}

}  // namespace

TEST_CASE("decode_trailing_overpunch handles valid positive and negative values", "[overpunch]") {
    SECTION("fixture positive and negative samples") {
        auto r1 = decode_trailing_overpunch(as_bytes("001425A"));
        REQUIRE(r1.ok);
        CHECK(r1.scaled_value == 14251);
        CHECK_FALSE(r1.is_negative_zero);
        CHECK_FALSE(r1.error.has_value());

        auto r2 = decode_trailing_overpunch(as_bytes("000090}"));
        REQUIRE(r2.ok);
        CHECK(r2.scaled_value == -900);
        CHECK_FALSE(r2.is_negative_zero);

        auto r3 = decode_trailing_overpunch(as_bytes("003120L"));
        REQUIRE(r3.ok);
        CHECK(r3.scaled_value == -31203);
        CHECK_FALSE(r3.is_negative_zero);

        auto r4 = decode_trailing_overpunch(as_bytes("000500{"));
        REQUIRE(r4.ok);
        CHECK(r4.scaled_value == 5000);
        CHECK_FALSE(r4.is_negative_zero);

        auto r5 = decode_trailing_overpunch(as_bytes("000487N"));
        REQUIRE(r5.ok);
        CHECK(r5.scaled_value == -4875);
        CHECK_FALSE(r5.is_negative_zero);
    }

    SECTION("boundary maxima and zeroes") {
        auto pos_max = decode_trailing_overpunch(as_bytes("999999I"));
        REQUIRE(pos_max.ok);
        CHECK(pos_max.scaled_value == 9999999);
        CHECK_FALSE(pos_max.is_negative_zero);

        auto neg_max = decode_trailing_overpunch(as_bytes("999999R"));
        REQUIRE(neg_max.ok);
        CHECK(neg_max.scaled_value == -9999999);
        CHECK_FALSE(neg_max.is_negative_zero);

        auto pos_zero = decode_trailing_overpunch(as_bytes("000000{"));
        REQUIRE(pos_zero.ok);
        CHECK(pos_zero.scaled_value == 0);
        CHECK_FALSE(pos_zero.is_negative_zero);

        auto neg_zero = decode_trailing_overpunch(as_bytes("000000}"));
        REQUIRE(neg_zero.ok);
        CHECK(neg_zero.scaled_value == 0);
        CHECK(neg_zero.is_negative_zero);
    }
}

TEST_CASE("decode_trailing_overpunch rejects wrong field lengths", "[overpunch][negative]") {
    for (std::size_t len : {std::size_t{0}, std::size_t{1}, std::size_t{6}, std::size_t{8}}) {
        std::array<std::byte, 8> buf{};
        buf.fill(std::byte{'0'});
        auto res = decode_trailing_overpunch(std::span{buf.data(), len});
        REQUIRE_FALSE(res.ok);
        CHECK(res.error == ErrorCode::InvalidWeightLength);
        CHECK(res.relative_offset == len);
    }
}

TEST_CASE("decode_trailing_overpunch rejects malformed digits and overpunch bytes", "[overpunch][negative]") {
    auto bad_z = decode_trailing_overpunch(as_bytes("000210Z"));
    REQUIRE_FALSE(bad_z.ok);
    CHECK(bad_z.error == ErrorCode::InvalidOverpunch);
    CHECK(bad_z.relative_offset == kWeightFieldLength - 1);

    auto plain_digit = decode_trailing_overpunch(as_bytes("0002105"));
    REQUIRE_FALSE(plain_digit.ok);
    CHECK(plain_digit.error == ErrorCode::InvalidOverpunch);
    CHECK(plain_digit.relative_offset == 6);

    // Embedded NUL byte at offset 2 must not truncate or crash.
    std::array<std::byte, kWeightFieldLength> with_nul{
        std::byte{'0'}, std::byte{'0'}, std::byte{0x00},
        std::byte{'4'}, std::byte{'2'}, std::byte{'5'}, std::byte{'A'}
    };
    auto res_nul = decode_trailing_overpunch(with_nul);
    REQUIRE_FALSE(res_nul.ok);
    CHECK(res_nul.error == ErrorCode::InvalidWeightDigit);
    CHECK(res_nul.relative_offset == 2);

    // Exhaustive 256-byte sweep on leading digit slot [0].
    for (unsigned int val = 0; val <= 255; ++val) {
        std::array<std::byte, kWeightFieldLength> buf{
            static_cast<std::byte>(val), std::byte{'0'}, std::byte{'0'},
            std::byte{'0'}, std::byte{'0'}, std::byte{'0'}, std::byte{'{'}
        };
        auto res = decode_trailing_overpunch(buf);
        const bool expect_ok = (val >= '0' && val <= '9');
        REQUIRE(res.ok == expect_ok);
        if (!expect_ok) {
            CHECK(res.error == ErrorCode::InvalidWeightDigit);
            CHECK(res.relative_offset == 0);
        }
    }

    // Exhaustive 256-byte sweep on trailing overpunch slot [6].
    for (unsigned int val = 0; val <= 255; ++val) {
        std::array<std::byte, kWeightFieldLength> buf{
            std::byte{'0'}, std::byte{'0'}, std::byte{'0'},
            std::byte{'0'}, std::byte{'0'}, std::byte{'1'},
            static_cast<std::byte>(val)
        };
        auto res = decode_trailing_overpunch(buf);
        const bool expect_ok = is_valid_overpunch_byte(static_cast<unsigned char>(val));
        REQUIRE(res.ok == expect_ok);
        if (!expect_ok) {
            CHECK(res.error == ErrorCode::InvalidOverpunch);
            CHECK(res.relative_offset == 6);
        }
    }
}
