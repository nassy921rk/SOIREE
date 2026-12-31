#!/usr/bin/env python3
"""CC0 の録音から、プラグインに入れる音の束(Assets/samples/*.pack)と Source/dsp/Recorded.h を作る。
開発用。ビルドには不要。

使い方: python3 tools/make_samples.py <録音を置いたフォルダー>
  フォルダーの中に次の3つを clone しておく(どれも CC0 1.0):
  https://github.com/sfzinstruments/virtuosity_drums
  https://github.com/sfzinstruments/karoryfer.swirly-drums
  https://github.com/sgossner/VCSL
"""
import glob, os, struct, subprocess, sys
import numpy as np

SR = 48000
LIB = sys.argv[1]
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
OUT = os.path.join(ROOT, "Assets", "samples")
V = os.path.join(LIB, "virtuosity_drums", "Samples")
S = os.path.join(LIB, "karoryfer.swirly-drums", "Samples")
IDI = os.path.join(LIB, "VCSL", "Idiophones", "Struck Idiophones")
MEM = os.path.join(LIB, "VCSL", "Membranophones", "Struck Membranophones")

# ───── 読み込みと加工 ─────
def load(path):
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", path, "-f", "f32le", "-ac", "2", "-ar", str(SR), "-"],
                         capture_output=True, check=True).stdout
    return np.frombuffer(raw, np.float32).reshape(-1, 2).astype(np.float64)

def mix(*parts):
    """(ファイル, 倍率) を重ねる"""
    loaded = [(load(p), g) for p, g in parts]
    n = min(len(x) for x, _ in loaded)
    return sum(x[:n] * g for x, g in loaded)

def pitch(x, ratio):
    if ratio == 1.0:
        return x
    pos = np.arange(0, len(x) - 1, ratio)
    return np.stack([np.interp(pos, np.arange(len(x)), x[:, c]) for c in range(2)], axis=1)

def trim(x, seconds, fade, stereo=False, start_level=0.02):
    peak = np.abs(x).max()
    start = max(0, int(np.argmax(np.abs(x).max(axis=1) > peak * start_level)) - 48)   # 頭の無音を取る
    x = x[start:start + int(seconds * SR)].copy()
    n = min(len(x), int(fade * SR))
    x[len(x) - n:] *= (np.linspace(1, 0, n) ** 2)[:, None]
    x[:48] *= np.linspace(0, 1, 48)[:, None]
    return x if stereo else x.mean(axis=1)

def ping(x):
    """ライドの当たり「カーン」を前に出して、そのあとの「ワーン」を引かせる"""
    t = np.arange(len(x)) / SR
    env = 0.42 + 0.58 * np.exp(-np.maximum(0, t - 0.035) / 0.22)
    return x * env[:, None]

# ───── 楽器ごとの録音。layers は弱い順、その中は叩くたびに使い分ける ─────
INSTRUMENTS = {}   # id -> (pack, curve, [[take, ...], ...])

def inst(name, pack, curve, layers):
    INSTRUMENTS[name] = (pack, curve, layers)

def vd(sub, stem):
    return f"{V}/{sub}/{stem}.flac"

# キック(真上 + キックのマイク)
inst("kick", "drums", 1.5, [[trim(mix((vd("oh/kick", f"oh_kick_snoff_vl{l}_rr{r}"), 1.0),
                                       (vd("kickmic/kick", f"kickmic_kick_snoff_vl{l}_rr{r}"), 0.8)), 0.9, 0.35)
                             for r in (1, 2, 3, 4)] for l in (1, 2, 3, 4)])

# スティックのスネアとクロススティック(強さごとに1本ずつあるので、近い強さを「叩き分け」に使う)
def snare(kind, l, seconds):
    return trim(load(vd("oh/snare", f"oh_snare_{kind}_vl{l}")), seconds, seconds * 0.4)

inst("snare", "drums", 1.6, [[snare("center", l, 0.9) for l in g] for g in ((3, 4, 5), (10, 11, 12), (19, 20, 21), (28, 29, 30))])
inst("rim", "drums", 1.4, [[snare("crossstick", l, 0.6) for l in g] for g in ((3, 4, 5), (8, 9, 10), (13, 14, 15))])

def tom(which, groups, ratio=1.0, art="center", seconds=1.3):
    return [[trim(pitch(load(vd(f"oh/{which}", f"oh_{which}_{art}_vl{l}")), ratio), seconds, seconds * 0.45) for l in g] for g in groups]

TOMS = ((3, 4, 5), (8, 9, 10), (13, 14, 15))
inst("tomHi", "drums", 1.5, tom("htom", TOMS))
inst("tomMid", "drums", 1.5, tom("htom", TOMS, 0.82))
inst("tomLow", "drums", 1.5, tom("ltom", TOMS))
inst("surdoO", "drums", 1.4, tom("ltom", ((4, 5, 6), (11, 12, 13)), 0.74, "halfopen"))
inst("surdoM", "drums", 1.4, tom("ltom", ((4, 5, 6), (11, 12, 13)), 0.74, "muted", 0.7))

def hat(kind, l, r, seconds):
    return trim(load(vd("oh/hh", f"oh_hh_{kind}_vl{l}_rr{r}")), seconds, seconds * 0.45)

inst("hatC", "drums", 1.6, [[hat("closed", l, r, 0.5) for r in (1, 2, 3, 4)] for l in (1, 2, 3, 4)])
inst("hatF", "drums", 1.4, [[hat("pedal", l, r, 0.5) for r in (1, 2, 3, 4)] for l in (1, 2, 3)])
inst("hatO", "drums", 1.5, [[hat("open", l, r, 1.6) for r in (1, 2, 3)] for l in (1, 2, 3, 4)])

# ライド: 真上のマイク + 近めのマイクで芯を足す
inst("ride", "ride", 1.7, [[ping(trim(mix((vd("oh/ride", f"oh_ride_ride_vl{l}_rr{r}"), 1.0),
                                          (vd("mid/ride", f"mid_ride_ride_vl{l}_rr{r}"), 0.6)), 4.0, 2.0, True))
                            for r in (1, 2, 3, 4)] for l in (1, 2, 3)])
inst("rideBell", "ride", 1.7, [[trim(load(vd("oh/ride", f"oh_ride_bell_vl{l}_rr{r}")), 3.0, 1.5, True) for r in (1, 2, 3)] for l in (1, 2, 3)])
inst("rideBrush", "ride", 1.7, [[trim(load(f"{S}/ride/ride_vl{l}_rr{r}.wav"), 3.2, 1.6, True) for r in (1, 2, 3)] for l in (2, 5, 8, 11, 14)])
inst("crash", "cymbals", 1.5, [[trim(load(vd("oh/crash", f"oh_crash_crash_vl{l}_rr{r}")), 4.5, 2.2, True) for r in (1, 2)] for l in (1, 2, 3)])
inst("splash", "cymbals", 1.4, [[trim(load(f"{S}/splash/splash_vl{l}_rr{r}.wav"), 2.2, 1.1, True) for r in (1, 2)] for l in (3, 7, 11)])

# ブラシのスネア(打面と裏側のマイクを混ぜる)
def brush(folder, stem, l, r, seconds, fade):
    return trim(mix((f"{S}/{folder}/{stem}_vl{l}_rr{r}_top.wav", 1.0), (f"{S}/{folder}/{stem}_vl{l}_rr{r}_btm.wav", 0.7)), seconds, fade)

inst("brushTap", "brush", 1.8, [[brush("snare_main", "snare_hit", l, r, 0.9, 0.4) for r in (1, 2, 3, 4)] for l in (1, 3, 5, 8, 11)])
inst("brushSlap", "brush", 1.6, [[brush("snare_dig", "snare_dig", l, r, 1.1, 0.5) for r in (1, 2, 3)] for l in (2, 4, 6)])

# こする音の素材。1回ごとのストローク(ふくらんで引く形)は、演奏するときに付ける
def stir(dl, r):
    x = mix((f"{S}/snare_stir/stir_dl{dl}_rr{r}.wav", 1.0), (f"{S}/snare_stir/stir_dl{dl}_skin_rr{r}.wav", 0.8))
    return x[int(0.8 * SR):int(5.3 * SR)].mean(axis=1)

inst("swirl", "brush", 1.6, [[stir(dl, r) for r in (1, 2, 3, 4)] for dl in (2, 3)])

# ───── パーカッション ─────
def perc(folder, stem, seconds, fade=None, ratio=1.0, mic="close"):
    name = f"{stem}_{mic.capitalize()}.wav"
    path = f"{V}/perc/{mic}/{folder}/{name}"
    if not os.path.exists(path):
        found = glob.glob(f"{V}/perc/{mic}/{folder}/{stem}*")
        if not found:
            raise FileNotFoundError(path)
        path = found[0]
    return trim(pitch(load(path), ratio), seconds, fade if fade else seconds * 0.4)

inst("shaker", "perc", 1.3, [[perc("shaker", f"LShaker_Shake1D_rr{r}", 0.4) for r in (1, 2, 3, 4, 5)]])
inst("shakerBk", "perc", 1.3, [[perc("shaker", f"LShaker_Shake1U_rr{r}", 0.4) for r in (1, 2, 3, 4, 5)]])
inst("cabasa", "perc", 1.3, [[perc("cabasa", f"Cabasa1_Rub_v{v}_rr{r}", 0.5) for r in (1, 2, 3)] for v in (1, 2)])
inst("tamb", "perc", 1.3, [[perc("tambourine", f"Tamb1_Shake_rr{r}", 0.5) for r in (1, 2, 3, 4, 5, 6)]])
inst("pandJing", "perc", 1.3, [[perc("tambourine", f"Tamb1_Shake_rr{r}", 0.22, 0.14, 1.12) for r in (7, 8, 9, 10)]])
inst("agogoHi", "perc", 1.2, [[perc("agogo", f"Agogo_High_v{v}_rr{r}", 1.0) for r in (1, 2, 3)] for v in (1, 2, 3)])
inst("agogoLo", "perc", 1.2, [[perc("agogo", f"Agogo_Low_v{v}_rr{r}", 1.0) for r in (1, 2, 3)] for v in (1, 2)])
inst("cuicaHi", "perc", 1.2, [[perc("cuica", f"Long_p7_Main_vl1_rr{r}", 0.55, 0.2, 1.0, "oh") if False else
                               trim(load(f"{V}/perc/oh/cuica/Long_p7_Main_vl1_rr{r}.wav"), 0.55, 0.2) for r in (1, 2, 3, 4)]])
inst("cuicaLo", "perc", 1.2, [[trim(load(f"{V}/perc/oh/cuica/Long_p2_Main_vl1_rr{r}.wav"), 0.6, 0.22) for r in (1, 2, 3, 4)]])

def conga(stem, seconds, rr=(1, 2, 3)):
    return [perc("conga", f"{stem}_rr{r}", seconds) for r in rr]

inst("congaO", "perc", 1.4, [conga("Conga_22_HitN_1_50", 1.0), conga("Conga_22_HitN_51_100", 1.0), conga("Conga_22_HitN_101_127", 1.0)])
inst("congaM", "perc", 1.4, [conga("Conga_17_HitHM1_1_70", 0.35), conga("Conga_17_HitHM1_1_70", 0.35, (4, 5, 6))])
inst("congaS", "perc", 1.4, [conga("Conga_17_HitHM1_71_127", 0.6), conga("Conga_17_HitHM1_71_127", 0.6, (4, 5, 6))])
inst("tumba", "perc", 1.4, [[perc("tumba", f"Tumba_24_HitN_{v}_rr{r}", 1.1) for r in (1, 2, 3)] for v in ("1_40", "41_70", "71_100", "101_127")])
for name, folder, stem in (("bongoHi", "bongoh", "BongoH"), ("bongoLo", "bongol", "BongoL")):
    inst(name, "perc", 1.4, [[perc(folder, f"{stem}_Hit1_v{v}_rr{r}", 0.6) for r in (1, 2, 3)] for v in (1, 2, 3)])
inst("claves", "perc", 1.2, [[perc("claves", f"Claves1_Hit_v{v}_rr{r}", 0.4) for r in (1, 2, 3)] for v in (1, 2, 3)])
inst("cowbell", "perc", 1.3, [[perc("cowbell", f"Cowbell1_Normal_v{v}_rr{r}", 0.7) for r in (1, 2, 3)] for v in (1, 2, 3)])
inst("guiroS", "perc", 1.2, [[perc("guiro", f"Guiro_Fast_rr{r}", 0.45) for r in (1, 2, 3, 4)]])
inst("guiroL", "perc", 1.2, [[perc("guiro", f"Guiro_Med_rr{r}", 0.8) for r in (1, 2, 3, 4)]])
inst("triM", "perc", 1.2, [[perc("triangle", f"Triangle1_HitM_v1_rr{r}", 0.45) for r in (1, 2, 3, 4)]])
inst("triO", "perc", 1.2, [[perc("triangle", f"Triangle1_Hit_v{v}_rr{r}", 2.4, 1.2) for r in (1, 2, 3)] for v in (1, 2)])

def vc(folder, name, seconds, fade=None, ratio=1.0, base=IDI):
    return trim(pitch(load(f"{base}/{folder}/{name}.wav"), ratio), seconds, fade if fade else seconds * 0.4)

def frame(name, seconds, ratio=1.0):
    return vc("Frame Drum", f"{name}_Sum", seconds, None, ratio, MEM)

inst("pandLow", "perc", 1.4, [[frame(f"HDrumS_Hit_v{v}_rr{r}", 0.6) for r in (1, 2)] for v in (2, 3)])
inst("pandSlap", "perc", 1.4, [[frame(f"HDrumS_HitMuted_v{v}_rr{r}", 0.4) for r in (1, 2)] for v in (2, 3)])
inst("tamborim", "perc", 1.3, [[frame(f"HDrumS_HitMuted_v{v}_rr{r}", 0.25, 1.7) for r in (1, 2)] for v in (2, 3)])

SHK = "Shaker, Small"
inst("maracas", "perc", 1.3, [[vc(SHK, f"Mid_ShakerHighFaster_{d}_rr{r}", 0.3) for d in ("Down", "Up") for r in (1, 2)]])

def wood(ratio):
    return [[vc("Woodblock", n, 0.35, None, ratio) for n in g] for g in
            (("wood_click_pp_rr1", "wood_click_pp_rr2", "wood_click_pp_rr3"),
             ("wood_click_mp", "wood_click2_mp"), ("wood_click_f_rr1", "wood_click_f_rr2"))]

inst("woodHi", "perc", 1.2, wood(1.0))
inst("woodLo", "perc", 1.2, wood(0.78))
inst("cajonLo", "perc", 1.4, [[vc("Cajon", f"Cajon_hit2_{v}_rr{r}", 0.7) for r in (1, 2)] for v in ("pp", "mp", "f")])
inst("cajonHi", "perc", 1.4, [[vc("Cajon", f"Cajon_hit1_{v}_rr{r}", 0.6) for r in (1, 2)] for v in ("mp", "f", "fff")])
inst("clap", "perc", 1.2, [[vc("Claps", f"Clap_rr{r}", 0.5) for r in (1, 2, 3, 4, 5, 6)]])
inst("chimes", "cymbals", 1.0, [[trim(load(f"{IDI}/Mark Trees/Legacy/windchimes_{n}1.wav"), 3.5, 1.5, True) for n in ("asc", "desc", "slowAsc")]])

# ───── 音量の基準(中くらいの強さで叩いたときの大きさ) ─────
# 打楽器は v0.2 までの計算の音と同じ大きさにそろえる。シンバルとブラシは耳に刺さらない値を直接指定する
LOUDNESS = dict(kick=0.27, snare=0.085, rim=0.09, hatC=0.070, hatF=0.080, hatO=0.10, crash=0.075, splash=0.085,
                tomHi=0.17, tomMid=0.165, tomLow=0.19, shaker=0.09, shakerBk=0.095, cabasa=0.09, maracas=0.085,
                tamb=0.095, pandLow=0.20, pandSlap=0.08, pandJing=0.085, tamborim=0.10, surdoO=0.27, surdoM=0.24,
                agogoHi=0.15, agogoLo=0.15, cuicaHi=0.14, cuicaLo=0.14, congaO=0.19, congaM=0.10, congaS=0.11,
                tumba=0.19, bongoHi=0.10, bongoLo=0.11, claves=0.13, woodHi=0.12, woodLo=0.12, cowbell=0.14,
                guiroS=0.07, guiroL=0.065, triM=0.08, triO=0.12, cajonLo=0.21, cajonHi=0.11, clap=0.12, chimes=0.11)
PEAK = dict(ride=0.46, rideBell=0.34, rideBrush=0.34, brushTap=0.42, brushSlap=0.55, swirl=0.17)   # 一番強い打ち方の最大値
LAYER_VEL = {1: [0.70], 2: [0.40, 0.80], 3: [0.30, 0.60, 0.92], 4: [0.26, 0.46, 0.68, 0.92], 5: [0.18, 0.34, 0.52, 0.72, 0.94]}

def short_rms(x):
    m = x if x.ndim == 1 else x[:, 0]
    w = 1440
    return max(np.sqrt(np.mean(m[a:a + w] ** 2)) for a in range(0, max(1, len(m) - w), 480))

def flac(data):
    ch = 1 if data.ndim == 1 else data.shape[1]
    tmp = os.path.join(OUT, "_tmp.flac")
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "f32le", "-ac", str(ch), "-ar", str(SR), "-i", "-",
                    "-sample_fmt", "s16", "-compression_level", "8", tmp],
                   input=data.astype(np.float32).tobytes(), check=True)
    with open(tmp, "rb") as f:
        out = f.read()
    os.remove(tmp)
    return out

os.makedirs(OUT, exist_ok=True)
for old in glob.glob(f"{OUT}/*.flac") + glob.glob(f"{OUT}/*.pack"):
    os.remove(old)

packs, rows = {}, []
for name, (pack, curve, layers) in INSTRUMENTS.items():
    vels = LAYER_VEL[len(layers)]
    takes = min(len(l) for l in layers)
    normalised = []
    for li, layer in enumerate(layers):
        # 同じ強さの録音は、同じ倍率で大きさをそろえる(叩くたびの自然な差は残す)
        g = 0.9 / max(np.abs(t).max() for t in layer[:takes])
        for ti, take in enumerate(layer[:takes]):
            packs.setdefault(pack, []).append((f"{name}_{li}_{ti}", flac(take * g)))
        normalised.append([t * g / 0.9 for t in layer[:takes]])
    if name in PEAK:
        peak = PEAK[name]
    else:
        mid = int(np.argmin([abs(v - 0.62) for v in vels]))
        level = np.mean([short_rms(t) for t in normalised[mid]])   # 最大値を1にそろえたときの大きさ
        peak = min(2.0, LOUDNESS[name] / level / (0.62 ** curve))
    rows.append((name, len(layers), takes, vels, peak, curve))

for pack, entries in packs.items():
    with open(f"{OUT}/{pack}.pack", "wb") as f:
        f.write(b"SPK1" + struct.pack("<I", len(entries)))
        for name, data in entries:
            f.write(struct.pack("<B", len(name)) + name.encode() + struct.pack("<I", len(data)) + data)
    print(pack, round(os.path.getsize(f"{OUT}/{pack}.pack") / 1e6, 1), "MB")

with open(f"{ROOT}/Source/dsp/Recorded.h", "w", encoding="utf-8") as f:
    f.write("// tools/make_samples.py が書き出す一覧。手で直さないでください。\n")
    f.write("// vel はそれぞれの段階がどの強さで叩いた音か、peak は一番強いときの大きさ、curve は強弱の差の大きさ\n")
    f.write("#pragma once\n#include \"Instruments.h\"\n\nnamespace soi\n{\n\n")
    f.write("struct Recorded { int inst; int layers, takes; float vel[5]; float peak, curve; };\n\n")
    f.write("inline constexpr Recorded kRecorded[] =\n{\n")
    for name, nl, takes, vels, peak, curve in rows:
        v = ", ".join(f"{x:.2f}f" for x in vels)
        f.write(f"    {{ i_{name}, {nl}, {takes}, {{ {v} }}, {peak:.3f}f, {curve:.2f}f }},\n")
    f.write("};\n\n} // namespace soi\n")

with open(f"{OUT}/LICENSE.txt", "w", encoding="utf-8") as f:
    f.write("""The recordings in this folder are cut and processed from these libraries,
all released under CC0 1.0 Universal (public domain dedication):

- Virtuosity Drums    https://github.com/sfzinstruments/virtuosity_drums
- Swirly Drums        https://github.com/sfzinstruments/karoryfer.swirly-drums
- VCSL (Versilian Community Sample Library)  https://github.com/sgossner/VCSL
""")
print(len(rows), "instruments,", sum(len(e) for e in packs.values()), "recordings")
