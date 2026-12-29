// Copyright (c) 2026 Tiny Moosh Games Inc.
#include "gfx/png.h"

#include <array>
#include <fstream>

namespace gfx {

namespace {

std::array<std::uint32_t, 256> makeCrcTable() {
    std::array<std::uint32_t, 256> table{};
    for (std::uint32_t n = 0; n < 256; ++n) {
        std::uint32_t c = n;
        for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        table[n] = c;
    }
    return table;
}

// Packs bits LSB-first, as deflate requires.
class BitWriter {
public:
    explicit BitWriter(std::vector<std::uint8_t>& out) : out_(out) {}

    void put(std::uint32_t bits, int count) {
        buffer_ |= bits << used_;
        used_ += count;
        while (used_ >= 8) {
            out_.push_back(static_cast<std::uint8_t>(buffer_ & 0xFF));
            buffer_ >>= 8;
            used_ -= 8;
        }
    }

    // Huffman codes are defined MSB-first, so reverse them before packing.
    void putCode(std::uint32_t code, int length) {
        std::uint32_t reversed = 0;
        for (int b = 0; b < length; ++b) reversed |= ((code >> b) & 1u) << (length - 1 - b);
        put(reversed, length);
    }

    void flush() {
        if (used_ > 0) out_.push_back(static_cast<std::uint8_t>(buffer_ & 0xFF));
        buffer_ = 0;
        used_ = 0;
    }

private:
    std::vector<std::uint8_t>& out_;
    std::uint32_t buffer_ = 0;
    int used_ = 0;
};

// Fixed Huffman code for a literal/length symbol 0..287 (RFC 1951, 3.2.6).
void putSymbol(BitWriter& bw, int symbol) {
    if (symbol < 144) bw.putCode(0x30 + symbol, 8);
    else if (symbol < 256) bw.putCode(0x190 + (symbol - 144), 9);
    else if (symbol < 280) bw.putCode(symbol - 256, 7);
    else bw.putCode(0xC0 + (symbol - 280), 8);
}

constexpr std::array<int, 29> kLengthBase = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                                             31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
constexpr std::array<int, 29> kLengthExtra = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                                              2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};

void putLength(BitWriter& bw, int length) {
    int idx = 28;
    while (kLengthBase[idx] > length) --idx;
    putSymbol(bw, 257 + idx);
    if (kLengthExtra[idx]) bw.put(static_cast<std::uint32_t>(length - kLengthBase[idx]), kLengthExtra[idx]);
}

constexpr std::array<int, 30> kDistBase = {1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,   65,    97,    129,
                                           193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
constexpr std::array<int, 30> kDistExtra = {0, 0, 0, 0, 1, 1, 2, 2,  3,  3,  4,  4,  5,  5,  6,
                                            6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

void putDistance(BitWriter& bw, int distance) {
    int idx = 29;
    while (kDistBase[idx] > distance) --idx;
    bw.putCode(static_cast<std::uint32_t>(idx), 5);  // fixed distance codes are all 5 bits
    if (kDistExtra[idx]) bw.put(static_cast<std::uint32_t>(distance - kDistBase[idx]), kDistExtra[idx]);
}

constexpr std::size_t kPixelDistance = 3;  // one RGB pixel back: runs of the same colour
constexpr std::size_t kMaxDistance = 32768;
constexpr std::size_t kMaxMatch = 258;

std::size_t matchLength(std::span<const std::uint8_t> data, std::size_t pos, std::size_t distance) {
    if (distance == 0 || distance > kMaxDistance || pos < distance) return 0;
    std::size_t run = 0;
    while (run < kMaxMatch && pos + run < data.size() && data[pos + run] == data[pos + run - distance]) ++run;
    return run;
}

void writeChunk(std::vector<std::uint8_t>& png, const char* type, std::span<const std::uint8_t> data) {
    auto putU32 = [&](std::uint32_t value) {
        for (int shift = 24; shift >= 0; shift -= 8) png.push_back(static_cast<std::uint8_t>(value >> shift));
    };
    putU32(static_cast<std::uint32_t>(data.size()));
    const std::size_t typeStart = png.size();
    png.insert(png.end(), type, type + 4);
    png.insert(png.end(), data.begin(), data.end());
    putU32(crc32(std::span(png).subspan(typeStart)));
}

}  // namespace

std::uint32_t crc32(std::span<const std::uint8_t> data) {
    static const auto table = makeCrcTable();
    std::uint32_t c = 0xFFFFFFFFu;
    for (std::uint8_t byte : data) c = table[(c ^ byte) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

std::uint32_t adler32(std::span<const std::uint8_t> data) {
    std::uint32_t a = 1, b = 0;
    for (std::uint8_t byte : data) {
        a = (a + byte) % 65521;
        b = (b + a) % 65521;
    }
    return (b << 16) | a;
}

std::vector<std::uint8_t> zlibCompress(std::span<const std::uint8_t> data, std::size_t rowStride) {
    std::vector<std::uint8_t> out = {0x78, 0x01};  // deflate, 32K window, no preset dictionary
    BitWriter bw(out);
    bw.put(1, 1);  // BFINAL: this is the only block
    bw.put(1, 2);  // BTYPE 01: fixed Huffman codes

    const std::size_t size = data.size();
    std::size_t pos = 0;
    while (pos < size) {
        // Try "same as the pixel to the left" and "same as the row above"; keep the longer.
        std::size_t distance = kPixelDistance;
        std::size_t run = matchLength(data, pos, kPixelDistance);
        const std::size_t rowRun = matchLength(data, pos, rowStride);
        if (rowRun > run) {
            run = rowRun;
            distance = rowStride;
        }
        if (run >= 3) {
            putLength(bw, static_cast<int>(run));
            putDistance(bw, static_cast<int>(distance));
            pos += run;
        } else {
            putSymbol(bw, data[pos]);
            ++pos;
        }
    }
    putSymbol(bw, 256);  // end of block
    bw.flush();

    const std::uint32_t check = adler32(data);
    for (int shift = 24; shift >= 0; shift -= 8) out.push_back(static_cast<std::uint8_t>(check >> shift));
    return out;
}

std::vector<std::uint8_t> encodePng(const Image& image) {
    // Each scanline: filter byte 0 (none), then RGB triples.
    std::vector<std::uint8_t> raw;
    raw.reserve(static_cast<std::size_t>(image.height) * (1 + image.width * 3));
    for (int y = 0; y < image.height; ++y) {
        raw.push_back(0);
        for (int x = 0; x < image.width; ++x) {
            const std::uint32_t p = image.at(x, y);
            raw.push_back(static_cast<std::uint8_t>(p >> 16));
            raw.push_back(static_cast<std::uint8_t>(p >> 8));
            raw.push_back(static_cast<std::uint8_t>(p));
        }
    }

    std::vector<std::uint8_t> png = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    std::vector<std::uint8_t> ihdr;
    for (std::uint32_t value : {static_cast<std::uint32_t>(image.width), static_cast<std::uint32_t>(image.height)}) {
        for (int shift = 24; shift >= 0; shift -= 8) ihdr.push_back(static_cast<std::uint8_t>(value >> shift));
    }
    ihdr.insert(ihdr.end(), {8, 2, 0, 0, 0});  // 8-bit, truecolour RGB, deflate, adaptive filtering, no interlace
    writeChunk(png, "IHDR", ihdr);
    writeChunk(png, "IDAT", zlibCompress(raw, 1 + static_cast<std::size_t>(image.width) * 3));
    writeChunk(png, "IEND", {});
    return png;
}

bool writePng(const std::filesystem::path& path, const Image& image) {
    const auto bytes = encodePng(image);
    std::ofstream file(path, std::ios::binary);
    if (!file) return false;
    file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(file);
}

}  // namespace gfx
