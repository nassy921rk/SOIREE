// 楽器の音の置き場。
// ほぼすべて、プラグインに入れてある CC0 の録音を使います(指を鳴らす音だけは、使える録音が無いので計算で作ります)。
// プラグインを開いたときに1回だけ裏で読み込み、できた楽器から順に鳴らせます。
#pragma once
#include <array>
#include <cstdio>
#include <atomic>
#include <functional>
#include <memory>
#include "Common.h"
#include "Recorded.h"

namespace soi
{

struct Sound
{
    std::vector<float> l, r;   // r が空ならモノラル
};

// 録音を読み込む関数。名前(例 "ride_0_2")の音を l, r(モノラルなら r は空)に入れる
using SampleLoader = std::function<bool (const char* name, std::vector<float>& l, std::vector<float>& r, double& sourceRate)>;

struct InstSounds
{
    int variants = 0;
    float curve = 1.5f;        // 大きいほど強弱の差が大きい
    std::vector<float> layerVel;
    std::vector<Sound> sounds;   // layer * variants + variant
    const Sound& get (int layer, int variant) const { return sounds[static_cast<size_t> (layer * variants + variant)]; }
};

// 指を鳴らす音(当たりの短いノイズと、手の中の響き)
inline Sound fingerSnap (float sr, int take)
{
    Sound s;
    s.l.assign (static_cast<size_t> (0.14f * sr), 0.0f);
    Rng rng (static_cast<std::uint32_t> (500 + take * 131));
    Biquad body, air;
    body.bandpass (2100.0f * (1.0f + 0.05f * rng.bi()), 3.2f, sr);
    air.highpass (5200.0f, 0.7f, sr);
    for (size_t i = 0; i < s.l.size(); ++i)
    {
        const float t = static_cast<float> (i) / sr, x = rng.bi();
        s.l[i] = body.process (x) * std::exp (-t / 0.014f) + air.process (x) * 0.35f * std::exp (-t / 0.004f);
    }
    return s;
}

// ───────── 音の置き場(楽器ごとに、できた順から使える) ─────────
class Bank
{
public:
    Bank (double sampleRate, SampleLoader sampleLoader) : sr (static_cast<float> (sampleRate)), loader (std::move (sampleLoader))
    {
        for (auto& r : ready) r = false;
    }

    float getSampleRate() const { return sr; }
    bool isReady (int inst) const { return ready[static_cast<size_t> (inst)].load (std::memory_order_acquire); }
    const InstSounds& get (int inst) const { return insts[static_cast<size_t> (inst)]; }
    float progress() const { return static_cast<float> (done.load()) / static_cast<float> (kNumInst); }

    // 1つの楽器を作る(別のスレッドから呼んでもよい。同じ楽器を2回呼ばないこと)
    void build (int inst)
    {
        if (isReady (inst)) return;
        InstSounds s;
        for (const auto& rec : kRecorded)
            if (rec.inst == inst)
            {
                loadRecorded (rec, s);
                store (inst, std::move (s));
                return;
            }
        // 録音の一覧に無いのは指を鳴らす音だけ
        s.variants = 3;
        s.layerVel = { 0.70f };
        for (int v = 0; v < s.variants; ++v)
        {
            auto snd = fingerSnap (sr, v);
            float peak = 1.0e-6f;
            for (float x : snd.l) peak = std::max (peak, std::abs (x));
            for (float& x : snd.l) x *= 0.5f / peak;
            s.sounds.push_back (std::move (snd));
        }
        store (inst, std::move (s));
    }

    void buildAll() { for (int i = 0; i < kNumInst; ++i) build (i); }

private:
    void store (int inst, InstSounds&& s)
    {
        insts[static_cast<size_t> (inst)] = std::move (s);
        ready[static_cast<size_t> (inst)].store (true, std::memory_order_release);
        ++done;
    }

    // サンプルレートが違うときの変換(4点補間)
    std::vector<float> resample (const std::vector<float>& in, double from) const
    {
        if (in.empty() || std::abs (from - sr) < 1.0) return in;
        const double step = from / sr;
        std::vector<float> out (static_cast<size_t> (static_cast<double> (in.size()) / step));
        const long n = static_cast<long> (in.size());
        auto at = [&in, n] (long i) { return in[static_cast<size_t> (std::max (0L, std::min (n - 1, i)))]; };
        for (size_t k = 0; k < out.size(); ++k)
        {
            const double pos = static_cast<double> (k) * step;
            const long i = static_cast<long> (pos);
            const float t = static_cast<float> (pos - static_cast<double> (i));
            const float a = at (i - 1), b = at (i), c = at (i + 1), d = at (i + 2);
            out[k] = b + 0.5f * t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a)));
        }
        return out;
    }

    void loadRecorded (const Recorded& rec, InstSounds& s)
    {
        s.variants = rec.takes;
        s.curve = rec.curve;
        s.layerVel.assign (rec.vel, rec.vel + rec.layers);
        for (int layer = 0; layer < rec.layers; ++layer)
        {
            float loudest = 1.0e-6f;
            const size_t first = s.sounds.size();
            for (int take = 0; take < rec.takes; ++take)
            {
                char name[64];
                std::snprintf (name, sizeof (name), "%s_%d_%d", kInst[rec.inst].id, layer, take);
                Sound snd;
                double rate = sr;
                if (! (loader && loader (name, snd.l, snd.r, rate))) { snd.l.assign (16, 0.0f); ++missing; }
                snd.l = resample (snd.l, rate);
                snd.r = resample (snd.r, rate);
                for (auto* ch : { &snd.l, &snd.r })
                    for (float x : *ch) loudest = std::max (loudest, std::abs (x));
                s.sounds.push_back (std::move (snd));
            }
            const float g = rec.peak * std::pow (rec.vel[layer], rec.curve) / loudest;
            for (size_t i = first; i < s.sounds.size(); ++i)
                for (auto* ch : { &s.sounds[i].l, &s.sounds[i].r })
                    for (float& x : *ch) x *= g;
        }
    }

    SampleLoader loader;
    std::atomic<int> missing { 0 };

public:
    int getMissing() const { return missing.load(); }

private:
    float sr;
    std::array<InstSounds, kNumInst> insts;
    std::array<std::atomic<bool>, kNumInst> ready;
    std::atomic<int> done { 0 };
};

} // namespace soi
