// 音の部品(JUCE を使わない)
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace soi
{

inline constexpr float kPi = 3.14159265358979f;
inline constexpr float kTwoPi = 6.28318530717959f;

struct Rng
{
    std::uint32_t s;
    Rng() : Rng (1u) {}
    explicit Rng (std::uint32_t seed) : s (seed * 2654435761u + 0x9e3779b9u) { if (s == 0) s = 1; }
    std::uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni()  { return static_cast<float> (next() >> 8) * (1.0f / 16777216.0f); }   // 0..1
    float bi()   { return uni() * 2.0f - 1.0f; }                                       // -1..1
    float range (float a, float b) { return a + (b - a) * uni(); }
};

// 同じ入力には必ず同じ値(演奏と MIDI 書き出しを一致させるため)
inline std::uint32_t hashMix (std::uint32_t a, std::uint32_t b, std::uint32_t c = 0)
{
    std::uint32_t h = a * 0x85ebca6bu ^ (b + 0x7f4a7c15u) * 0xc2b2ae35u ^ (c + 0x165667b1u) * 0x27d4eb2fu;
    h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16;
    return h;
}
inline float hash01 (std::uint32_t a, std::uint32_t b, std::uint32_t c = 0) { return static_cast<float> (hashMix (a, b, c) >> 8) * (1.0f / 16777216.0f); }

// 2次フィルター(RBJ)
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    float process (float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() { z1 = z2 = 0; }
    void set (float nb0, float nb1, float nb2, float a0, float na1, float na2)
    {
        b0 = nb0 / a0; b1 = nb1 / a0; b2 = nb2 / a0; a1 = na1 / a0; a2 = na2 / a0;
    }
    static float omega (float f, float sr) { return kTwoPi * std::min (std::max (f, 10.0f), sr * 0.45f) / sr; }
    void lowpass (float f, float q, float sr)
    {
        const float w = omega (f, sr), c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void highpass (float f, float q, float sr)
    {
        const float w = omega (f, sr), c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void bandpass (float f, float q, float sr)
    {
        const float w = omega (f, sr), c = std::cos (w), al = std::sin (w) / (2 * q);
        set (al, 0, -al, 1 + al, -2 * c, 1 - al);
    }
    void highShelf (float f, float gainDb, float sr)
    {
        const float A = std::pow (10.0f, gainDb / 40.0f), w = omega (f, sr), c = std::cos (w);
        const float al = std::sin (w) / 2 * std::sqrt (2.0f), r = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) + (A - 1) * c + r), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - r),
             (A + 1) - (A - 1) * c + r, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - r);
    }
};

} // namespace soi
