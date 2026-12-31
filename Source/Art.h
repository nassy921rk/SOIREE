// 木目や真鍮など、画面の素材を描く部分(画像ファイルは使わず、ここで描きます)
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace art
{

inline float noise (int x, int y, int seed)
{
    auto h = static_cast<juce::uint32> (x) * 374761393u + static_cast<juce::uint32> (y) * 668265263u + static_cast<juce::uint32> (seed) * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return static_cast<float> ((h ^ (h >> 16)) & 0xffffff) / 16777215.0f;
}

inline float smooth (float x, float y, int seed)
{
    const int ix = static_cast<int> (std::floor (x)), iy = static_cast<int> (std::floor (y));
    float fx = x - static_cast<float> (ix), fy = y - static_cast<float> (iy);
    fx = fx * fx * (3 - 2 * fx);
    fy = fy * fy * (3 - 2 * fy);
    const float a = noise (ix, iy, seed), b = noise (ix + 1, iy, seed), c = noise (ix, iy + 1, seed), d = noise (ix + 1, iy + 1, seed);
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}

// 板張りの木目。plank は板1枚の高さ、scale は画素の細かさ
inline juce::Image wood (int width, int height, float scale, juce::Colour dark, juce::Colour light, float plank, int seed)
{
    const int w = juce::roundToInt (static_cast<float> (width) * scale), h = juce::roundToInt (static_cast<float> (height) * scale);
    juce::Image image (juce::Image::ARGB, w, h, true);
    juce::Image::BitmapData data (image, juce::Image::BitmapData::writeOnly);
    for (int py = 0; py < h; ++py)
    {
        const float y = static_cast<float> (py) / scale;
        const int board = static_cast<int> (y / plank);
        const float inBoard = y - static_cast<float> (board) * plank;
        const float tone = 0.82f + 0.36f * noise (board, 3, seed);
        for (int px = 0; px < w; ++px)
        {
            const float x = static_cast<float> (px) / scale + noise (board, 7, seed) * 900.0f;
            // ゆがんだ年輪 + 細い筋
            const float warp = smooth (x * 0.006f, y * 0.035f, seed + board) * 34.0f + smooth (x * 0.02f, y * 0.09f, seed + 5) * 6.0f;
            float ring = std::fmod ((inBoard + warp) * 0.17f, 1.0f);
            ring = std::pow (std::abs (ring * 2.0f - 1.0f), 2.4f);
            const float fibre = smooth (x * 0.035f, y * 1.3f, seed + 11);
            const float pore = smooth (x * 0.25f, y * 0.9f, seed + 17);
            float v = 0.20f + 0.46f * ring + 0.30f * fibre - (pore > 0.72f ? 0.14f : 0.0f);
            auto c = dark.interpolatedWith (light, juce::jlimit (0.0f, 1.0f, v * tone));
            if (inBoard < 1.2f) c = c.darker (0.8f);                       // 板のつぎ目
            else if (inBoard < 2.4f) c = c.brighter (0.12f);
            data.setPixelColour (px, py, c);
        }
    }
    return image;
}

// 真鍮の枠と四すみのねじ
inline void brassFrame (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour brass, float corner)
{
    juce::ColourGradient grad (brass.brighter (0.5f), r.getX(), r.getY(), brass.darker (0.7f), r.getRight(), r.getBottom(), false);
    grad.addColour (0.45, brass.darker (0.25f));
    grad.addColour (0.7, brass.brighter (0.2f));
    g.setGradientFill (grad);
    g.drawRoundedRectangle (r, corner, 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.drawRoundedRectangle (r.reduced (2.0f), corner - 1.5f, 1.2f);
}

inline void screw (juce::Graphics& g, float x, float y, juce::Colour brass, float angle)
{
    g.setGradientFill ({ brass.brighter (0.6f), x - 2, y - 2, brass.darker (0.8f), x + 3, y + 3, true });
    g.fillEllipse (x - 3.5f, y - 3.5f, 7, 7);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawLine (x - 2.5f * std::cos (angle), y - 2.5f * std::sin (angle), x + 2.5f * std::cos (angle), y + 2.5f * std::sin (angle), 1.0f);
}

} // namespace art
