#pragma once
#include "ofxGameLUTData.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>

namespace ofxGameLUTCPU {
// Blue slices tiled in rows. Every slice is N x N, red horizontal, green vertical.
struct Atlas {
    std::size_t width = 0, height = 0, columns = 0;
    std::vector<float> rgba;
};
inline bool makeAtlas(const Data &data, Atlas &output, std::string &error,
                      std::size_t maxTextureSize) {
    if (!data.validate(error))
        return false;
    Atlas next;
    next.columns = static_cast<std::size_t>(std::ceil(std::sqrt(double(data.size))));
    next.width = next.columns * data.size;
    next.height = ((data.size + next.columns - 1) / next.columns) * data.size;
    if (next.width > maxTextureSize || next.height > maxTextureSize) {
        error = "Tiled LUT exceeds GL_MAX_TEXTURE_SIZE=" + std::to_string(maxTextureSize);
        return false;
    }
    try {
        next.rgba.assign(next.width * next.height * 4, 0);
        for (std::size_t b = 0; b < data.size; ++b)
            for (std::size_t g = 0; g < data.size; ++g)
                for (std::size_t r = 0; r < data.size; ++r) {
                    const auto &c = data.values[r + data.size * (g + data.size * b)];
                    const auto pixel = ((b / next.columns * data.size + g) * next.width +
                                        b % next.columns * data.size + r) *
                                       4;
                    for (int k = 0; k < 3; ++k)
                        next.rgba[pixel + k] = c[k];
                    next.rgba[pixel + 3] = 1;
                }
        output = std::move(next);
        return true;
    } catch (const std::bad_alloc &) {
        error = "Cannot allocate LUT atlas";
        return false;
    }
}
// IEEE 754 binary32 -> binary16, round-to-nearest, ties-to-even. Upload rejects overflow.
inline std::uint16_t toHalf(float value) {
    std::uint32_t bits;
    std::memcpy(&bits, &value, sizeof(bits));
    const auto sign = static_cast<std::uint16_t>((bits >> 16) & 0x8000);
    const int exponent = int((bits >> 23) & 255) - 127;
    std::uint32_t mantissa = bits & 0x7fffff;
    if (exponent > 15)
        return sign | 0x7c00;
    if (exponent < -25)
        return sign;
    if (exponent < -14) {
        mantissa |= 0x800000;
        const unsigned shift = static_cast<unsigned>(-exponent - 1);
        const std::uint32_t truncated = mantissa >> shift;
        const auto remainder = mantissa & ((std::uint32_t(1) << shift) - 1);
        const auto halfway = std::uint32_t(1) << (shift - 1);
        return sign |
               static_cast<std::uint16_t>(
                   truncated + (remainder > halfway || (remainder == halfway && (truncated & 1))));
    }
    std::uint32_t result = (std::uint32_t(exponent + 15) << 10) | (mantissa >> 13);
    const auto remainder = mantissa & 0x1fff;
    if (remainder > 0x1000 || (remainder == 0x1000 && (result & 1)))
        ++result;
    return sign | static_cast<std::uint16_t>(result);
}
} // namespace ofxGameLUTCPU
