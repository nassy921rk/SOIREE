// リズムの形(パターン・フィル・曲の構成)と、「何小節目に何を鳴らすか」を作る部分。
// 演奏も MIDI 書き出しも、必ずここの renderBar() を通るので、聞いた音と書き出しが一致します。
#pragma once
#include <array>
#include <cstring>
#include "Common.h"
#include "Instruments.h"

namespace soi
{

inline constexpr int kTicks = 12;          // 1拍を12に分ける(16分=3、3連=4)
inline constexpr int kMaxBeats = 6;
inline constexpr int kMaxBars = 4;
inline constexpr int kCells = kTicks * kMaxBeats * kMaxBars;
inline constexpr int kSlots = 6;           // 曲に使えるパターン A〜F
inline constexpr int kMaxSections = 32;
inline constexpr const char* kSlotNames[kSlots] = { "A", "B", "C", "D", "E", "F" };

// 1マスの中身: 下位2ビット=強さ(0なし 1弱 2中 3強)、上位=叩き方
enum Art { artNone = 0, artFlam, artDrag, artDouble, artTriple, artLong, kNumArts };
inline constexpr const char* kArtNames[kNumArts] = { "Single", "Flam", "Drag", "Double", "Triplet", "Long swirl" };
inline std::uint8_t cellMake (int level, int art = artNone) { return static_cast<std::uint8_t> ((level & 3) | (art << 2)); }
inline int cellLevel (std::uint8_t c) { return c & 3; }
inline int cellArt (std::uint8_t c)   { return c >> 2; }
inline constexpr float kLevelVel[4] = { 0.0f, 0.30f, 0.60f, 0.90f };

struct Pattern
{
    int beats = 4;          // 1小節の拍数
    int bars = 2;           // パターンの長さ(小節)
    int division = 3;       // 画面の升目: 1拍を 2 / 3 / 4 / 6 に分ける
    bool comping = false;   // COMPING つまみで合いの手を足すか
    std::uint8_t cell[kNumInst][kCells] {};

    int ticksPerBar() const { return beats * kTicks; }
    int length() const { return ticksPerBar() * bars; }
    void clear() { std::memset (cell, 0, sizeof (cell)); }
    bool uses (int inst) const
    {
        for (int i = 0; i < length(); ++i) if (cell[inst][i] != 0) return true;
        return false;
    }
};

// ── 文字で書いた譜面を読む ──
// "o . . o.o" のように、拍ごとに空白で区切る。1拍の文字数がそのまま分割数(1,2,3,4,6)。
//   .=休み  g=弱  o=中  x=強  f=フラム  d=ドラッグ  w=2つ打ち  t=3つ打ち  s=長いスワール  |=飾り(無視)
struct Lane { int inst; const char* text; };

inline std::uint8_t charToCell (char c)
{
    switch (c)
    {
        case 'g': return cellMake (1);
        case 'o': return cellMake (2);
        case 'x': return cellMake (3);
        case 'f': return cellMake (2, artFlam);
        case 'd': return cellMake (2, artDrag);
        case 'w': return cellMake (2, artDouble);
        case 't': return cellMake (2, artTriple);
        case 's': return cellMake (2, artLong);
        case 'S': return cellMake (3, artLong);
        case 'z': return cellMake (1, artLong);
        default:  return 0;
    }
}

// 戻り値は書かれていた拍数
inline int parseLane (const char* text, std::uint8_t* cells, int maxTicks)
{
    int beat = 0;
    const char* p = text;
    while (*p != 0)
    {
        while (*p == ' ' || *p == '|') ++p;
        if (*p == 0) break;
        const char* start = p;
        while (*p != 0 && *p != ' ' && *p != '|') ++p;
        const int n = static_cast<int> (p - start);
        for (int i = 0; i < n; ++i)
        {
            const int tick = beat * kTicks + i * kTicks / n;
            const auto c = charToCell (start[i]);
            if (c != 0 && tick < maxTicks) cells[tick] = c;
        }
        ++beat;
    }
    return beat;
}

// ── 曲の構成 ──
enum Layer { layFull = 0, layNoPerc, layPercOnly, layCymbals, layNoKickSnare, layKitSoft, layQuiet, kNumLayers };
inline constexpr const char* kLayerNames[kNumLayers] = { "Full", "No perc", "Perc only", "Cymbals+Hat", "No kick/snare", "Kit soft", "All quiet" };

struct Section
{
    int slot = 0;
    int bars = 8;
    int fill = -1;        // フィル番号(-1 なし)。区切りの最後に入る
    int every = 0;        // 0=最後だけ、4/8=その小節数ごとにも入れる
    int layer = layFull;
    bool crash = false;   // 頭でシンバル
    bool chime = false;   // 頭でウインドチャイム
    int ending = 0;       // 0なし 1ブレイク(最後の拍で止める) 2締めの一発
};

struct Song
{
    std::array<Section, kMaxSections> sections {};
    int count = 0;
    int totalBars() const
    {
        int n = 0;
        for (int i = 0; i < count; ++i) n += sections[static_cast<size_t> (i)].bars;
        return n;
    }
};

struct Fill { const char* category; const char* name; int beats; std::vector<Lane> lanes; };

struct Perform
{
    float swing = 0.6f, human = 0.35f, comp = 0.25f, softness = 0.6f;
};

struct Event
{
    float tick;            // 小節の頭からの位置(人間味で少し前後する)
    std::uint8_t inst;
    float vel;
    float length;          // 長い音の長さ(tick)。0 なら普通の音
};

struct BarEvents
{
    static constexpr int kMax = 640;
    std::array<Event, kMax> ev;
    int n = 0;
    void add (float tick, int inst, float vel, float length = 0)
    {
        if (n < kMax && vel > 0.01f) ev[static_cast<size_t> (n++)] = { tick, static_cast<std::uint8_t> (inst), std::min (1.0f, vel), length };
    }
};

struct BarPlan
{
    const Pattern* pattern = nullptr;
    int patternBar = 0;
    const Fill* fill = nullptr;   // この小節の最後に入れるフィル
    int layer = layFull;
    bool crash = false, chime = false;
    int ending = 0;               // この小節に適用する終わり方
    std::uint32_t seed = 0;
    int phraseBar = 0;            // まとまり(4小節)の中で何小節目かを数えるための番号
};

inline bool layerAllows (int layer, int inst)
{
    const int g = kInst[inst].group;
    switch (layer)
    {
        case layNoPerc:      return g != gPerc;
        case layPercOnly:    return g == gPerc || g == gExtra;
        case layCymbals:     return g == gRide || g == gHat;
        case layNoKickSnare: return g != gKick && g != gSnare;
        default:             return true;
    }
}

// 跳ね: 拍の中の位置を後ろへずらす。8分の裏(6)は、SWING=1 で 3連より少し後ろまで
inline float swingTick (int tickInBeat, float swing, int division)
{
    if (division == 3 || division == 6) return static_cast<float> (tickInBeat);   // 3連で書かれた譜面はそのまま
    // 0→6、6→6+2.4*swing の折れ線(3連の位置=8 は swing≒0.83)
    const float mid = 6.0f + 2.4f * swing;
    const float t = static_cast<float> (tickInBeat);
    return t <= 6.0f ? t * mid / 6.0f : mid + (t - 6.0f) * (12.0f - mid) / 6.0f;
}

inline void addHit (BarEvents& out, float tick, int inst, float vel, int art, float ticksPerMs)
{
    switch (art)
    {
        case artFlam:   out.add (tick - 28.0f * ticksPerMs, inst, vel * 0.45f); out.add (tick, inst, vel); break;
        case artDrag:   out.add (tick - 70.0f * ticksPerMs, inst, vel * 0.34f); out.add (tick - 34.0f * ticksPerMs, inst, vel * 0.38f); out.add (tick, inst, vel); break;
        case artDouble: out.add (tick, inst, vel); out.add (tick + 1.5f, inst, vel * 0.68f); break;
        case artTriple: out.add (tick, inst, vel); out.add (tick + 1.333f, inst, vel * 0.62f); out.add (tick + 2.667f, inst, vel * 0.74f); break;
        default:        out.add (tick, inst, vel); break;
    }
}

// 1小節ぶんの音を作る。msPerTick は「何ミリ秒が 1 tick か」
inline void renderBar (const BarPlan& plan, const Perform& perf, float msPerTick, BarEvents& out)
{
    out.n = 0;
    if (plan.pattern == nullptr) return;
    const Pattern& p = *plan.pattern;
    const int tpb = p.ticksPerBar();
    const float ticksPerMs = 1.0f / std::max (0.01f, msPerTick);
    const int offset = (plan.patternBar % std::max (1, p.bars)) * tpb;

    const int fillTicks = plan.fill != nullptr ? std::min (plan.fill->beats, p.beats) * kTicks : 0;
    const int fillStart = tpb - fillTicks;
    const int breakStart = plan.ending == 1 ? tpb - 2 * kTicks : tpb + 1;
    const bool finalHit = plan.ending == 2;

    // 弱い音と強い音の差
    auto velocity = [&perf] (int level)
    {
        const float mid = 0.60f;
        return mid + (kLevelVel[level] - mid) * (0.45f + 0.9f * perf.softness);
    };

    // ───── 人が叩くときの強弱と揺れ ─────
    const float depth = 0.35f + 1.05f * perf.softness;   // DYNAMICS つまみ
    // 4小節でひとまとまり: 3小節目で少し引いて、4小節目で次へ向かって盛り上がる
    static constexpr float kPhrase[4] = { 0.95f, 0.99f, 0.93f, 1.05f };
    const int inPhrase = ((plan.phraseBar % 4) + 4) % 4;

    // 拍の中の位置や何拍目かによる強さの癖
    auto accent = [&] (int inst, int at)
    {
        const int inBeat = at % kTicks, beat = at / kTicks;
        float m;
        if (kInst[inst].group == gRide)
            m = inBeat == 0 ? (beat % 2 == 1 ? 1.12f : 0.86f) : 0.76f;          // チーン(弱) チッ(強)キ(ごく弱)
        else if (kInst[inst].group == gSnare || kInst[inst].group == gHat || inst == i_shaker || inst == i_shakerBk
                 || inst == i_cabasa || inst == i_maracas || inst == i_tamb || inst == i_pandJing)
            m = inBeat == 0 ? (beat % 2 == 1 ? 1.08f : 0.94f) : inBeat == 6 ? 0.82f : 0.68f;   // 利き手は強く、返しの手は弱く
        else
            m = inBeat == 0 ? (beat == 0 ? 1.05f : 0.95f) : 0.88f;
        float shape = kPhrase[inPhrase];
        if (inPhrase == 3) shape *= 0.95f + 0.11f * static_cast<float> (beat) / static_cast<float> (std::max (1, p.beats - 1));
        return 1.0f + (m * shape - 1.0f) * depth;
    };

    auto humanise = [&] (float tick, float& vel, int inst, std::uint32_t salt)
    {
        const float a = hash01 (plan.seed, salt, static_cast<std::uint32_t> (inst)) - 0.5f;
        const float b = hash01 (plan.seed, salt ^ 0x5555u, static_cast<std::uint32_t> (inst)) - 0.5f;
        vel *= 1.0f + b * 0.28f * perf.human;
        float ms = a * 9.0f * perf.human;
        // バンド全体のゆっくりした揺れ(拍ごと)。楽器がばらばらにではなく、一緒に前後する
        const auto beatNow = static_cast<std::uint32_t> (std::max (0.0f, tick) / static_cast<float> (kTicks));
        ms += (hash01 (plan.seed, beatNow, 77u) - 0.5f) * 11.0f * perf.human;
        ms -= (vel - 0.55f) * 7.0f * perf.human;                        // 強く叩くときは少し前のめり
        if (kInst[inst].group == gSnare) ms += 5.0f * perf.human;   // スネアはわずかに後ろ
        if (kInst[inst].group == gRide)  ms -= 3.0f * perf.human;   // ライドはわずかに前
        return tick + ms * ticksPerMs;
    };

    auto emit = [&] (int inst, int at, std::uint8_t c, int division, const std::uint8_t* row, int rowStart)
    {
        const int level = cellLevel (c), art = cellArt (c);
        if (level == 0 || ! layerAllows (plan.layer, inst)) return;
        if (at >= breakStart) return;
        float vel = velocity (level);
        const int inBeat = at % kTicks;
        float tick = static_cast<float> (at - inBeat) + swingTick (inBeat, perf.swing, division);
        if (plan.layer == layKitSoft && kInst[inst].group != gPerc) vel *= 0.72f;
        if (plan.layer == layQuiet) vel *= 0.62f;
        if (art == artLong && inst == i_swirl)
        {
            // ブラシでこする: 鳴らしっぱなしにせず、手の動き1回ずつに分ける
            int end = at + 1;
            while (end < tpb && (row == nullptr || cellArt (row[rowStart + end]) != artLong || cellLevel (row[rowStart + end]) == 0)) ++end;
            end = std::min (end, breakStart);
            const int stroke = msPerTick * kTicks < 330.0f ? 2 * kTicks : kTicks;   // 速い曲は2拍で1回
            for (int t = at; t < end; t += stroke)
            {
                const int beat = t / kTicks;
                const bool strong = stroke == kTicks ? beat % 2 == 1 : false;   // 2拍目・4拍目を強く
                float v = vel * (strong ? 1.2f : 0.6f) * kPhrase[inPhrase];
                v *= 1.0f + (hash01 (plan.seed, static_cast<std::uint32_t> (t), 61u) - 0.5f) * 0.3f;
                const float wait = (hash01 (plan.seed, static_cast<std::uint32_t> (t), 62u) - 0.5f) * 14.0f * perf.human * ticksPerMs;
                const float length = static_cast<float> (std::min (stroke, end - t)) * (strong ? 0.8f : 0.97f);
                out.add (std::max (0.0f, static_cast<float> (t) + wait), inst, v, length);
            }
            return;
        }
        if (art == artLong)
        {
            // 次の長い音か小節の終わりまで
            int end = at + 1;
            while (end < tpb && (row == nullptr || cellArt (row[rowStart + end]) != artLong || cellLevel (row[rowStart + end]) == 0)) ++end;
            end = std::min (end, breakStart);
            out.add (static_cast<float> (at), inst, vel, static_cast<float> (end - at));
            return;
        }
        // ライドの「チッキ」の小さい音は、消えてしまわないように底上げする
        if (kInst[inst].group == gRide) vel = 0.28f + 0.72f * vel;
        vel *= accent (inst, at);
        // フィルは最後へ向かって強くなる
        if (row == nullptr && fillTicks > 0)
            vel *= 0.82f + 0.34f * static_cast<float> (at - fillStart) / static_cast<float> (fillTicks);
        vel *= 1.0f + (hash01 (plan.seed, static_cast<std::uint32_t> (at), 31u + static_cast<std::uint32_t> (inst)) - 0.5f) * 0.2f;
        tick = humanise (tick, vel, inst, static_cast<std::uint32_t> (at + 1));
        addHit (out, tick, inst, vel, art, ticksPerMs);
    };

    // 本体
    for (int inst = 0; inst < kNumInst; ++inst)
    {
        const std::uint8_t* row = p.cell[inst];
        for (int i = 0; i < tpb; ++i)
        {
            if (row[offset + i] == 0) continue;
            // フィルの間は、ドラムセットは休んで、パーカッションとハットの足は続ける
            if (i >= fillStart && kInst[inst].group != gPerc && inst != i_hatF && inst != i_swirl) continue;
            if (finalHit && i >= kTicks) continue;
            emit (inst, i, row[offset + i], p.division, row, offset);
        }
    }

    // フィル
    if (plan.fill != nullptr && ! finalHit)
    {
        for (const auto& lane : plan.fill->lanes)
        {
            std::uint8_t tmp[kTicks * 8] {};
            parseLane (lane.text, tmp, plan.fill->beats * kTicks);
            const int skip = plan.fill->beats * kTicks - fillTicks;
            // フィルが3連系か16分系かは、書かれた位置で判断する
            bool triplet = false;
            for (int i = 0; i < plan.fill->beats * kTicks; ++i)
                if (tmp[i] != 0 && (i % 4) == 0 && (i % kTicks) != 0) triplet = true;
            for (int i = 0; i < fillTicks; ++i)
                if (tmp[skip + i] != 0)
                    emit (lane.inst, fillStart + i, tmp[skip + i], triplet ? 3 : 4, nullptr, 0);
        }
    }

    // 合いの手(ジャズの左手): 小節ごとに違う場所へ、弱い音を足す
    if (p.comping && perf.comp > 0.001f && ! finalHit && plan.layer != layPercOnly && plan.layer != layCymbals && plan.layer != layNoKickSnare)
    {
        for (int beat = 0; beat < p.beats; ++beat)
        {
            for (int k = 0; k < 2; ++k)
            {
                const int at = beat * kTicks + (k == 0 ? 8 : 4);
                if (at >= fillStart || at >= breakStart) continue;
                const std::uint32_t salt = static_cast<std::uint32_t> (900 + beat * 2 + k);
                const float roll = hash01 (plan.seed, salt, 7);
                if (roll > perf.comp * (k == 0 ? 0.38f : 0.13f)) continue;
                const float pick = hash01 (plan.seed, salt, 8);
                const int inst = pick < 0.55f ? i_brushTap : pick < 0.8f ? i_rim : i_kick;
                float vel = 0.24f + 0.22f * hash01 (plan.seed, salt, 9);
                if (plan.layer == layQuiet) vel *= 0.6f;
                const float tick = humanise (static_cast<float> (at), vel, inst, salt);
                out.add (tick, inst, vel);
            }
        }
    }

    if (plan.crash && ! finalHit) { out.add (0.0f, i_crash, 0.62f); out.add (0.0f, i_kick, 0.55f); }
    if (plan.chime) out.add (0.0f, i_chimes, 0.6f);
    if (finalHit)
    {
        out.add (0.0f, i_crash, 0.66f);
        out.add (0.0f, i_ride, 0.5f);
        out.add (0.0f, i_kick, 0.7f);
        out.add (0.0f, i_brushSlap, 0.6f);
    }
    // ブレイクの締めのひと言
    if (plan.ending == 1)
    {
        out.add (static_cast<float> (breakStart), i_brushSlap, 0.7f);
        out.add (static_cast<float> (breakStart), i_kick, 0.6f);
    }
}

} // namespace soi
