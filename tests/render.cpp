// 音と曲の構成の自動テスト。 引数にフォルダーを渡すと、試聴用の WAV も書き出します。
#include "../Source/dsp/Engine.h"
#include "../Source/Samples.h"
#include <chrono>
#include <cstdio>
#include <memory>
#include <string>
#if defined(__SSE__) || defined(_M_X64)
 #include <xmmintrin.h>
#endif

using namespace soi;

static int failures = 0;
static void check (bool ok, const std::string& what)
{
    if (! ok) { ++failures; std::printf ("NG  %s\n", what.c_str()); }
}

static void writeWav (const std::string& path, const std::vector<float>& l, const std::vector<float>& r, int sr)
{
    FILE* f = std::fopen (path.c_str(), "wb");
    if (f == nullptr) return;
    auto u32 = [f] (std::uint32_t x) { std::fwrite (&x, 4, 1, f); };
    auto u16 = [f] (std::uint16_t x) { std::fwrite (&x, 2, 1, f); };
    const auto bytes = static_cast<std::uint32_t> (l.size() * 4);
    std::fwrite ("RIFF", 1, 4, f); u32 (36 + bytes); std::fwrite ("WAVEfmt ", 1, 8, f);
    u32 (16); u16 (1); u16 (2); u32 (static_cast<std::uint32_t> (sr)); u32 (static_cast<std::uint32_t> (sr * 4)); u16 (4); u16 (16);
    std::fwrite ("data", 1, 4, f); u32 (bytes);
    for (size_t i = 0; i < l.size(); ++i)
        for (float x : { l[i], r[i] })
            u16 (static_cast<std::uint16_t> (static_cast<std::int16_t> (std::max (-1.0f, std::min (1.0f, x)) * 32767.0f)));
    std::fclose (f);
}

struct Out { std::vector<float> l, r; int events = 0; };

static Out play (Engine& e, const Project& pr, int slot, bool song, float tempo, double seconds, int sr, int fillAtBlock = -1, int fillIndex = -1)
{
    float values[kNumParams];
    for (int i = 0; i < kNumParams; ++i) values[i] = kParams[i].def;
    values[p_tempo] = tempo;
    e.setValues (values);
    e.allSoundOff();
    e.stopSequence();
    Out o;
    const int block = 512, total = static_cast<int> (seconds * sr);
    o.l.resize (static_cast<size_t> (total));
    o.r.resize (static_cast<size_t> (total));
    const double tps = tempo / 60.0 * kTicks / sr;
    for (int done = 0, b = 0; done < total; done += block, ++b)
    {
        const int n = std::min (block, total - done);
        if (b == fillAtBlock) e.requestFill (fillIndex);
        e.sequence (pr, slot, song, done * tps, tps, n);
        o.events += e.getEventCount();
        e.playEvents();
        e.render (o.l.data() + done, o.r.data() + done, n);
    }
    return o;
}

static float peakOf (const Out& o)
{
    float p = 0;
    for (size_t i = 0; i < o.l.size(); ++i) p = std::max ({ p, std::abs (o.l[i]), std::abs (o.r[i]) });
    return p;
}

int main (int argc, char** argv)
{
   #if defined(__SSE__) || defined(_M_X64)
    _mm_setcsr (_mm_getcsr() | 0x8040);
   #endif
    const int sr = 48000;
    auto bank = std::make_unique<Bank> (sr, loadRecordedSample);
    const auto t0 = std::chrono::steady_clock::now();
    bank->buildAll();
    std::printf ("sound generation: %.1f s\n", std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count());

    // 楽器: 全部の音が出て、壊れた値がない
    for (int i = 0; i < kNumInst; ++i)
    {
        const auto& s = bank->get (i);
        for (const auto& snd : s.sounds)
        {
            float peak = 0;
            bool finite = true;
            for (float x : snd.l) { peak = std::max (peak, std::abs (x)); finite = finite && std::isfinite (x); }
            check (finite && peak > 0.001f && peak <= 2.05f, std::string ("instrument ") + kInst[i].name);
        }
        for (int j = i + 1; j < kNumInst; ++j) check (kInst[i].note != kInst[j].note, std::string ("duplicate MIDI note ") + kInst[i].name);
    }

    check (bank->getMissing() == 0, "all recordings are included");
    // ライドとブラシは、弱く叩くと小さく、強く叩くと大きい
    for (const auto& rec : kRecorded)
    {
        if (rec.layers < 2) continue;
        auto peakAt = [&] (int layer)
        {
            float p = 0;
            for (int t = 0; t < rec.takes; ++t)
                for (float x : bank->get (rec.inst).get (layer, t).l) p = std::max (p, std::abs (x));
            return p;
        };
        check (peakAt (rec.layers - 1) > peakAt (0) * 1.8f, std::string ("dynamics ") + kInst[rec.inst].name);
    }

    // プリセット: 拍の数が譜面と合い、中身がある
    auto checkLanes = [] (const std::vector<Lane>& lanes, int beats, int bars, const std::string& name)
    {
        for (const auto& lane : lanes)
        {
            std::uint8_t tmp[kCells] {};
            const int n = parseLane (lane.text, tmp, kCells);
            check (n > 0 && (n % beats == 0 || beats % n == 0) && n <= beats * bars,
                   name + ": " + kInst[lane.inst].name + " has " + std::to_string (n) + " beats");
        }
    };
    static Project pr;
    for (const auto& g : grooves())
    {
        checkLanes (g.lanes, g.beats, g.bars, g.name);
        check (g.beats >= 3 && g.beats <= kMaxBeats && g.bars <= kMaxBars, std::string ("size ") + g.name);
    }
    for (const auto& p : percLayers()) checkLanes (p.lanes, p.beats, p.bars, p.name);
    for (const auto& f : fills()) checkLanes (f.lanes, f.beats, 1, f.name);
    for (const auto& t : songTemplates())
    {
        for (const auto& s : t.slot) check (findGroove (s.groove) >= 0 && (s.perc == nullptr || findPerc (s.perc) >= 0), std::string ("template ") + t.name);
        for (const auto& s : t.sections) check (s.fill == nullptr || findFill (s.fill) >= 0, std::string ("template fill ") + t.name);
    }
    std::printf ("presets: %zu grooves, %zu percussion layers, %zu fills, %zu song templates\n",
                 grooves().size(), percLayers().size(), fills().size(), songTemplates().size());

    auto engine = std::make_unique<Engine>();
    engine->prepare (sr, bank.get());

    // すべての叩き方を鳴らして、音が出て割れないこと
    initProject (pr);
    float loudest = 0;
    for (size_t i = 0; i < grooves().size(); ++i)
    {
        loadGroove (static_cast<int> (i), pr.slot[0]);
        const auto o = play (*engine, pr, 0, false, static_cast<float> (grooves()[i].tempo), 3.0, sr);
        const float p = peakOf (o);
        loudest = std::max (loudest, p);
        check (p > 0.03f && p < 0.995f && o.events > 0, std::string ("groove ") + grooves()[i].name);
    }
    std::printf ("loudest groove peak: %.2f\n", loudest);

    // 曲の構成: 小節番号と位置が行き来できる(拍子が混ざっても)
    initProject (pr);
    loadGroove (findGroove ("Waltz Brush"), pr.slot[1]);
    long total = pr.song.totalBars();
    for (long b = 0; b < total * 2 + 3; ++b)
    {
        const auto w = whereInSong (pr, b);
        check (barAtTick (pr, w.barStart) == b && barAtTick (pr, w.barStart + w.barTicks - 0.01) == b, "song position bar " + std::to_string (b));
    }

    // ブロックの区切り方を変えても、同じ音数が鳴る
    initProject (pr);
    auto countEvents = [&] (int block, bool song)
    {
        float values[kNumParams];
        for (int i = 0; i < kNumParams; ++i) values[i] = kParams[i].def;
        engine->setValues (values);
        engine->stopSequence();
        int count = 0;
        const double tps = 132.0 / 60.0 * kTicks / sr;
        const long samples = static_cast<long> (48.0 * 16 / tps);
        for (long done = 0; done < samples; done += block)
        {
            engine->sequence (pr, 0, song, static_cast<double> (done) * tps, tps, static_cast<int> (std::min<long> (block, samples - done)));
            count += engine->getEventCount();
        }
        return count;
    };
    for (bool song : { false, true })
    {
        const int a = countEvents (64, song), b = countEvents (2048, song), c = countEvents (441, song);
        check (a == b && b == c && a > 0, "block size independence " + std::to_string (a) + " " + std::to_string (b) + " " + std::to_string (c));
    }

    // フィルのボタン: 押すと音が変わる
    loadGroove (findGroove ("Classic Ride"), pr.slot[0]);
    {
        const auto plain = play (*engine, pr, 0, false, 120.0f, 4.0, sr);
        const auto filled = play (*engine, pr, 0, false, 120.0f, 4.0, sr, 5, findFill ("Tom Melody"));
        check (plain.events != filled.events, "manual fill changes the bar");
    }

    // 音量の釣り合いを表示(楽器を1つずつ鳴らして測る)
    for (const char* name : { "Classic Ride", "After Dinner", "Spang-a-lang Brush", "Midnight Ballad" })
    {
        const auto& g = grooves()[static_cast<size_t> (findGroove (name))];
        std::printf ("%s:\n", name);
        for (int inst = 0; inst < kNumInst; ++inst)
        {
            loadGroove (findGroove (name), pr.slot[0]);
            if (! pr.slot[0].uses (inst)) continue;
            pr.slot[0].comping = false;
            for (int other = 0; other < kNumInst; ++other)
                if (other != inst) std::fill (std::begin (pr.slot[0].cell[other]), std::end (pr.slot[0].cell[other]), std::uint8_t (0));
            const auto o = play (*engine, pr, 0, false, static_cast<float> (g.tempo), 8.0, sr);
            double sum = 0;
            for (float x : o.l) sum += static_cast<double> (x) * x;
            std::printf ("   %-12s peak %6.1f dB   rms %6.1f dB\n", kInst[inst].name,
                         20 * std::log10 (peakOf (o) + 1e-9f), 10 * std::log10 (sum / static_cast<double> (o.l.size()) + 1e-12));
        }
    }

    if (argc > 1)
    {
        const std::string dir = argv[1];
        auto save = [&] (const std::string& name, const Out& o) { writeWav (dir + "/" + name + ".wav", o.l, o.r, sr); };
        struct Demo { const char* file; int tmpl; float seconds; };
        for (const auto& d : { Demo { "demo_1_jazz", 0, 40.0f }, Demo { "demo_2_bossa", 1, 36.0f }, Demo { "demo_3_ballad", 2, 34.0f }, Demo { "demo_4_samba", 4, 30.0f } })
        {
            loadTemplate (pr, d.tmpl);
            // 試聴用に、前置きを飛ばして短い区切りでフィルまで聞けるようにする
            pr.song.sections[0] = pr.song.sections[1];
            pr.song.sections[0].bars = 8;
            pr.song.sections[1] = pr.song.sections[3];
            pr.song.sections[1].bars = 8;
            pr.song.count = 2;
            save (d.file, play (*engine, pr, 0, true, static_cast<float> (songTemplates()[static_cast<size_t> (d.tmpl)].tempo), d.seconds, sr));
        }
        // ライドだけ / ブラシだけ(聴いて確かめる用)
        auto solo = [&] (const char* groove, std::initializer_list<int> keep, const char* file)
        {
            initProject (pr);
            loadGroove (findGroove (groove), pr.slot[0]);
            pr.slot[0].comping = false;
            for (int i = 0; i < kNumInst; ++i)
                if (std::find (keep.begin(), keep.end(), i) == keep.end())
                    std::fill (std::begin (pr.slot[0].cell[i]), std::end (pr.slot[0].cell[i]), std::uint8_t (0));
            save (file, play (*engine, pr, 0, false, static_cast<float> (grooves()[static_cast<size_t> (findGroove (groove))].tempo), 14.0, sr));
        };
        solo ("Classic Ride", { i_ride }, "solo_ride_stick");
        solo ("Spang-a-lang Brush", { i_rideBrush }, "solo_ride_brush");
        solo ("After Dinner", { i_brushTap, i_swirl }, "solo_brush_snare");

        // 主な楽器を1つずつ
        std::vector<float> l, r;
        float values[kNumParams];
        for (int i = 0; i < kNumParams; ++i) values[i] = kParams[i].def;
        engine->setValues (values);
        engine->allSoundOff();
        for (int inst : { i_ride, i_ride, i_ride, i_rideBell, i_rideBrush, i_brushTap, i_brushSlap, i_rim, i_hatF, i_hatO, i_kick, i_crash, i_shaker, i_pandLow, i_pandJing, i_surdoO, i_congaO, i_cuicaHi, i_agogoHi, i_triO, i_chimes })
        {
            std::vector<float> a (sr * 3 / 2), b (sr * 3 / 2);
            engine->trigger (inst, 0.7f);
            engine->render (a.data(), b.data(), static_cast<int> (a.size()));
            l.insert (l.end(), a.begin(), a.end());
            r.insert (r.end(), b.begin(), b.end());
        }
        writeWav (dir + "/demo_0_instruments.wav", l, r, sr);
    }

    std::printf (failures == 0 ? "ALL TESTS PASSED\n" : "%d TEST(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
