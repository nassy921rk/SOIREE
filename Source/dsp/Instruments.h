// 楽器の一覧。足すときはここに1行足して、Bank.h に作り方を書きます。
#pragma once

namespace soi
{

enum Group { gKick = 0, gSnare, gHat, gRide, gTom, gPerc, gExtra, kNumGroups };
inline constexpr const char* kGroupNames[kNumGroups] = { "KICK", "BRUSH / SNARE", "HI-HAT", "CYMBALS", "TOMS", "PERCUSSION", "HANDS / FX" };

// X(id, 画面の名前, グループ, MIDI ノート, 左右の位置(-1..1), 音量, 部屋への送り, 同じ番号どうしは次の音で止まる)
#define SOI_INSTRUMENTS(X) \
    X(kick,      "Kick",          gKick,  36,  0.00f, 0.46f, 0.10f, 0) \
    X(brushTap,  "Brush Tap",     gSnare, 38, -0.12f, 0.62f, 0.10f, 0) \
    X(brushSlap, "Brush Slap",    gSnare, 40, -0.12f, 0.60f, 0.10f, 0) \
    X(swirl,     "Brush Swirl",   gSnare, 39, -0.12f, 0.55f, 0.08f, 0) \
    X(snare,     "Stick Snare",   gSnare, 31, -0.12f, 0.55f, 0.24f, 0) \
    X(rim,       "Cross Stick",   gSnare, 37, -0.14f, 0.55f, 0.26f, 0) \
    X(hatC,      "Hat Closed",    gHat,   42, -0.42f, 0.34f, 0.10f, 1) \
    X(hatF,      "Hat Foot",      gHat,   44, -0.42f, 0.24f, 0.10f, 1) \
    X(hatO,      "Hat Open",      gHat,   46, -0.42f, 0.34f, 0.14f, 1) \
    X(ride,      "Ride",          gRide,  51,  0.22f, 0.56f, 0.05f, 0) \
    X(rideBell,  "Ride Bell",     gRide,  53,  0.22f, 0.40f, 0.06f, 0) \
    X(rideBrush, "Brush Ride",    gRide,  59,  0.22f, 0.50f, 0.05f, 0) \
    X(crash,     "Soft Crash",    gRide,  49, -0.30f, 0.42f, 0.22f, 0) \
    X(splash,    "Splash",        gRide,  55,  0.15f, 0.34f, 0.22f, 0) \
    X(tomHi,     "Tom High",      gTom,   48, -0.20f, 0.56f, 0.22f, 0) \
    X(tomMid,    "Tom Mid",       gTom,   45,  0.12f, 0.58f, 0.22f, 0) \
    X(tomLow,    "Tom Floor",     gTom,   41,  0.40f, 0.60f, 0.22f, 0) \
    X(shaker,    "Shaker",        gPerc,  82,  0.46f, 0.34f, 0.16f, 0) \
    X(shakerBk,  "Shaker Back",   gPerc,  83,  0.50f, 0.30f, 0.16f, 0) \
    X(cabasa,    "Cabasa",        gPerc,  69,  0.40f, 0.32f, 0.16f, 0) \
    X(maracas,   "Maracas",       gPerc,  70, -0.50f, 0.30f, 0.16f, 0) \
    X(tamb,      "Tambourine",    gPerc,  54,  0.48f, 0.30f, 0.20f, 0) \
    X(pandLow,   "Pandeiro Low",  gPerc,  28, -0.34f, 0.52f, 0.18f, 0) \
    X(pandSlap,  "Pandeiro Slap", gPerc,  29, -0.34f, 0.44f, 0.18f, 0) \
    X(pandJing,  "Pandeiro Jing", gPerc,  30, -0.34f, 0.34f, 0.18f, 0) \
    X(tamborim,  "Tamborim",      gPerc,  65,  0.28f, 0.34f, 0.22f, 0) \
    X(surdoO,    "Surdo Open",    gPerc,  87,  0.05f, 0.56f, 0.16f, 2) \
    X(surdoM,    "Surdo Mute",    gPerc,  86,  0.05f, 0.48f, 0.12f, 2) \
    X(agogoHi,   "Agogo High",    gPerc,  67,  0.55f, 0.20f, 0.24f, 0) \
    X(agogoLo,   "Agogo Low",     gPerc,  68,  0.55f, 0.22f, 0.24f, 0) \
    X(cuicaHi,   "Cuica High",    gPerc,  78, -0.55f, 0.26f, 0.22f, 3) \
    X(cuicaLo,   "Cuica Low",     gPerc,  79, -0.55f, 0.28f, 0.22f, 3) \
    X(congaO,    "Conga Open",    gPerc,  63,  0.30f, 0.46f, 0.20f, 0) \
    X(congaM,    "Conga Heel",    gPerc,  62,  0.30f, 0.36f, 0.14f, 0) \
    X(congaS,    "Conga Slap",    gPerc,  66,  0.30f, 0.40f, 0.20f, 0) \
    X(tumba,     "Tumba",         gPerc,  64,  0.46f, 0.48f, 0.20f, 0) \
    X(bongoHi,   "Bongo High",    gPerc,  60, -0.46f, 0.38f, 0.20f, 0) \
    X(bongoLo,   "Bongo Low",     gPerc,  61, -0.38f, 0.42f, 0.20f, 0) \
    X(claves,    "Claves",        gPerc,  75,  0.52f, 0.24f, 0.28f, 0) \
    X(woodHi,    "Wood Hi",       gPerc,  76, -0.52f, 0.26f, 0.26f, 0) \
    X(woodLo,    "Wood Lo",       gPerc,  77, -0.48f, 0.28f, 0.26f, 0) \
    X(cowbell,   "Soft Cowbell",  gPerc,  56,  0.24f, 0.20f, 0.18f, 0) \
    X(guiroS,    "Guiro Short",   gPerc,  73, -0.36f, 0.30f, 0.16f, 4) \
    X(guiroL,    "Guiro Long",    gPerc,  74, -0.36f, 0.30f, 0.16f, 4) \
    X(triM,      "Triangle Mute", gPerc,  80,  0.58f, 0.18f, 0.24f, 5) \
    X(triO,      "Triangle Open", gPerc,  81,  0.58f, 0.18f, 0.28f, 5) \
    X(cajonLo,   "Cajon Bass",    gPerc,  32, -0.05f, 0.60f, 0.18f, 0) \
    X(cajonHi,   "Cajon Slap",    gPerc,  33, -0.05f, 0.44f, 0.20f, 0) \
    X(snap,      "Finger Snap",   gExtra, 34,  0.18f, 0.40f, 0.34f, 0) \
    X(clap,      "Soft Clap",     gExtra, 35, -0.10f, 0.36f, 0.30f, 0) \
    X(chimes,    "Wind Chimes",   gExtra, 84,  0.00f, 0.22f, 0.36f, 0)

enum Inst
{
#define SOI_ENUM(id, name, group, note, pan, gain, room, choke) i_##id,
    SOI_INSTRUMENTS (SOI_ENUM)
#undef SOI_ENUM
    kNumInst
};

struct InstInfo { const char* id; const char* name; int group; int note; float pan, gain, room; int choke; };

inline constexpr InstInfo kInst[] =
{
#define SOI_INFO(id, name, group, note, pan, gain, room, choke) { #id, name, group, note, pan, gain, room, choke },
    SOI_INSTRUMENTS (SOI_INFO)
#undef SOI_INFO
};

} // namespace soi
