// つまみ(パラメーター)の一覧。音の部分と画面の両方がここを参照します。
#pragma once

namespace soi
{

// X(id, 画面の名前, 日本語メモ, 最小, 最大, 初期値)
#define SOI_PARAMS(X) \
    X(kickLevel,  "KICK",      "キック音量",           0.0f, 1.0f, 0.70f) \
    X(snareLevel, "BRUSH",     "ブラシ・スネア音量",   0.0f, 1.0f, 0.75f) \
    X(hatLevel,   "HI-HAT",    "ハット音量",           0.0f, 1.0f, 0.70f) \
    X(rideLevel,  "CYMBALS",   "シンバル音量",         0.0f, 1.0f, 0.72f) \
    X(tomLevel,   "TOMS",      "タム音量",             0.0f, 1.0f, 0.70f) \
    X(percLevel,  "PERC",      "パーカッション音量",   0.0f, 1.0f, 0.70f) \
    X(extraLevel, "HANDS",     "手拍子・効果音量",     0.0f, 1.0f, 0.70f) \
    X(roomSize,   "ROOM SIZE", "部屋の広さ",           0.0f, 1.0f, 0.40f) \
    X(roomMix,    "ROOM",      "残響の量",             0.0f, 1.0f, 0.35f) \
    X(warmth,     "WARMTH",    "あたたかさ(高音を丸く)", 0.0f, 1.0f, 0.20f) \
    X(tape,       "TAPE",      "テープの揺れと歪み",   0.0f, 1.0f, 0.10f) \
    X(vinyl,      "VINYL",     "レコードのノイズ",     0.0f, 1.0f, 0.00f) \
    X(width,      "WIDTH",     "左右の広がり",         0.0f, 1.0f, 0.70f) \
    X(volume,     "VOLUME",    "全体の音量",           0.0f, 1.0f, 0.75f) \
    X(swing,      "SWING",     "跳ね",                 0.0f, 1.0f, 0.60f) \
    X(human,      "HUMAN",     "人間らしいゆれ",       0.0f, 1.0f, 0.35f) \
    X(comp,       "COMPING",   "合いの手を自動で入れる量", 0.0f, 1.0f, 0.25f) \
    X(softness,   "DYNAMICS",  "強弱の幅",             0.0f, 1.0f, 0.60f) \
    X(tempo,      "TEMPO",     "速さ",                40.0f, 260.0f, 130.0f) \
    X(play,       "PLAY",      "再生",                 0.0f, 1.0f, 0.0f) \
    X(songMode,   "SONG MODE", "曲の構成どおりに再生", 0.0f, 1.0f, 0.0f) \
    X(seqSound,   "SEQ SOUND", "内蔵シーケンサの音",   0.0f, 1.0f, 1.0f)

enum ParamIndex
{
#define SOI_PENUM(id, label, jp, lo, hi, def) p_##id,
    SOI_PARAMS (SOI_PENUM)
#undef SOI_PENUM
    kNumParams
};

struct ParamInfo { const char* id; const char* label; float min, max, def; };

inline constexpr ParamInfo kParams[] =
{
#define SOI_PINFO(id, label, jp, lo, hi, def) { #id, label, lo, hi, def },
    SOI_PARAMS (SOI_PINFO)
#undef SOI_PINFO
};

} // namespace soi
