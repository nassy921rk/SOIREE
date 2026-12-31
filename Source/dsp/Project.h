// 曲データ(パターン A〜F と曲の構成)と、「いま何小節目か」の計算
#pragma once
#include "Library.h"

namespace soi
{

struct Project
{
    std::array<Pattern, kSlots> slot;
    std::array<int, kSlots> groove {};   // 読み込んだプリセットの番号(表示用。-1 は自作)
    std::array<int, kSlots> perc {};
    Song song;
    int loopFill = -1;                   // ループ再生のときに自動で入れるフィル
    int loopEvery = 4;
};

struct Where
{
    BarPlan plan;
    double barStart = 0;     // tick
    int barTicks = 48;
    int section = -1;        // 曲の何番目の区切りか
    int barInSection = 0;
    int slot = 0;
};

// bar 番目(0から)の小節が、何を鳴らすかを調べる(曲モード)
inline Where whereInSong (const Project& pr, long bar)
{
    Where w;
    const int total = pr.song.totalBars();
    if (total <= 0) return w;
    long loop = bar / total;
    long inSong = bar % total;
    if (inSong < 0) { inSong += total; --loop; }

    double songTicks = 0, before = 0;
    int counted = 0;
    for (int i = 0; i < pr.song.count; ++i)
    {
        const auto& s = pr.song.sections[static_cast<size_t> (i)];
        const Pattern& p = pr.slot[static_cast<size_t> (s.slot)];
        songTicks += static_cast<double> (s.bars) * p.ticksPerBar();
        if (w.section < 0 && inSong < counted + s.bars)
        {
            w.section = i;
            w.slot = s.slot;
            w.barInSection = static_cast<int> (inSong) - counted;
            w.barTicks = p.ticksPerBar();
            before = songTicks - static_cast<double> (s.bars - w.barInSection) * p.ticksPerBar();
        }
        counted += s.bars;
    }
    const auto& s = pr.song.sections[static_cast<size_t> (w.section)];
    w.barStart = static_cast<double> (loop) * songTicks + before;
    w.plan.pattern = &pr.slot[static_cast<size_t> (s.slot)];
    w.plan.patternBar = w.barInSection;
    w.plan.phraseBar = w.barInSection;
    w.plan.layer = s.layer;
    w.plan.crash = s.crash && w.barInSection == 0;
    w.plan.chime = s.chime && w.barInSection == 0;
    const bool last = w.barInSection == s.bars - 1;
    if (last) w.plan.ending = s.ending;
    const bool fillHere = last || (s.every > 0 && (w.barInSection + 1) % s.every == 0);
    if (fillHere && s.fill >= 0 && s.fill < static_cast<int> (fills().size()) && w.plan.ending == 0)
        w.plan.fill = &fills()[static_cast<size_t> (s.fill)];
    w.plan.seed = static_cast<std::uint32_t> (inSong * 7919 + 17);
    return w;
}

inline double songLengthTicks (const Project& pr)
{
    double t = 0;
    for (int i = 0; i < pr.song.count; ++i)
    {
        const auto& s = pr.song.sections[static_cast<size_t> (i)];
        t += static_cast<double> (s.bars) * pr.slot[static_cast<size_t> (s.slot)].ticksPerBar();
    }
    return t;
}

// tick の位置がある小節番号(曲モード)
inline long barAtTick (const Project& pr, double tick)
{
    const double len = songLengthTicks (pr);
    if (len <= 0) return 0;
    const long loop = static_cast<long> (std::floor (tick / len));
    double rest = tick - static_cast<double> (loop) * len;
    long bar = loop * pr.song.totalBars();
    for (int i = 0; i < pr.song.count; ++i)
    {
        const auto& s = pr.song.sections[static_cast<size_t> (i)];
        const int tpb = pr.slot[static_cast<size_t> (s.slot)].ticksPerBar();
        const double span = static_cast<double> (s.bars) * tpb;
        if (rest < span) return bar + static_cast<long> (rest / tpb);
        rest -= span;
        bar += s.bars;
    }
    return bar;
}

inline Where whereInLoop (const Project& pr, int slot, long bar, long manualFillBar, int manualFill)
{
    Where w;
    const Pattern& p = pr.slot[static_cast<size_t> (slot)];
    w.slot = slot;
    w.barTicks = p.ticksPerBar();
    w.barStart = static_cast<double> (bar) * w.barTicks;
    w.plan.pattern = &p;
    const long b = bar < 0 ? 0 : bar;
    w.plan.patternBar = static_cast<int> (b % p.bars);
    w.plan.phraseBar = static_cast<int> (b % 4096);
    w.barInSection = w.plan.patternBar;
    const int count = static_cast<int> (fills().size());
    if (bar == manualFillBar && manualFill >= 0 && manualFill < count)
        w.plan.fill = &fills()[static_cast<size_t> (manualFill)];
    else if (pr.loopFill >= 0 && pr.loopFill < count && pr.loopEvery > 0 && b % pr.loopEvery == pr.loopEvery - 1)
        w.plan.fill = &fills()[static_cast<size_t> (pr.loopFill)];
    w.plan.seed = static_cast<std::uint32_t> (b * 7919 + 17);
    return w;
}

inline void setSection (Song& song, int index, const Section& s) { song.sections[static_cast<size_t> (index)] = s; }

// 曲のひな形を読み込む(A〜D を差し替える)
inline void loadTemplate (Project& pr, int index)
{
    const auto& t = songTemplates()[static_cast<size_t> (index)];
    for (int i = 0; i < 4; ++i)
    {
        const int g = std::max (0, findGroove (t.slot[i].groove));
        loadGroove (g, pr.slot[static_cast<size_t> (i)]);
        pr.groove[static_cast<size_t> (i)] = g;
        const int layer = findPerc (t.slot[i].perc);
        if (layer >= 0) applyPercLayer (layer, pr.slot[static_cast<size_t> (i)]);
        pr.perc[static_cast<size_t> (i)] = layer;
    }
    pr.song.count = std::min (kMaxSections, static_cast<int> (t.sections.size()));
    for (int i = 0; i < pr.song.count; ++i)
    {
        const auto& s = t.sections[static_cast<size_t> (i)];
        setSection (pr.song, i, { s.slot, s.bars, findFill (s.fill), s.every, s.layer, s.crash, s.chime, s.ending });
    }
}

inline void initProject (Project& pr)
{
    pr.groove.fill (-1);
    pr.perc.fill (-1);
    loadTemplate (pr, 0);
    for (int i = 4; i < kSlots; ++i)
    {
        const int g = findGroove (i == 4 ? "Ipanema Soft" : "Waltz Brush");
        loadGroove (g, pr.slot[static_cast<size_t> (i)]);
        pr.groove[static_cast<size_t> (i)] = g;
    }
    pr.loopFill = -1;
    pr.loopEvery = 4;
}

} // namespace soi
