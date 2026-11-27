// Bathos - writing a depth map: .png keeps it lossless, anything else is a JPEG. A 16-bit PNG (grey, 65536 depth
// steps instead of 256, for 3D and displacement) is put together here; stb can't write one, so only its deflate is used.
#pragma once
#include "depth.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <vector>
#ifdef _WIN32
#define STBIW_WINDOWS_UTF8
#endif
#include "stb_image_write.h"

extern "C" unsigned char* stbi_zlib_compress(unsigned char* data, int data_len, int* out_len, int quality);

inline std::string lowerExt(const std::string& path) {
    const size_t dot = path.find_last_of('.');
    std::string ext = dot == std::string::npos ? "" : path.substr(dot + 1);
    for (auto& c : ext) c = (char)tolower((unsigned char)c);
    return ext;
}

inline bool saveDepth(const std::string& path, const std::vector<uint8_t>& px, int w, int h, int ch, int quality = 95) {
    if (lowerExt(path) == "png") return stbi_write_png(path.c_str(), w, h, ch, px.data(), w * ch) != 0;
    return stbi_write_jpg(path.c_str(), w, h, ch, px.data(), quality) != 0;
}

inline uint32_t pngCrc(const uint8_t* p, size_t n) {
    static uint32_t table[256];
    static bool made = false;
    if (!made) {
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t k = i;
            for (int j = 0; j < 8; ++j) k = (k & 1) ? 0xedb88320u ^ (k >> 1) : k >> 1;
            table[i] = k;
        }
        made = true;
    }
    uint32_t c = 0xffffffffu;
    for (size_t i = 0; i < n; ++i) c = table[(c ^ p[i]) & 0xff] ^ (c >> 8);
    return c ^ 0xffffffffu;
}

// 16-bit grey PNG: big-endian samples, every row filtered with "Up" (depth changes slowly, so it packs well)
inline bool saveDepth16(const std::string& path, const std::vector<uint16_t>& px, int w, int h) {
    if (w <= 0 || h <= 0 || px.size() < (size_t)w * h) return false;
    const size_t stride = (size_t)w * 2;
    std::vector<uint8_t> raw((stride + 1) * h), prev(stride, 0), row(stride);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const uint16_t v = px[(size_t)y * w + x];
            row[x * 2] = (uint8_t)(v >> 8);
            row[x * 2 + 1] = (uint8_t)(v & 0xff);
        }
        uint8_t* o = &raw[(stride + 1) * y];
        o[0] = 2;  // Up
        for (size_t i = 0; i < stride; ++i) o[1 + i] = (uint8_t)(row[i] - prev[i]);
        prev.swap(row);
    }
    int zlen = 0;
    unsigned char* z = stbi_zlib_compress(raw.data(), (int)raw.size(), &zlen, 8);
    if (!z) return false;

    std::vector<uint8_t> f = {137, 80, 78, 71, 13, 10, 26, 10};
    auto be32 = [&](uint32_t v) { for (int s = 24; s >= 0; s -= 8) f.push_back((uint8_t)(v >> s)); };
    auto chunk = [&](const char* type, const uint8_t* d, size_t n) {
        be32((uint32_t)n);
        const size_t start = f.size();
        f.insert(f.end(), type, type + 4);
        if (n) f.insert(f.end(), d, d + n);
        be32(pngCrc(&f[start], n + 4));
    };
    uint8_t ihdr[13] = {};
    for (int i = 0; i < 4; ++i) { ihdr[i] = (uint8_t)(w >> (24 - 8 * i)); ihdr[4 + i] = (uint8_t)(h >> (24 - 8 * i)); }
    ihdr[8] = 16;  // bit depth; colour type 0 (grey), deflate, adaptive filters, no interlace
    chunk("IHDR", ihdr, 13);
    chunk("IDAT", z, (size_t)zlen);
    free(z);
    chunk("IEND", nullptr, 0);

#ifdef _WIN32
    FILE* fp = _wfopen(std::filesystem::u8path(path).wstring().c_str(), L"wb");
#else
    FILE* fp = std::fopen(path.c_str(), "wb");
#endif
    if (!fp) return false;
    const bool ok = std::fwrite(f.data(), 1, f.size(), fp) == f.size();
    return std::fclose(fp) == 0 && ok;
}

// a depth to a file: a 16-bit grey PNG when asked for and the name ends in .png, else 8 bits as the look says
inline bool writeDepth(const std::string& path, const std::vector<float>& depth, const Depth::Look& look, int w, int h,
                       int quality, bool bits16) {
    if (bits16 && lowerExt(path) == "png") return saveDepth16(path, Depth::render16(depth, look), w, h);
    return saveDepth(path, Depth::render(depth, look), w, h, Depth::channels(look), quality);
}
