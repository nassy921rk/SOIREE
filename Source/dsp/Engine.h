// 演奏する部分: シーケンサ → 声(ボイス) → 部屋の響き → テープ
#pragma once
#include "Bank.h"
#include "Project.h"
#include "../Params.h"

namespace soi
{

struct SeqEvent { int sample; int inst; float vel; int length; };   // length は音の長さ(サンプル)

// ───── 小さな部屋の響き ─────
class Room
{
public:
    void prepare (float sampleRate)
    {
        sr = sampleRate;
        static constexpr float ms[8] = { 23.1f, 29.7f, 33.3f, 39.1f, 43.9f, 49.3f, 55.7f, 61.3f };
        for (int i = 0; i < 8; ++i)
        {
            line[static_cast<size_t> (i)].assign (static_cast<size_t> (ms[i] * 0.001f * sr * 1.3f) + 8, 0.0f);
            base[i] = ms[i] * 0.001f * sr;
        }
        pre.assign (static_cast<size_t> (0.06f * sr) + 8, 0.0f);
        reset();
    }
    void reset()
    {
        for (auto& l : line) std::fill (l.begin(), l.end(), 0.0f);
        std::fill (pre.begin(), pre.end(), 0.0f);
        for (auto& d : damp) d = 0;
        for (auto& p : pos) p = 0;
        prePos = 0;
    }
    void set (float size)
    {
        const float t60 = 0.35f + 2.1f * size * size;
        for (int i = 0; i < 8; ++i)
        {
            len[i] = std::max (8, static_cast<int> (base[i] * (0.6f + 0.65f * size)));
            fb[i] = std::pow (10.0f, -3.0f * static_cast<float> (len[i]) / (t60 * sr));
        }
    }
    void process (float inL, float inR, float& outL, float& outR)
    {
        const int size = static_cast<int> (pre.size());
        pre[static_cast<size_t> (prePos)] = (inL + inR) * 0.5f;
        auto tap = [&] (float ms) { int i = prePos - static_cast<int> (ms * 0.001f * sr); if (i < 0) i += size; return pre[static_cast<size_t> (i)]; };
        const float earlyL = tap (7.3f) * 0.55f + tap (17.9f) * 0.32f + tap (31.0f) * 0.2f;
        const float earlyR = tap (10.1f) * 0.52f + tap (21.7f) * 0.30f + tap (36.0f) * 0.18f;
        const float feed = tap (14.0f);
        prePos = (prePos + 1) % size;

        float y[8], sum = 0;
        for (int i = 0; i < 8; ++i)
        {
            const auto& l = line[static_cast<size_t> (i)];
            int r = pos[i] - len[i];
            if (r < 0) r += static_cast<int> (l.size());
            damp[i] += 0.45f * (l[static_cast<size_t> (r)] - damp[i]);
            y[i] = damp[i] * fb[i];
            sum += y[i];
        }
        sum *= 0.25f;
        for (int i = 0; i < 8; ++i)
        {
            auto& l = line[static_cast<size_t> (i)];
            l[static_cast<size_t> (pos[i])] = y[i] - sum + feed * 0.5f + 1.0e-18f;
            pos[i] = (pos[i] + 1) % static_cast<int> (l.size());
        }
        outL = earlyL + (y[0] - y[2] + y[4] - y[6]) * 0.6f;
        outR = earlyR + (y[1] - y[3] + y[5] - y[7]) * 0.6f;
    }
private:
    float sr = 48000;
    std::array<std::vector<float>, 8> line;
    std::vector<float> pre;
    float base[8] {}, fb[8] {}, damp[8] {};
    int len[8] {}, pos[8] {}, prePos = 0;
};

class Engine
{
public:
    static constexpr int kVoices = 96;
    static constexpr int kMaxEvents = 512;

    void prepare (double sampleRate, const Bank* soundBank)
    {
        sr = static_cast<float> (sampleRate);
        bank = soundBank;
        room.prepare (sr);
        wowBuf[0].assign (4096, 0.0f);
        wowBuf[1].assign (4096, 0.0f);
        allSoundOff();
        lastEnd = -1.0e12;
    }

    void setValues (const float* values) { for (int i = 0; i < kNumParams; ++i) v[i] = values[i]; }

    void allSoundOff()
    {
        for (auto& voice : voices) voice.active = false;
        room.reset();
        for (auto& f : warm) f.reset();
        std::fill (wowBuf[0].begin(), wowBuf[0].end(), 0.0f);
        std::fill (wowBuf[1].begin(), wowBuf[1].end(), 0.0f);
    }

    // lengthSamples > 0 はスワール(こすり続ける音)
    void trigger (int inst, float vel, int delay = 0, int lengthSamples = 0)
    {
        if (inst < 0 || inst >= kNumInst || vel <= 0.0f) return;
        const bool sweep = inst == i_swirl && lengthSamples > 0;
        if (bank == nullptr || ! bank->isReady (inst)) return;

        const auto& info = kInst[inst];
        if (info.choke != 0)
            for (auto& o : voices)
                if (o.active && kInst[o.inst].choke == info.choke && o.fadeAt < 0) o.fadeAt = delay;

        // 同じライドを続けて叩くと、前の余韻は少しずつ抑える(重なって濁らないように)
        if (info.group == gRide)
            for (auto& o : voices)
                if (o.active && o.inst == inst) { o.dampAt = delay; }

        Voice* voice = nullptr;
        for (auto& o : voices) if (! o.active) { voice = &o; break; }
        if (voice == nullptr)
        {
            voice = &voices[0];
            for (auto& o : voices) if (o.age < voice->age) voice = &o;
        }

        *voice = Voice {};
        voice->active = true;
        voice->inst = inst;
        voice->delay = delay;
        voice->age = ++counter;

        const auto& set = bank->get (inst);
        const int layers = static_cast<int> (set.layerVel.size());
        int layer = 0;
        for (int i = 1; i < layers; ++i)
            if (std::abs (set.layerVel[static_cast<size_t> (i)] - vel) < std::abs (set.layerVel[static_cast<size_t> (layer)] - vel)) layer = i;
        int& last = roundRobin[static_cast<size_t> (inst)];
        last = (last + 1 + static_cast<int> (rr.next() % static_cast<std::uint32_t> (std::max (1, set.variants - 1)))) % set.variants;
        voice->sound = &set.get (layer, last);
        const float ratio = vel / set.layerVel[static_cast<size_t> (layer)];
        voice->gain = std::pow (ratio, set.curve);
        // 人の手は毎回まったく同じ所を叩かないので、高さと明るさを少しだけ変える
        voice->rate = 1.0f + rr.bi() * 0.004f;
        // 弱く叩いたときは、音量だけでなく音もやわらかくなる
        const float cutoff = 17000.0f * std::min (1.0f, std::max (0.12f, ratio * ratio * (0.55f + 0.6f * vel)));
        voice->tone = cutoff > 16000.0f ? 1.0f : 1.0f - std::exp (-kTwoPi * cutoff / sr);
        if (sweep)
        {
            // こする音は1回のストローク。録音の好きな所から、ふくらんで引く形に切り出す
            voice->sweepLength = lengthSamples;
            voice->rate = 1.0f;
            voice->peakAt = vel > 0.55f ? 0.2f : 0.46f;   // 強い拍は「シャッ」、弱い拍は「スー」
            voice->brush = vel;
            const size_t room_ = voice->sound->l.size() > static_cast<size_t> (lengthSamples) ? voice->sound->l.size() - static_cast<size_t> (lengthSamples) : 1;
            voice->pos = 0;
            voice->offset = static_cast<int> (rr.next() % static_cast<std::uint32_t> (room_));
        }
        flash[static_cast<size_t> (inst)] = std::max (flash[static_cast<size_t> (inst)], std::min (1.0f, vel));
    }

    void releaseSweeps()
    {
        for (auto& o : voices)
            if (o.active && o.sweepLength > 0 && o.fadeAt < 0) o.fadeAt = 0;
    }

    // ───── シーケンサ ─────
    void stopSequence() { lastEnd = -1.0e12; currentTick = -1; manualFillBar = -1000; }

    // pos: ブロックの頭の位置(tick)。このブロックで鳴る音を events に入れる
    void sequence (const Project& pr, int liveSlot, bool songMode, double pos, double ticksPerSample, int numSamples)
    {
        eventCount = 0;
        const double end = pos + ticksPerSample * numSamples;
        double from = lastEnd;
        if (std::abs (pos - lastEnd) > 1.0) from = pos - 1.5;   // 再生開始・位置の移動: 少し手前から拾う
        lastEnd = end;
        const bool song = songMode && pr.song.totalBars() > 0;
        const int tpbLive = pr.slot[static_cast<size_t> (liveSlot)].ticksPerBar();
        const long bar = song ? barAtTick (pr, pos) : static_cast<long> (std::floor (pos / tpbLive));

        // フィルのボタン: 間に合えばこの小節、間に合わなければ次の小節
        if (pendingFill >= 0)
        {
            if (! song && pendingFill < static_cast<int> (fills().size()))
            {
                const int fillTicks = std::min (fills()[static_cast<size_t> (pendingFill)].beats, pr.slot[static_cast<size_t> (liveSlot)].beats) * kTicks;
                const double inBar = pos - static_cast<double> (bar) * tpbLive;
                manualFill = pendingFill;
                manualFillBar = inBar <= tpbLive - fillTicks + 1.0 ? bar : bar + 1;
            }
            pendingFill = -1;
        }

        const Perform perf { v[p_swing], v[p_human], v[p_comp], v[p_softness] };
        const float msPerTick = static_cast<float> (1.0 / (ticksPerSample * sr) * 1000.0);

        for (long b = bar - 1; b <= bar + 2; ++b)
        {
            if (b < 0) continue;
            const Where w = song ? whereInSong (pr, b) : whereInLoop (pr, liveSlot, b, manualFillBar, manualFill);
            if (b == bar)
            {
                currentTick = std::max (0.0, pos - w.barStart);
                currentSlot = w.slot;
                currentSection = w.section;
                currentBar = b;
                currentBarInSection = w.barInSection;
                currentPatternBar = w.plan.patternBar;
            }
            if (w.barStart > end + 8.0 || w.barStart + w.barTicks < from - 8.0) continue;
            renderBar (w.plan, perf, msPerTick, barEvents);
            for (int i = 0; i < barEvents.n; ++i)
            {
                const auto& e = barEvents.ev[static_cast<size_t> (i)];
                double t = w.barStart + e.tick;
                if (t < 0) t = 0;
                if (t < from || t >= end || eventCount >= kMaxEvents) continue;
                const int at = std::max (0, std::min (numSamples - 1, static_cast<int> ((t - pos) / ticksPerSample)));
                const int length = e.length > 0 ? static_cast<int> (e.length / ticksPerSample) : 0;
                events[static_cast<size_t> (eventCount++)] = { at, e.inst, e.vel, length };
            }
        }
        std::sort (events.begin(), events.begin() + eventCount, [] (const SeqEvent& a, const SeqEvent& b) { return a.sample < b.sample; });
    }

    int getEventCount() const { return eventCount; }
    const SeqEvent& getEvent (int i) const { return events[static_cast<size_t> (i)]; }
    void playEvents() { for (int i = 0; i < eventCount; ++i) trigger (events[static_cast<size_t> (i)].inst, events[static_cast<size_t> (i)].vel, events[static_cast<size_t> (i)].sample, events[static_cast<size_t> (i)].length); }
    void clearEvents() { eventCount = 0; }
    void requestFill (int index) { pendingFill = index; }

    double currentTick = -1;
    int currentSlot = 0, currentSection = -1, currentBarInSection = 0, currentPatternBar = 0;
    long currentBar = 0;
    std::array<float, kNumInst> flash {};

    // ───── 音を作る ─────
    void render (float* left, float* right, int n)
    {
        std::fill (left, left + n, 0.0f);
        std::fill (right, right + n, 0.0f);
        for (int done = 0; done < n; done += kChunk)
            renderChunk (left + done, right + done, std::min (kChunk, n - done));
    }

private:
    static constexpr int kChunk = 256;

    struct Voice
    {
        bool active = false;
        int inst = 0, delay = 0, pos = 0, sweepLength = 0, fadeAt = -1;
        long age = 0;
        float gain = 1, fade = 1, damp = 1;
        int dampAt = -1;
        const Sound* sound = nullptr;
        int offset = 0;
        float rate = 1, tone = 1, peakAt = 0.4f, brush = 0.5f;
        float zl = 0, zr = 0;
    };

    void renderChunk (float* left, float* right, int n)
    {
        float sendL[kChunk] {}, sendR[kChunk] {};
        const float groupGain[kNumGroups] = { v[p_kickLevel], v[p_snareLevel], v[p_hatLevel], v[p_rideLevel], v[p_tomLevel], v[p_percLevel], v[p_extraLevel] };
        const float width = v[p_width] * 1.35f;
        const float fadeStep = 1.0f / (0.025f * sr);
        const float dampStep = std::exp (-6.91f / (1.3f * sr));

        for (auto& voice : voices)
        {
            if (! voice.active) continue;
            const auto& info = kInst[voice.inst];
            const float level = groupGain[info.group] * 1.4f * info.gain * voice.gain;
            const float pan = std::max (-1.0f, std::min (1.0f, info.pan * width));
            const float gl = level * std::cos ((pan + 1.0f) * kPi * 0.25f) * 1.2f;
            const float gr = level * std::sin ((pan + 1.0f) * kPi * 0.25f) * 1.2f;

            int i = 0;
            if (voice.delay > 0)
            {
                i = std::min (voice.delay, n);
                voice.delay -= i;
                if (voice.fadeAt >= 0) voice.fadeAt = std::max (0, voice.fadeAt - i);
                if (voice.dampAt >= 0) voice.dampAt = std::max (0, voice.dampAt - i);
                if (i >= n) continue;
            }
            const int size = voice.sweepLength > 0 ? voice.sweepLength : static_cast<int> (static_cast<float> (voice.sound->l.size()) / voice.rate);
            for (; i < n; ++i)
            {
                if (voice.pos >= size) { voice.active = false; break; }
                if (voice.fadeAt == 0) { voice.fade -= fadeStep; if (voice.fade <= 0) { voice.active = false; break; } }
                else if (voice.fadeAt > 0) --voice.fadeAt;

                float l, r;
                if (voice.sweepLength > 0)
                {
                    // 1回のストローク: 手が動き出して速くなり(音が大きく明るく)、折り返しでほぼ消える
                    const float x = static_cast<float> (voice.pos) / static_cast<float> (voice.sweepLength);
                    float env;
                    if (x < voice.peakAt) { const float a = std::sin (0.5f * kPi * x / voice.peakAt); env = a * a; }
                    else { const float c = std::cos (0.5f * kPi * (x - voice.peakAt) / (1.0f - voice.peakAt)); env = std::pow (std::max (0.0f, c), 2.6f); }
                    const size_t at = static_cast<size_t> (voice.offset + voice.pos) % voice.sound->l.size();
                    const float k = std::min (1.0f, 0.06f + 0.75f * env * voice.brush);
                    voice.zl += k * (voice.sound->l[at] - voice.zl);
                    l = r = voice.zl * env;
                }
                else
                {
                    const float read = static_cast<float> (voice.pos) * voice.rate;
                    const size_t i0 = static_cast<size_t> (read);
                    if (i0 + 1 >= voice.sound->l.size()) { voice.active = false; break; }
                    const float frac = read - static_cast<float> (i0);
                    const float rawL = voice.sound->l[i0] + (voice.sound->l[i0 + 1] - voice.sound->l[i0]) * frac;
                    const float rawR = voice.sound->r.empty() ? rawL : voice.sound->r[i0] + (voice.sound->r[i0 + 1] - voice.sound->r[i0]) * frac;
                    voice.zl += voice.tone * (rawL - voice.zl);
                    voice.zr += voice.tone * (rawR - voice.zr);
                    l = voice.zl;
                    r = voice.zr;
                }
                ++voice.pos;
                if (voice.dampAt == 0) voice.damp *= dampStep;
                else if (voice.dampAt > 0) --voice.dampAt;
                if (voice.damp < 0.01f) { voice.active = false; break; }
                l *= gl * voice.fade * voice.damp;
                r *= gr * voice.fade * voice.damp;
                left[i] += l;
                right[i] += r;
                sendL[i] += l * info.room;
                sendR[i] += r * info.room;
            }
        }

        room.set (v[p_roomSize]);
        const float wet = v[p_roomMix] * 2.6f;
        const float warmth = v[p_warmth], tape = v[p_tape], vinyl = v[p_vinyl];
        const float cutoff = 19000.0f * std::pow (0.17f, warmth);
        warm[0].lowpass (cutoff, 0.62f, sr);
        warm[1].lowpass (cutoff, 0.62f, sr);
        const float target = v[p_volume] * v[p_volume] * 2.4f;
        const int mask = 4095;

        for (int i = 0; i < n; ++i)
        {
            float wl, wr;
            room.process (sendL[i], sendR[i], wl, wr);
            float s[2] = { left[i] + wl * wet, right[i] + wr * wet };

            wowPhase += 0.55f / sr;  if (wowPhase >= 1) wowPhase -= 1;
            flutterPhase += 6.3f / sr; if (flutterPhase >= 1) flutterPhase -= 1;
            const float delay = 2.0f + tape * (0.0016f * sr * (1.0f + std::sin (kTwoPi * wowPhase)) + 0.00012f * sr * (1.0f + std::sin (kTwoPi * flutterPhase)));
            smoothDelay += 0.002f * (delay - smoothDelay);

            crackle *= 0.86f;
            if (noiseRng.uni() < 7.0f / sr) crackle = noiseRng.bi() * 0.6f;
            gain += 0.002f * (target - gain);

            for (int ch = 0; ch < 2; ++ch)
            {
                auto& buf = wowBuf[static_cast<size_t> (ch)];
                buf[static_cast<size_t> (wowPos)] = s[ch];
                float rp = static_cast<float> (wowPos) - smoothDelay;
                if (rp < 0) rp += 4096.0f;
                const int i0 = static_cast<int> (rp);
                const float frac = rp - static_cast<float> (i0);
                float x = buf[static_cast<size_t> (i0 & mask)] * (1 - frac) + buf[static_cast<size_t> ((i0 + 1) & mask)] * frac;
                const float drive = 1.0f + tape * 1.6f;
                x = std::tanh (x * drive) / drive;
                x = warm[static_cast<size_t> (ch)].process (x);
                x += vinyl * (noiseRng.bi() * 0.0045f + crackle * 0.05f);
                x *= gain;
                // 音が大きくなりすぎたときだけ丸める
                const float a = std::abs (x);
                if (a > 0.8f) x = (x > 0 ? 1.0f : -1.0f) * (0.8f + 0.19f * std::tanh ((a - 0.8f) / 0.19f));
                (ch == 0 ? left[i] : right[i]) = x;
            }
            wowPos = (wowPos + 1) & mask;
        }
    }

    float sr = 48000;
    const Bank* bank = nullptr;
    float v[kNumParams] {};
    std::array<Voice, kVoices> voices;
    std::array<int, kNumInst> roundRobin {};
    Rng rr { 5 }, noiseRng { 9 };
    long counter = 0;

    Room room;
    Biquad warm[2];
    std::array<std::vector<float>, 2> wowBuf;
    int wowPos = 0;
    float wowPhase = 0, flutterPhase = 0, smoothDelay = 2.0f, crackle = 0, gain = 0;

    BarEvents barEvents;
    std::array<SeqEvent, kMaxEvents> events {};
    int eventCount = 0;
    double lastEnd = -1.0e12;
    int pendingFill = -1, manualFill = -1;
    long manualFillBar = -1000;
};

} // namespace soi
