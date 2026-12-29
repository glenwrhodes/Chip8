// Copyright (c) 2026 Tiny Moosh Games Inc.
#include <doctest/doctest.h>

#include <string_view>

#include "gfx/png.h"
#include "gfx/screen.h"

namespace {
std::span<const std::uint8_t> bytesOf(std::string_view s) {
    return {reinterpret_cast<const std::uint8_t*>(s.data()), s.size()};
}
}  // namespace

TEST_CASE("CRC-32 and Adler-32 match known values") {
    CHECK(gfx::crc32(bytesOf("IEND")) == 0xAE426082u);  // the CRC every PNG ends with
    CHECK(gfx::adler32(bytesOf("Wikipedia")) == 0x11E60398u);
}

TEST_CASE("a PNG starts with the signature and IHDR holds the size") {
    gfx::Image img(3, 2, 0x112233);
    const auto png = gfx::encodePng(img);
    REQUIRE(png.size() > 33);
    CHECK(png[0] == 0x89);
    CHECK(png[1] == 'P');
    CHECK(png[12] == 'I');
    CHECK(png[15] == 'R');
    CHECK(png[19] == 3);  // width, big-endian
    CHECK(png[23] == 2);  // height
}

TEST_CASE("runs of identical pixels compress well") {
    std::vector<std::uint8_t> flat(30000, 0x7F);
    const auto z = gfx::zlibCompress(flat);
    CHECK(z.size() < 300);
}

TEST_CASE("repeated rows compress far better with the row stride") {
    // 100 identical rows of a non-repeating pattern.
    std::vector<std::uint8_t> rows;
    for (int r = 0; r < 100; ++r) {
        for (int b = 0; b < 300; ++b) rows.push_back(static_cast<std::uint8_t>(b * 7));
    }
    const auto withoutRows = gfx::zlibCompress(rows);
    const auto withRows = gfx::zlibCompress(rows, 300);
    CHECK(withRows.size() * 10 < withoutRows.size());
}

TEST_CASE("renderDisplay scales each CHIP-8 pixel into a block") {
    chip8::Chip8 m;
    m.display[0] = 1;  // pixel (0, 0)
    const auto img = gfx::renderDisplay(m, 10);
    CHECK(img.width == 640);
    CHECK(img.height == 320);
    CHECK(img.at(0, 0) == gfx::kPixelOn);
    CHECK(img.at(8, 8) == gfx::kPixelOn);
    CHECK(img.at(9, 9) == gfx::kPixelGap);
    CHECK(img.at(10, 0) == gfx::kPixelOff);
}
