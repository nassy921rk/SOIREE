// プリセット集: 叩き方(GROOVES)、パーカッションの重ね(PERC)、フィル(FILLS)、曲のひな形(SONGS)
// 譜面の書き方は Groove.h の parseLane() を参照。短い譜面は、パターンの終わりまで繰り返します。
#pragma once
#include "Groove.h"

namespace soi
{

struct Groove
{
    const char* category;
    const char* name;
    int beats, bars, division, tempo;
    float swing;
    bool comping;
    std::vector<Lane> lanes;
};

struct PercLayer { const char* category; const char* name; int beats, bars, division; std::vector<Lane> lanes; };

#define L(id, text) Lane { i_##id, text }

// よく使う形
#define RIDE_STD   L(ride, "o xg o xg")
#define FOOT24     L(hatF, ". o . o")
#define FEATHER    L(kick, "g g g g")

inline const std::vector<Groove>& grooves()
{
    static const std::vector<Groove> list =
    {
        // ───── BRUSH SWING ─────
        { "Brush Swing", "Soft Circle",       4, 1, 2, 120, 0.80f, true,  { L(swirl, "s . s ."), L(brushTap, ". o . o"), FOOT24, FEATHER } },
        { "Brush Swing", "After Dinner",      4, 2, 2, 112, 0.85f, true,  { L(swirl, "s . s ."), L(brushTap, ". o . oo | . o .g o"), FOOT24, L(kick, "g . g . | g . g .g") } },
        { "Brush Swing", "Window Seat",       4, 2, 2, 126, 0.75f, true,  { L(swirl, "s s s s"), L(brushTap, ". xg . o | .g o .g o"), FOOT24, FEATHER } },
        { "Brush Swing", "Spang-a-lang Brush",4, 1, 2, 132, 0.80f, true,  { L(rideBrush, "o xg o xg"), L(swirl, "s . s ."), FOOT24, FEATHER } },
        { "Brush Swing", "Two Feel",          4, 2, 2, 128, 0.80f, true,  { L(swirl, "s . s ."), L(brushTap, ". o . o | . o . og"), FOOT24, L(kick, "o . g .") } },
        { "Brush Swing", "Club Walk",         4, 2, 2, 144, 0.75f, true,  { L(swirl, "s s s s"), L(brushTap, "g og g og | g og .o og"), FOOT24, FEATHER } },
        { "Brush Swing", "Tap Dancer",        4, 2, 2, 150, 0.70f, true,  { L(brushTap, "g xg g xg | g xg og xg"), FOOT24, FEATHER } },
        { "Brush Swing", "Lazy Sunday",       4, 2, 2,  96, 0.88f, true,  { L(swirl, "s . . ."), L(brushTap, ". o .g o | . o . oo"), FOOT24, L(kick, "g . . g") } },
        { "Brush Swing", "Charleston Brush",  4, 1, 2, 138, 0.80f, false, { L(swirl, "s . s ."), L(brushSlap, "o .o . ."), FOOT24, FEATHER } },
        { "Brush Swing", "Backbeat Brush",    4, 1, 2, 118, 0.70f, true,  { L(swirl, "s . s ."), L(brushSlap, ". o . o"), L(kick, "o . o ."), L(hatF, ". o . o") } },

        { "Brush Swing", "Velvet Booth",      4, 2, 2, 104, 0.85f, true,  { L(swirl, "s . s ."), L(brushTap, ". o .g og | . o . o"), FOOT24, L(kick, "g . g . | g .g g .") } },
        { "Brush Swing", "Side Street",       4, 2, 2, 134, 0.75f, true,  { L(swirl, "s . s ."), L(brushSlap, ". . .o . | . . . .o"), L(brushTap, ". o . o"), FOOT24, FEATHER } },
        { "Brush Swing", "Feather Step",      4, 2, 2, 158, 0.65f, true,  { L(brushTap, "g og .g og | g og g ox"), L(swirl, "s . s ."), FOOT24, FEATHER } },
        { "Brush Swing", "Quiet Trio",        4, 2, 2, 120, 0.82f, true,  { L(swirl, "s s s s"), L(hatF, ". o . o"), L(kick, "g . . . | g . . .g") } },

        // ───── RIDE SWING ─────
        { "Ride Swing", "Classic Ride",       4, 1, 2, 140, 0.80f, true,  { RIDE_STD, FOOT24, FEATHER } },
        { "Ride Swing", "Cool Quintet",       4, 2, 2, 132, 0.78f, true,  { RIDE_STD, FOOT24, FEATHER, L(rim, ". . . o") } },
        { "Ride Swing", "Comping A",          4, 2, 2, 144, 0.75f, true,  { RIDE_STD, FOOT24, FEATHER, L(brushTap, ".g . .o . | . .g . .o") } },
        { "Ride Swing", "Comping B",          4, 2, 2, 152, 0.70f, true,  { RIDE_STD, FOOT24, FEATHER, L(snare, ". .g . . | .g . .g ."), L(rim, ". . . . | . . . o") } },
        { "Ride Swing", "Charleston Comp",    4, 1, 2, 140, 0.80f, false, { RIDE_STD, FOOT24, FEATHER, L(snare, "g .o . .") } },
        { "Ride Swing", "Skip Beat",          4, 2, 2, 146, 0.75f, true,  { L(ride, "o xg og xg | og xg o xg"), FOOT24, FEATHER } },
        { "Ride Swing", "Quarter Ride",       4, 1, 2, 136, 0.80f, true,  { L(ride, "o x o x"), FOOT24, FEATHER, L(rim, ". . . .o") } },
        { "Ride Swing", "Bell Accent",        4, 2, 2, 138, 0.75f, true,  { RIDE_STD, L(rideBell, ". . . . | . . .o ."), FOOT24, FEATHER } },
        { "Ride Swing", "Hi-Hat Swing",       4, 1, 2, 126, 0.80f, true,  { L(hatC, "o . o ."), L(hatO, ". og . og"), L(hatF, ". o . o"), FEATHER } },
        { "Ride Swing", "Half Note Two",      4, 1, 2, 130, 0.80f, true,  { RIDE_STD, FOOT24, L(kick, "o . o ."), L(rim, ". . . o") } },

        { "Ride Swing", "Broken Time",        4, 4, 2, 148, 0.65f, true,  { L(ride, "o og o xg | og o og o | o xg og o | .o og o xg"), L(hatF, ". o . o | . . o . | . o . o | o . . o"), L(kick, "g . . g") } },
        { "Ride Swing", "Shuffle Ride",       4, 1, 2, 124, 0.85f, false, { L(ride, "og xg og xg"), L(rim, ". o . o"), L(kick, "o g o g"), FOOT24 } },
        { "Ride Swing", "Blue Comping",       4, 2, 2, 118, 0.82f, false, { RIDE_STD, FOOT24, FEATHER, L(snare, ". .o . .g | .g . .o .") } },
        { "Ride Swing", "Open Air Ride",      4, 2, 2, 168, 0.60f, true,  { RIDE_STD, FOOT24, L(kick, "g . . . | . . g ."), L(hatO, ". . . . | . . . .g") } },

        // ───── BALLAD ─────
        { "Ballad", "Midnight Ballad",        4, 1, 3,  62, 0.6f, false, { L(swirl, "s s s s"), L(brushTap, ". o . o"), L(hatF, ". g . g"), L(kick, "g . g .") } },
        { "Ballad", "Triplet Whisper",        4, 2, 3,  58, 0.6f, false, { L(swirl, "s . s ."), L(brushTap, "g.g o.g g.g o.g"), L(hatF, ". o . o"), L(kick, "g . . . | g . . ..g") } },
        { "Ballad", "Slow Stir",              4, 1, 2,  54, 0.8f, false, { L(swirl, "s . s ."), L(hatF, ". o . o"), L(kick, "g . g .") } },
        { "Ballad", "Candle Ride",            4, 2, 3,  66, 0.6f, false, { L(rideBrush, "o o.o o o.o"), L(swirl, "s . s ."), L(hatF, ". o . o"), L(kick, "g . g .") } },
        { "Ballad", "Twelve Eight",           4, 1, 3,  60, 0.6f, false, { L(rideBrush, "ogg ogg ogg ogg"), L(rim, ". . . o"), L(swirl, "s . s ."), L(kick, "o . g.g .") } },
        { "Ballad", "Double Time Feel",       4, 1, 2,  64, 0.7f, false, { L(swirl, "s . s ."), L(brushTap, "gg og gg og"), L(hatF, "o o o o"), L(kick, "o . g .") } },
        { "Ballad", "Moonlit Rim",            4, 2, 2,  70, 0.5f, false, { L(rim, ". . o . | . . o .g"), L(swirl, "s . s ."), L(hatF, ". o . o"), L(kick, "o . .g . | o . .g o") } },

        { "Ballad", "Harbour Lights",         4, 2, 2,  72, 0.75f, false, { L(swirl, "s . s ."), L(brushTap, ". o . .o | . o . og"), L(hatF, ". o . o"), L(kick, "g . g . | g . g .g") } },
        { "Ballad", "Ride Ballad",            4, 2, 3,  64, 0.6f,  false, { L(ride, "o o.g o o.g"), L(hatF, ". o . o"), L(kick, "g g g g"), L(rim, ". . . . | . . . o..") } },

        // ───── UP TEMPO ─────
        { "Up Tempo", "Fast Brushes",         4, 1, 2, 220, 0.45f, true,  { L(swirl, "s . s ."), L(brushTap, ". xg . xg"), FOOT24, FEATHER } },
        { "Up Tempo", "Fast Ride",            4, 1, 2, 216, 0.45f, true,  { RIDE_STD, FOOT24, L(kick, "g . g .") } },
        { "Up Tempo", "Bop Night",            4, 2, 2, 200, 0.50f, true,  { RIDE_STD, FOOT24, L(snare, ". .g . .g | g . .o ."), L(kick, ". . . .o | . . . .") } },
        { "Up Tempo", "Running Brushes",      4, 1, 2, 232, 0.35f, false, { L(brushTap, "gg xg gg xg"), L(swirl, "s . s ."), FOOT24, L(kick, "g . g .") } },
        { "Up Tempo", "Gypsy Pompe",          4, 1, 2, 208, 0.55f, false, { L(brushTap, "g xg g xg"), L(hatF, ". o . o"), L(kick, "o . o .") } },
        { "Up Tempo", "Old Time Two",         4, 1, 2, 196, 0.60f, false, { L(rim, ". o . o"), L(woodHi, ". .g . .g"), L(kick, "o . o ."), L(hatF, ". o . o") } },

        // ───── JAZZ WALTZ ─────
        { "Jazz Waltz", "Waltz Brush",        3, 1, 2, 138, 0.75f, true,  { L(swirl, "s . ."), L(brushTap, ". o o"), L(hatF, ". o ."), L(kick, "o . .") } },
        { "Jazz Waltz", "Waltz Ride",         3, 1, 2, 150, 0.75f, true,  { L(ride, "o xg o"), L(hatF, ". o ."), L(kick, "g . .") } },
        { "Jazz Waltz", "Waltz Lilt",         3, 2, 2, 132, 0.80f, true,  { L(ride, "o og og"), L(rim, ". . .o | . . o"), L(hatF, ". o o"), L(kick, "o . . | o . .g") } },
        { "Jazz Waltz", "Waltz Ballad",       3, 2, 3,  84, 0.6f,  false, { L(swirl, "s . ."), L(brushTap, ". o.g o"), L(hatF, ". o o"), L(kick, "o . . | o . ..g") } },
        { "Jazz Waltz", "Modal Waltz",        3, 2, 2, 164, 0.70f, true,  { L(ride, "o xg og"), L(hatF, ". o ."), L(rim, ". . o"), L(kick, "o . . | . .o .") } },
        { "Jazz Waltz", "Bossa Waltz",        3, 2, 4, 124, 0.0f,  false, { L(rim, "x..o ..o. .o.. | ..o. ..o. o..."), L(shaker, "xgog xgog xgog"), L(kick, "o..g o... o..g"), L(hatF, ". o o") } },

        // ───── BOSSA NOVA ─────
        { "Bossa Nova", "Ipanema Soft",       4, 2, 4, 128, 0.05f, false, { L(rim, "x..o ..o. ..o. .o.. | ..o. .o.. o..o ..o."), L(hatC, "ogog ogog ogog ogog"), L(kick, "o..g o..g o..g o..g"), L(hatF, ". o . o") } },
        { "Bossa Nova", "Quiet Nights",       4, 2, 4, 116, 0.05f, false, { L(rim, "x..o ..o. .... o... | ..o. ..o. .... o..."), L(brushTap, "gggg ogg. gggg ogg."), L(kick, "o..g o..g o..g o..g") } },
        { "Bossa Nova", "Brush Bossa",        4, 2, 4, 124, 0.05f, false, { L(swirl, "s . s ."), L(brushTap, "o.go .go. ogo. .og."), L(kick, "o..g o... o..g o..."), L(hatF, ". o . o") } },
        { "Bossa Nova", "Shaker Bossa",       4, 2, 4, 132, 0.05f, false, { L(rim, "o..o ..o. ..o. o... | ..o. ..o. o... o..."), L(shaker, "xg.g xg.g xg.g xg.g"), L(shakerBk, "..o. ..o. ..o. ..o."), L(kick, "o..o o..o o..o o..o") } },
        { "Bossa Nova", "Ride Bossa",         4, 2, 4, 136, 0.0f,  false, { L(ride, "o.og o.og o.og o.og"), L(rim, "x..o ..o. ..o. .o.. | ..o. .o.. o..o ..o."), L(kick, "o..g o..g o..g o..g"), L(hatF, ". o . o") } },
        { "Bossa Nova", "Rio Sunset",         4, 2, 4, 138, 0.08f, false, { L(rim, "..x. .o.. o..o ..o. | o..o ..o. ..o. .o.."), L(hatC, "xgog xgog xgog xgog"), L(kick, "o..o o..o o..o o..o") } },
        { "Bossa Nova", "Slow Bossa",         4, 2, 4,  96, 0.1f,  false, { L(rim, "o... ..o. .... o... | ..o. .... o... ...."), L(brushTap, "g.g. o.g. g.g. o.gg"), L(kick, "o..g o... o..g o...") } },
        { "Bossa Nova", "Bossa Break",        4, 2, 4, 130, 0.05f, false, { L(rim, "x..o ..o. ..o. .o.. | ..o. .o.. ...x ..x."), L(hatC, "ogog ogog ogog ...."), L(hatO, ". . . . | . . . ..o."), L(kick, "o..g o..g o..g o..g | o..g o..g o... ..o.") } },
        { "Bossa Nova", "Cafe Bossa",         4, 2, 4, 122, 0.08f, false, { L(rim, "o..o ..o. .o.. o... | .o.. o... ..o. ..o."), L(cabasa, "ogog ogog ogog ogog"), L(kick, "o..g o..g o..g o..g"), L(triM, "g.g. g.g. g.g. g.g."), L(triO, ".. .. .. .o") } },
        { "Bossa Nova", "Lounge Bossa",       4, 2, 4, 110, 0.1f,  false, { L(rim, "...o ..o. ...o ..o."), L(maracas, "xgog xgog xgog xgog"), L(kick, "o..g o..g o..g o..g"), L(snap, ". o . o") } },

        { "Bossa Nova", "Corcovado Room",     4, 2, 4, 112, 0.08f, false, { L(rim, "x..o ..o. ..o. .o.. | ..o. .o.. ..o. o..."), L(swirl, "s . s ."), L(brushTap, "g.g. g.g. g.g. g.g."), L(kick, "o..g o... o..g o...") } },
        { "Bossa Nova", "Bright Bossa",       4, 2, 4, 150, 0.0f,  false, { L(rim, "x..o ..o. ..o. o... | ..o. ..o. o..o ...."), L(hatC, "xgog xgog xgog xgog"), L(kick, "o..o o..o o..o o..o"), L(hatF, ". o . o") } },
        { "Bossa Nova", "Guitar Bar",         4, 2, 4, 120, 0.05f, false, { L(rim, "..o. o..o ..o. o... | ..o. o... ..o. .o.."), L(shaker, "ogxg ogxg ogxg ogxg"), L(surdoM, "o . o ."), L(surdoO, ". g . g") } },
        { "Bossa Nova", "Tom Bossa",          4, 2, 4, 126, 0.05f, false, { L(rim, "x..o ..o. .... .... | ..o. .o.. .... ...."), L(tomHi, ".... .... o..o ...."), L(tomLow, ".... .... .... o.o."), L(hatC, "ogog ogog ogog ogog"), L(kick, "o..g o..g o..g o..g") } },

        // ───── SAMBA ─────
        { "Samba", "Brush Samba",             4, 2, 4, 104, 0.15f, false, { L(brushTap, "oggx oggx oggx oggx"), L(kick, "o..g x..g o..g x..g"), L(hatF, ".o .o .o .o") } },
        { "Samba", "Samba Jazz",              4, 2, 4, 108, 0.12f, false, { L(ride, "o.oo o.oo o.oo o.oo"), L(rim, "o.o. .o.o .o.o .o.. | .o.o .o.. o.o. .o.o"), L(kick, "o..g o..g o..g o..g"), L(hatF, ".o .o .o .o") } },
        { "Samba", "Batucada Soft",           4, 2, 4, 100, 0.2f,  false, { L(surdoM, "o . o ."), L(surdoO, ". x . x"), L(tamborim, "x.xx .xx. x.x. xx.x"), L(shaker, "xgog xgog xgog xgog"), L(agogoHi, "o... ..o. .o.. ...."), L(agogoLo, "..o. o... ...o .o..") } },
        { "Samba", "Pandeiro Samba",          4, 1, 4, 102, 0.2f,  false, { L(pandLow, "o..o o..o o..o o..o"), L(pandJing, ".g.. .g.. .g.. .g.."), L(pandSlap, "..o. ..o. ..o. ..o."), L(surdoO, ". o . o") } },
        { "Samba", "Samba Cancao",            4, 2, 4,  78, 0.15f, false, { L(brushTap, "oggo oggo oggo oggo"), L(rim, "..o. o... ..o. o... | ..o. .o.. ..o. o..."), L(surdoM, "o . o ."), L(surdoO, ". o . o") } },
        { "Samba", "Partido Alto",            4, 2, 4, 100, 0.15f, false, { L(rim, ".o.. o..o ..o. .o.o | .o.. o..o ..o. o..."), L(hatC, "ogog ogog ogog ogog"), L(kick, "o... o..o o... o..o"), L(cuicaHi, ". . . ..o. | . . . .o.o"), L(cuicaLo, ". ..o. . . | . .o.. . .") } },
        { "Samba", "Baiao Breeze",            4, 1, 4, 108, 0.1f,  false, { L(kick, "o..o ..o. o..o ..o."), L(rim, ". ..o. . ..o."), L(triM, "gg.g gg.g gg.g gg.g"), L(triO, "..o. ..o. ..o. ..o."), L(shaker, "xgog xgog xgog xgog") } },

        { "Samba", "Samba de Roda",           4, 2, 4,  96, 0.2f,  false, { L(clap, ".... ..o. o..o .o.. | o..o ..o. .o.. o..."), L(pandLow, "o..o o..o o..o o..o"), L(pandJing, ".g.. .g.. .g.. .g.."), L(surdoO, ". o . o") } },
        { "Samba", "Choro Table",             4, 2, 4,  92, 0.15f, false, { L(pandLow, "o... o..o o... o..o"), L(pandJing, ".go. .g.. .go. .g.."), L(pandSlap, "..o. ..o. ..o. ..o."), L(woodHi, ". . . . | . . . o.o.") } },

        // ───── LATIN & AFRO ─────
        { "Latin & Afro", "Cha-Cha Lounge",   4, 1, 2, 120, 0.0f,  false, { L(cowbell, "o o o o"), L(congaM, "o o o o"), L(congaS, ". o . ."), L(congaO, ". . . oo"), L(guiroL, "o . o ."), L(guiroS, ". oo . oo"), L(kick, "o . o .") } },
        { "Latin & Afro", "Bolero Night",     4, 1, 4,  84, 0.0f,  false, { L(congaM, "o... o.o. o... o..."), L(congaS, ".... .... o... ...."), L(congaO, ".... .... .... o.o."), L(maracas, "o.o. o.o. o.o. o.o."), L(rim, ". . . o") } },
        { "Latin & Afro", "Son Clave 3-2",    4, 2, 4, 108, 0.0f,  false, { L(claves, "x... ..x. .... x... | .... x... x... ...."), L(congaM, "o.o. o... o.o. o..."), L(congaS, "..o. .... ..o. ...."), L(congaO, ".... ..oo .... ..oo"), L(maracas, "xgog xgog xgog xgog"), L(kick, ". ...o . ...o") } },
        { "Latin & Afro", "Mambo Soft",       4, 2, 4, 160, 0.0f,  false, { L(rideBell, "o... o.o. .o.o ..o."), L(rim, ".... x... x... .... | x... ..x. .... x..."), L(tumba, ". ..o. . ..o."), L(congaO, "...o o... ...o o..."), L(kick, ". ...o . ...o"), L(hatF, ". o . o") } },
        { "Latin & Afro", "Afro Twelve",      4, 2, 3, 108, 0.0f,  false, { L(ride, "o.o .oo .o. o.o"), L(rim, ". . . o.."), L(hatF, ". o . o"), L(kick, "o.. ..o o.. .o."), L(tomLow, "... ... ... ..o") } },
        { "Latin & Afro", "Afro Blue Hour",   3, 2, 4, 132, 0.0f,  false, { L(cowbell, "o.o. .o.o .o.o"), L(congaS, ".o.. .... .o.."), L(congaO, ".... ..oo ...."), L(cabasa, "o.og o.og o.og"), L(kick, "o... .... o... | o... ..o. ....") } },
        { "Latin & Afro", "Beguine",          4, 1, 2, 112, 0.0f,  false, { L(brushTap, "o ox og og"), L(rim, ". .o . ."), L(kick, "o . o o"), L(maracas, "og og og og") } },
        { "Latin & Afro", "Rumba Slow",       4, 1, 4,  92, 0.0f,  false, { L(bongoHi, "o.gg o.gg o.gg o.g."), L(bongoLo, ".... .... .... ...o"), L(claves, "x..o .... ..o. o..."), L(kick, "o... ..o. o... ..o.") } },
        { "Latin & Afro", "Calypso Light",    4, 1, 4, 112, 0.1f,  false, { L(rim, "...o ..o. ...o ..o."), L(kick, "o..o ..o. o..o ..o."), L(cabasa, "ogog ogog ogog ogog"), L(woodHi, "o... .... o... ...."), L(woodLo, ".... o... .... o...") } },

        { "Latin & Afro", "Guajira Shade",    4, 2, 4,  96, 0.0f,  false, { L(guiroL, "o . o ."), L(guiroS, ". o.o. . o.o."), L(congaM, "o.o. o... o.o. o..."), L(congaO, ".... ..oo .... ..oo"), L(claves, ".... x... x... .... | x... ..x. .... x..."), L(kick, ". ...o . ...o") } },
        { "Latin & Afro", "Nanigo Brush",     4, 2, 3, 100, 0.0f,  false, { L(cowbell, "o.o .o. o.o .o."), L(swirl, "s . s ."), L(brushTap, "..g o.. ..g o.g"), L(kick, "o.. ... o.. ..."), L(hatF, ". o . o") } },

        // ───── ODD TIME ─────
        { "Odd Time", "Five Brush",           5, 1, 2, 160, 0.75f, true,  { L(swirl, "s . . s ."), L(brushTap, ". o o . o"), L(hatF, ". o . o ."), L(kick, "o . . g .") } },
        { "Odd Time", "Five Ride",            5, 1, 2, 172, 0.75f, true,  { L(ride, "o xg o o xg"), L(hatF, ". o . o ."), L(snare, ". .g . . .g"), L(kick, "o . . o .") } },
        { "Odd Time", "Five Bossa",           5, 2, 4, 140, 0.0f,  false, { L(rim, "x..o ..o. ..o. o... ..o."), L(hatC, "ogog ogog ogog ogog ogog"), L(kick, "o..g o..g o..g o..g o..g") } },
        { "Odd Time", "Six Four Float",       6, 1, 2, 156, 0.7f,  true,  { L(ride, "o xg o o xg o"), L(hatF, ". . . o . ."), L(rim, ". . . o . ."), L(kick, "o . . . . g") } },
        { "Odd Time", "Three Against Four",   4, 3, 3, 130, 0.0f,  false, { L(ride, "o.. ..o .o. o.. ..o .o. o.. ..o .o. o.. ..o .o."), L(hatF, ". o . o"), L(kick, "g g g g"), L(rim, ".o. ... o.. ..o") } },

        // ───── LOUNGE & SOUL ─────
        { "Lounge & Soul", "Silk Sixteen",    4, 2, 4,  92, 0.35f, false, { L(hatC, "xgog xgog xgog xgog"), L(rim, ". o . o"), L(kick, "o... ...o ..o. .... | o... ...o ..o. ..o.") } },
        { "Lounge & Soul", "Neo Soul Lean",   4, 2, 4,  86, 0.55f, false, { L(hatC, "ogog ogog ogog ogow"), L(brushSlap, ". x . x"), L(kick, "o..o .... ..o. .... | o..o ...o ..o. ...."), L(brushTap, ".... ...g .g.. ...g") } },
        { "Lounge & Soul", "City Night",      4, 2, 4, 100, 0.15f, false, { L(hatC, "ogog ogog ogog ogog"), L(hatO, ". . . . | . . . ..o."), L(snare, ". o . o"), L(kick, "o... ..o. o.o. ...."), L(tamb, ". o . o") } },
        { "Lounge & Soul", "Acid Jazz Soft",  4, 2, 4, 104, 0.2f,  false, { L(ride, "o.o. o.o. o.o. o.o."), L(rim, ".... x..g .g.g x..g"), L(kick, "o.o. ..o. ..o. ...."), L(hatF, ". o . o") } },
        { "Lounge & Soul", "Penthouse",       4, 1, 4,  96, 0.2f,  false, { L(shaker, "xgog xgog xgog xgog"), L(snap, ". o . o"), L(kick, "o... .... o.o. ....") } },
        { "Lounge & Soul", "Soul Waltz",      3, 2, 4,  98, 0.35f, false, { L(hatC, "ogog ogog ogog"), L(rim, ". . o"), L(kick, "o... ..o. .... | o..o .... ..o.") } },
        { "Lounge & Soul", "Boogaloo Soft",   4, 2, 2, 116, 0.15f, false, { L(ride, "oo oo oo oo"), L(rim, ". o .o .o | . o .o o"), L(kick, "o .o . o"), L(hatF, ". o . o") } },
        { "Lounge & Soul", "Shuffle Velvet",  4, 1, 3, 108, 0.0f,  false, { L(hatC, "o.g o.g o.g o.g"), L(brushSlap, ". o . o"), L(brushTap, "..g ..g ..g ..g"), L(kick, "o . o..o .") } },

        { "Lounge & Soul", "Hotel Lobby",     4, 2, 4,  88, 0.3f,  false, { L(rideBrush, "o.o. o.og o.o. o.og"), L(rim, ". o . o"), L(kick, "o... ..o. o... .... | o... ..o. o... ..o.") } },
        { "Lounge & Soul", "Broken Beat",     4, 2, 4, 108, 0.25f, false, { L(hatC, "o.og o.og o.og o.og"), L(snare, ".... o..g .g.. o... | .... o..g .g.g ..o."), L(kick, "o..o ..o. ...o .... | o.o. .... ..o. ....") } },

        // ───── CHILL / LO-FI ─────
        { "Chill", "Rainy Tape",              4, 2, 4,  76, 0.55f, false, { L(hatC, "o.g. o.g. o.g. o.gg"), L(brushSlap, ". o . o"), L(kick, "o... ...o o.o. .... | o... ...o ..o. ....") } },
        { "Chill", "Study Room",              4, 2, 4,  82, 0.5f,  false, { L(shaker, "g.o. g.o. g.o. g.o."), L(rim, ". o . o"), L(kick, "o..o .... ..o. ....") } },
        { "Chill", "Dusty Brush",             4, 1, 4,  72, 0.45f, false, { L(swirl, "s . s ."), L(brushTap, ". x . x"), L(kick, "o... .... o..o ...."), L(hatF, "o. o. o. o.") } },
        { "Chill", "Snap Lounge",             4, 2, 2,  88, 0.6f,  false, { L(snap, ". o . o"), L(kick, "o . .o . | o . .o .o"), L(hatC, "og og og og") } },
        { "Chill", "Night Bus",               4, 2, 4,  84, 0.45f, false, { L(rim, ". o . o"), L(hatC, "o.o. o.o. o.o. o.og"), L(kick, "o... ..o. ..o. .... | o..o .... o... ....") } },
        { "Chill", "Soft Focus",              4, 2, 3,  74, 0.0f,  false, { L(swirl, "s . s ."), L(brushSlap, ". o . o"), L(hatC, "o.g o.g o.g o.g"), L(kick, "o . ..g . | o ..g o .") } },
        { "Chill", "Heartbeat",               4, 1, 4,  68, 0.3f,  false, { L(kick, "o..g .... o... ...."), L(rim, ". . . ."), L(cajonHi, ". o . o"), L(shaker, "g.g. g.g. g.g. g.g.") } },
    };
    return list;
}

inline const std::vector<PercLayer>& percLayers()
{
    static const std::vector<PercLayer> list =
    {
        { "Shakers",  "Shaker 8ths",        4, 1, 2, { L(shaker, "o g o g"), L(shakerBk, ".o .o .o .o") } },
        { "Shakers",  "Shaker 16ths",       4, 1, 4, { L(shaker, "xgog xgog xgog xgog") } },
        { "Shakers",  "Shaker Lazy",        4, 1, 2, { L(shaker, "gx gx gx gx") } },
        { "Shakers",  "Cabasa Flow",        4, 1, 4, { L(cabasa, "ogxg ogxg ogxg ogxg") } },
        { "Shakers",  "Maracas Soft",       4, 1, 2, { L(maracas, "og og og og") } },
        { "Shakers",  "Shaker + Tamb",      4, 1, 4, { L(shaker, "ogog ogog ogog ogog"), L(tamb, ". o . o") } },
        { "Hands",    "Snaps 2 & 4",        4, 1, 2, { L(snap, ". o . o") } },
        { "Hands",    "Claps 2 & 4",        4, 1, 2, { L(clap, ". o . o") } },
        { "Hands",    "Snap Skip",          4, 2, 2, { L(snap, ". o . o | . o .o o") } },
        { "Congas",   "Tumbao",             4, 1, 4, { L(congaM, "o.o. o... o.o. o..."), L(congaS, "..o. .... .... ...."), L(congaS, ".... .... ..o. ...."), L(congaO, ".... ..oo .... ..oo") } },
        { "Congas",   "Conga Ballad",       4, 1, 4, { L(congaM, "g... g.g. g... g..."), L(congaO, ".... .... .... o.o.") } },
        { "Congas",   "Conga Bossa",        4, 2, 4, { L(congaM, "o..o o..o o..o o..o"), L(congaO, ".... ..o. .... ..o.") } },
        { "Congas",   "Conga + Tumba",      4, 2, 4, { L(congaM, "o.o. o... o.o. o..."), L(congaO, ".... ..oo .... .... | .... ..oo .... ...."), L(tumba, ".... .... .... ..oo") } },
        { "Congas",   "Bongo Martillo",     4, 1, 4, { L(bongoHi, "xgog ogog xgog og.g"), L(bongoLo, ".... .... .... ..o.") } },
        { "Congas",   "Bongo Sparse",       4, 2, 4, { L(bongoHi, ".... ..o. .... .o.o"), L(bongoLo, ".... .... .... ...o") } },
        { "Brazil",   "Pandeiro",           4, 1, 4, { L(pandLow, "o..o o..o o..o o..o"), L(pandJing, ".go. .go. .go. .go."), L(pandSlap, "..o. .... ..o. ....") } },
        { "Brazil",   "Pandeiro Light",     4, 1, 4, { L(pandJing, "ggxg ggxg ggxg ggxg"), L(pandLow, "o . o .") } },
        { "Brazil",   "Surdo Heartbeat",    4, 1, 2, { L(surdoM, "o . o ."), L(surdoO, ". o . o") } },
        { "Brazil",   "Tamborim Teleco",    4, 2, 4, { L(tamborim, "o.oo .oo. o.o. oo.o | o.o. .o.o o.o. .o..") } },
        { "Brazil",   "Agogo Bells",        4, 2, 4, { L(agogoLo, "o... ..o. .... o..."), L(agogoHi, "..o. .... o.o. ..o.") } },
        { "Brazil",   "Cuica Talk",         4, 2, 4, { L(cuicaHi, ". ..o. . .o.o | . . ..oo ."), L(cuicaLo, "o... . .o.. . | . o... . ..o.") } },
        { "Brazil",   "Triangle Forro",     4, 1, 4, { L(triM, "gg.g gg.g gg.g gg.g"), L(triO, "..o. ..o. ..o. ..o.") } },
        { "Brazil",   "Small Bateria",      4, 2, 4, { L(surdoO, ". o . o"), L(tamborim, "..o. o.o. ..o. o.o."), L(shaker, "xgog xgog xgog xgog"), L(agogoHi, ".o.. .... .... ...."), L(agogoLo, ".... ..o. .... ..o.") } },
        { "Wood",     "Clave 3-2",          4, 2, 4, { L(claves, "x... ..x. .... x... | .... x... x... ....") } },
        { "Wood",     "Clave 2-3",          4, 2, 4, { L(claves, ".... x... x... .... | x... ..x. .... x...") } },
        { "Wood",     "Bossa Clave",        4, 2, 4, { L(claves, "x... ..x. .... x... | .... x... ..x. ....") } },
        { "Wood",     "Wood Blocks",        4, 2, 2, { L(woodHi, ". o . .o | . . .o o"), L(woodLo, "o . o . | o . . .") } },
        { "Wood",     "Guiro Cha",          4, 1, 2, { L(guiroL, "o . o ."), L(guiroS, ". oo . oo") } },
        { "Wood",     "Cajon Pocket",       4, 2, 4, { L(cajonLo, "o... ...o ..o. ...."), L(cajonHi, ".... o... .g.g o...") } },
        { "Wood",     "Cajon Brushy",       4, 1, 4, { L(cajonLo, "o . o ."), L(cajonHi, "gggg oggg gggg oggg") } },
        { "Colour",   "Triangle Sparkle",   4, 2, 2, { L(triO, ". . . . | . . . .o") } },
        { "Colour",   "Triangle Pulse",     4, 1, 4, { L(triM, "o.g. o.g. o.g. o.g.") } },
        { "Colour",   "Cowbell Quarter",    4, 1, 2, { L(cowbell, "o g o g") } },
        { "Colour",   "Splash Kiss",        4, 4, 2, { L(splash, ". . . . | . . . . | . . . . | . . . .g") } },
        { "Colour",   "Chimes Every Four",  4, 4, 2, { L(chimes, "o . . . | . . . . | . . . . | . . . .") } },
    };
    return list;
}

inline const std::vector<Fill>& fills()
{
    static const std::vector<Fill> list =
    {
        // ───── ブラシ ─────
        { "Brush", "Brush Lift",          2, { L(brushTap, "oo ox") } },
        { "Brush", "Brush Triplets",      2, { L(brushTap, "ooo oox"), L(kick, "o ..o") } },
        { "Brush", "Slap Answer",         2, { L(brushSlap, ".o .x"), L(brushTap, "g. g."), L(kick, "o o") } },
        { "Brush", "Rolling Stir",        4, { L(swirl, "s s S S"), L(brushTap, ". . oo ooo"), L(kick, "g g o o") } },
        { "Brush", "Long Sweep",          4, { L(swirl, "S . . ."), L(brushSlap, ". . . .x") } },
        { "Brush", "Triplet Cascade",     4, { L(brushTap, "o.o ooo o.o ooo"), L(kick, "o.. ..o o.. ..o") } },
        { "Brush", "Sixteenth Whisper",   2, { L(brushTap, "gggg ggox") } },
        { "Brush", "Press Buzz",          2, { L(brushTap, "d d"), L(brushSlap, ". .o"), L(kick, ". o") } },
        { "Brush", "Bop Phrase",          4, { L(brushTap, ".o o. .o oo"), L(kick, "o .o . ."), L(brushSlap, ". . . .x") } },
        { "Brush", "Gentle Turnaround",   4, { L(swirl, "s . s ."), L(brushTap, ". o .o oo"), L(splash, ". . . .g") } },
        { "Brush", "One Beat Flick",      1, { L(brushTap, "ooo") } },
        { "Brush", "One Beat Flam",       1, { L(brushSlap, "f") } },

        // ───── スティック ─────
        { "Stick", "Cross Stick Climb",   2, { L(rim, "oo ox") } },
        { "Stick", "Triplet To Toms",     2, { L(snare, "ooo ..."), L(tomHi, "... oo."), L(tomLow, "... ..x") } },
        { "Stick", "Tom Melody",          4, { L(tomHi, "o.o ... ... ..."), L(tomMid, "... o.o ... ..."), L(tomLow, "... ... o.o ..."), L(snare, "... ... ... oo."), L(kick, "... ... ... ..o") } },
        { "Stick", "Trade Fours",         4, { L(snare, ".o o. oo .o"), L(tomHi, ". .o . ."), L(tomLow, "o . . o."), L(kick, ". . .o .o") } },
        { "Stick", "Snare Setup",         2, { L(snare, ".o o."), L(kick, ". .o"), L(splash, ". .g") } },
        { "Stick", "Ruff And Land",       1, { L(snare, "d") } },
        { "Stick", "Floor Drop",          2, { L(tomLow, "w x"), L(kick, ". o") } },
        { "Stick", "Sixteen Run",         4, { L(snare, "oggg .... .... oggg"), L(tomHi, ".... oggg .... ...."), L(tomMid, ".... .... oggg ...."), L(kick, "o . o o") } },
        { "Stick", "Bell Figure",         2, { L(rideBell, ".o .o"), L(kick, "o. o."), L(rim, ". o") } },
        { "Stick", "Soul Pickup",         2, { L(snare, "..o. .o.o"), L(kick, "o... ..o.") } },
        { "Stick", "Ghost Ripple",        2, { L(snare, "gggg ggof"), L(kick, "o .") } },
        { "Stick", "Hat Bark",            1, { L(hatO, ".o"), L(kick, ".o") } },

        // ───── ラテン ─────
        { "Latin", "Conga Turn",          2, { L(congaO, "..oo ..oo"), L(congaS, "o... ...."), L(tumba, ".... o...") } },
        { "Latin", "Conga Roll",          4, { L(congaM, "oooo .... .... ...."), L(congaO, ".... oooo .... o.o."), L(congaS, ".... .... o.o. ...."), L(tumba, ".... .... .... .o.o") } },
        { "Latin", "Bongo Flurry",        2, { L(bongoHi, "oo.o o.o."), L(bongoLo, "..o. .o.x") } },
        { "Latin", "Timbale Style",       2, { L(tomHi, "o.oo .o.."), L(tomMid, ".... o.ox"), L(kick, ".... ...o") } },
        { "Latin", "Surdo Call",          4, { L(surdoO, "o . o ."), L(tamborim, "o.oo .oo. o.oo o..."), L(surdoM, ". . . o") } },
        { "Latin", "Samba Break",         2, { L(tamborim, "x.xx .x.x"), L(surdoO, ". o") } },
        { "Latin", "Agogo Phrase",        2, { L(agogoHi, "o.o. ...."), L(agogoLo, ".... o.o.") } },
        { "Latin", "Cuica Laugh",         2, { L(cuicaHi, ".o.o ..o."), L(cuicaLo, "o... .... ") } },
        { "Latin", "Bossa Rim Turn",      4, { L(rim, "..o. .o.. o.o. .o.x"), L(kick, "o..g o..g o..g o...") } },
        { "Latin", "Pandeiro Rush",       2, { L(pandJing, "oooo oooo"), L(pandSlap, "..o. ...x"), L(pandLow, "o... o...") } },
        { "Latin", "Guiro Lead In",       2, { L(guiroL, "o o"), L(guiroS, ". .o") } },

        // ───── 小技 ─────
        { "Tricks", "Stop Time",          4, { L(brushSlap, "x . . ."), L(kick, "x . . .") } },
        { "Tricks", "Anticipation",       1, { L(brushSlap, ".x"), L(kick, ".o"), L(splash, ".g") } },
        { "Tricks", "Breath (silence)",   2, { } },
        { "Tricks", "Chime Swell",        4, { L(chimes, ". o . ."), L(swirl, "z . S .") } },
        { "Tricks", "Triangle Ting",      1, { L(triO, "o") } },
        { "Tricks", "Wood Tick Tock",     4, { L(woodHi, "o . o ."), L(woodLo, ". o . o") } },
        { "Tricks", "Finger Snaps In",    4, { L(snap, "o o oo oo") } },
        { "Tricks", "Ride Only Turn",     4, { L(ride, "o xg o xg"), L(hatF, ". o . o") } },
        { "Tricks", "Dotted Push",        4, { L(rim, "o... ..o. .... o..."), L(kick, "o... ..o. .... o..."), L(splash, ".... .... .... o...") } },
        { "Tricks", "Soft Crash Lead",    2, { L(crash, ". .g"), L(brushTap, "oo o.") } },
    };
    return list;
}

#undef RIDE_STD
#undef FOOT24
#undef FEATHER

// ───────── 曲のひな形 ─────────
struct TemplateSection { int slot, bars; const char* fill; int every, layer; bool crash, chime; int ending; };
struct SongTemplate
{
    const char* name;
    int tempo;
    struct { const char* groove; const char* perc; } slot[4];
    std::vector<TemplateSection> sections;
};

inline const std::vector<SongTemplate>& songTemplates()
{
    static const std::vector<SongTemplate> list =
    {
        { "Jazz Standard AABA", 132, { { "After Dinner", nullptr }, { "Classic Ride", nullptr }, { "Window Seat", nullptr }, { "Cool Quintet", nullptr } },
          { { 0, 4, "Gentle Turnaround", 0, layQuiet, false, true, 0 }, { 0, 8, "Brush Lift", 0, layFull, false, false, 0 }, { 0, 8, "Brush Triplets", 0, layFull, false, false, 0 },
            { 1, 8, "Triplet To Toms", 0, layFull, true, false, 0 }, { 0, 8, "Slap Answer", 0, layFull, false, false, 0 }, { 3, 16, "Snare Setup", 8, layFull, true, false, 0 },
            { 0, 8, nullptr, 0, layKitSoft, false, false, 2 } } },
        { "Bossa Nova Song", 126, { { "Quiet Nights", nullptr }, { "Ipanema Soft", "Shaker 8ths" }, { "Ride Bossa", "Conga Bossa" }, { "Cafe Bossa", nullptr } },
          { { 0, 4, nullptr, 0, layCymbals, false, true, 0 }, { 0, 8, "Bossa Rim Turn", 0, layFull, false, false, 0 }, { 1, 16, "Cross Stick Climb", 8, layFull, false, false, 0 },
            { 2, 8, "Conga Turn", 0, layFull, true, false, 0 }, { 1, 16, "Bossa Rim Turn", 8, layFull, false, false, 0 }, { 0, 8, nullptr, 0, layQuiet, false, true, 2 } } },
        { "Midnight Ballad", 62, { { "Slow Stir", nullptr }, { "Midnight Ballad", nullptr }, { "Candle Ride", nullptr }, { "Triplet Whisper", nullptr } },
          { { 0, 4, nullptr, 0, layFull, false, true, 0 }, { 1, 8, "Gentle Turnaround", 0, layFull, false, false, 0 }, { 1, 8, "Press Buzz", 0, layFull, false, false, 0 },
            { 2, 8, "Long Sweep", 0, layFull, false, false, 0 }, { 3, 8, "Chime Swell", 0, layFull, false, false, 0 }, { 0, 4, nullptr, 0, layQuiet, false, false, 2 } } },
        { "Jazz Waltz", 140, { { "Waltz Brush", nullptr }, { "Waltz Ride", nullptr }, { "Waltz Lilt", "Triangle Sparkle" }, { "Modal Waltz", nullptr } },
          { { 0, 8, "Brush Lift", 0, layFull, false, true, 0 }, { 1, 16, "Triplet To Toms", 8, layFull, true, false, 0 }, { 2, 8, "Cross Stick Climb", 0, layFull, false, false, 0 },
            { 3, 16, "Snare Setup", 8, layFull, false, false, 0 }, { 0, 8, nullptr, 0, layKitSoft, false, false, 2 } } },
        { "Cafe Samba", 102, { { "Brush Samba", nullptr }, { "Samba Jazz", "Pandeiro Light" }, { "Batucada Soft", nullptr }, { "Partido Alto", nullptr } },
          { { 0, 8, "Samba Break", 0, layFull, false, false, 0 }, { 1, 16, "Cross Stick Climb", 8, layFull, true, false, 0 }, { 2, 8, "Surdo Call", 0, layFull, false, false, 0 },
            { 3, 8, "Pandeiro Rush", 0, layFull, false, false, 0 }, { 1, 8, "Samba Break", 0, layFull, true, false, 0 }, { 0, 8, nullptr, 0, layFull, false, false, 2 } } },
        { "Cool Five", 164, { { "Five Brush", nullptr }, { "Five Ride", nullptr }, { "Five Brush", "Shaker 8ths" }, { "Five Ride", nullptr } },
          { { 0, 8, "Brush Lift", 0, layFull, false, false, 0 }, { 1, 16, "Snare Setup", 8, layFull, true, false, 0 }, { 2, 8, "Slap Answer", 0, layFull, false, false, 0 },
            { 1, 8, "Triplet To Toms", 0, layFull, false, false, 0 }, { 0, 8, nullptr, 0, layKitSoft, false, false, 2 } } },
        { "Latin Lounge", 112, { { "Cha-Cha Lounge", nullptr }, { "Son Clave 3-2", nullptr }, { "Mambo Soft", nullptr }, { "Beguine", "Tumbao" } },
          { { 0, 8, "Conga Turn", 0, layPercOnly, false, false, 0 }, { 0, 8, "Conga Turn", 0, layFull, true, false, 0 }, { 1, 16, "Bongo Flurry", 8, layFull, false, false, 0 },
            { 3, 8, "Conga Roll", 0, layFull, false, false, 0 }, { 0, 8, "Guiro Lead In", 0, layFull, false, false, 1 }, { 1, 8, nullptr, 0, layFull, true, false, 2 } } },
        { "Chill Beat Tape", 78, { { "Rainy Tape", nullptr }, { "Study Room", nullptr }, { "Dusty Brush", "Triangle Sparkle" }, { "Silk Sixteen", nullptr } },
          { { 1, 4, nullptr, 0, layNoKickSnare, false, true, 0 }, { 0, 8, "Soul Pickup", 0, layFull, false, false, 0 }, { 0, 8, "Ghost Ripple", 0, layFull, false, false, 1 },
            { 2, 8, "Long Sweep", 0, layFull, false, false, 0 }, { 0, 16, "Soul Pickup", 8, layFull, false, false, 0 }, { 1, 4, nullptr, 0, layCymbals, false, false, 2 } } },
    };
    return list;
}

#undef L

// ───────── プリセットをパターンに直す ─────────
inline void writeLanes (Pattern& p, const std::vector<Lane>& lanes, int srcBeats)
{
    for (const auto& lane : lanes)
    {
        std::uint8_t tmp[kCells] {};
        const int beats = parseLane (lane.text, tmp, kCells);
        if (beats <= 0) continue;
        // 書いた分を繰り返す。拍子が違うパーカッションは、小節の頭をそろえる
        for (int bar = 0; bar < p.bars; ++bar)
            for (int b = 0; b < p.beats; ++b)
            {
                const int srcBars = std::max (1, beats / srcBeats);
                const int src = beats >= srcBeats ? ((bar % srcBars) * srcBeats + b % srcBeats) : b % beats;
                for (int t = 0; t < kTicks; ++t)
                {
                    const auto c = tmp[src * kTicks + t];
                    if (c != 0) p.cell[lane.inst][(bar * p.beats + b) * kTicks + t] = c;
                }
            }
    }
}

inline void loadGroove (int index, Pattern& p)
{
    const auto& g = grooves()[static_cast<size_t> (index)];
    p.clear();
    p.beats = g.beats;
    p.bars = g.bars;
    p.division = g.division;
    p.comping = g.comping;
    writeLanes (p, g.lanes, g.beats);
}

// パーカッションだけを入れ替える(index < 0 は外すだけ)
inline void applyPercLayer (int index, Pattern& p)
{
    for (int i = 0; i < kNumInst; ++i)
        if (kInst[i].group == gPerc || kInst[i].group == gExtra || i == i_splash)
            std::memset (p.cell[i], 0, sizeof (p.cell[i]));
    if (index < 0 || index >= static_cast<int> (percLayers().size())) return;
    const auto& layer = percLayers()[static_cast<size_t> (index)];
    const int wanted = std::min (kMaxBars, std::max (p.bars, layer.bars));
    // パターンを長くするときは、ドラムの部分もそのまま繰り返す
    const int oldLength = p.length();
    p.bars = wanted;
    for (int i = 0; i < kNumInst; ++i)
        for (int t = oldLength; t < p.length(); ++t)
            p.cell[i][t] = p.cell[i][t % oldLength];
    writeLanes (p, layer.lanes, layer.beats);
}

inline int findGroove (const char* name)
{
    for (size_t i = 0; i < grooves().size(); ++i) if (std::strcmp (grooves()[i].name, name) == 0) return static_cast<int> (i);
    return -1;
}
inline int findPerc (const char* name)
{
    if (name == nullptr) return -1;
    for (size_t i = 0; i < percLayers().size(); ++i) if (std::strcmp (percLayers()[i].name, name) == 0) return static_cast<int> (i);
    return -1;
}
inline int findFill (const char* name)
{
    if (name == nullptr) return -1;
    for (size_t i = 0; i < fills().size(); ++i) if (std::strcmp (fills()[i].name, name) == 0) return static_cast<int> (i);
    return -1;
}

} // namespace soi
