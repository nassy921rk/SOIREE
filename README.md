# SOIREE (v0.4) — ブラシとボサのリズム・シーケンサ

ジャズ、ボサノヴァ、サンバ、ラウンジ向けの、静かなドラム&パーカッション音源です。
楽器の音は CC0(権利放棄)の生録音です(指パッチンだけは使える録音がなく、計算で作っています)。VST3 と Standalone(単体アプリ)。

## GitHub でビルドする(Windows 用のファイルを作る)

1. GitHub で新しいリポジトリを作ります(名前は `soiree` など。README などは追加しない)。
2. `SOIREE_source.zip` をパソコンで展開します。
3. リポジトリの画面で `uploading an existing file` を押し、展開した中の
   `CMakeLists.txt`、`README.md`、`Source`、`Assets`、`tests`、`tools` をドラッグして `Commit changes` を押します。
4. `Add file` → `Create new file` を押し、ファイル名の欄に `.github/workflows/build.yml` と打ちます。
5. 展開した中の `.github/workflows/build.yml` をメモ帳で開き、中身を全部コピーして貼り、`Commit changes` を押します。
   (`.github` が見えないときは、エクスプローラーの「表示」→「隠しファイル」をオン)
6. `Actions` タブを開き、緑のチェックが付くまで待ちます(10〜20分ほど)。
7. 終わった項目を開き、下の `SOIREE-Windows` をダウンロードします。
8. `SOIREE.vst3` フォルダーを `C:\Program Files\Common Files\VST3` に入れ、DAW でプラグインを再スキャンします。
   `SOIREE.exe` はそのまま起動して試せます。

赤い×になったときは、赤くなった手順のログの最後の20〜30行を貼ってください。

## 使い方

### まず鳴らす
1. 左の `SONGS` を押して、曲のひな形(例: `Bossa Nova Song`)を選びます。
2. 上の丸い再生ボタンを押します。起動直後の数秒は `Tuning the kit...`(音の準備中)です。

### 1つのビートを作る
1. `A`〜`F` のどれかを押します(6個まで別々のビートを持てます)。
2. `LOOP BEAT` を押すと、そのビートだけを繰り返します。
3. 左の `GROOVES` から叩き方を選びます。`PERC` を選ぶと、上にパーカッションを重ねられます。
4. 升目をクリック: ふつう → 強い → 弱い → 消す。
5. 升目を右クリック: フラム(f)、ドラッグ(d)、2つ打ち(2)、3つ打ち(3)。
6. 楽器の名前をクリックすると試し聴き。`M` はミュート。`+ Instrument` で楽器を足せます。
7. `8th / Triplet / 16th` は升目の細かさ、隣は小節数と拍子です。

### フィルイン
- `FILL` の一覧から選び、`FILL NOW` でその小節の終わりに1回入ります(`LOOP BEAT` で再生中)。
- `AUTO EVERY` をオンにすると、決めた小節数ごとに自動で入ります。

### 曲を組む(下の Song)
1. `PLAY SONG` を押します。
2. `+ ADD` で区切りを足します。区切りをクリックして、下の一覧で設定します。
   - PLAYS: どのビートか(A〜F)
   - LENGTH: 何小節くり返すか
   - FILL AT THE END / FILL ALSO: 区切りの最後のフィル / 途中にも入れる
   - WHO PLAYS: パーカッションだけ、キックとスネア抜き、静かに、など
   - ENDING: `Break (stop)` は最後の2拍で止める、`Final hit` は締めの一打
   - CRASH IN / CHIME IN: 頭でシンバル / ウインドチャイム
3. `DUPLICATE`、`DELETE`、`< MOVE`、`MOVE >` で並べ替えます。

### DAW に持っていく
- `DRAG BEAT MIDI` / `DRAG FILL MIDI` / `DRAG SONG MIDI` を DAW のトラックへドラッグします
  (クリックするとデスクトップに保存)。
- ドラッグした MIDI で SOIREE を鳴らすときは、二重に鳴らないように `SEQ SOUND` をオフにします。
- DAW が再生中は、DAW のテンポと位置に合わせます(画面に `TEMPO (DAW)`)。
  ワルツや5拍子を使う曲は、DAW 側の拍子も合わせてください。

### 保存
- 左下の欄に名前を入れて `SAVE BEAT` / `SAVE SONG`。`MINE` から読み出せます。
- DAW のプロジェクトにも、曲の内容は保存されます。
- `UNDO` で1つ前に戻せます。

### つまみ
- MIXER: 楽器の種類ごとの音量
- ROOM / SIZE: 部屋の響き、WARMTH: 高音を丸く、TAPE: 揺れ、VINYL: レコードノイズ(初期値0)、WIDTH: 左右の広がり
- HUMAN: 人間らしいゆれ、COMPING: ジャズの合いの手を自動で足す、DYNAMICS: 強弱の幅
- SWING: 跳ね、TEMPO: 速さ(上下にドラッグ)

### MIDI LEARN
`MIDI LEARN` を押す → つまみか楽器名をクリック → 機材のつまみやパッドを動かします。
つまみを右クリックすると割り当てを外せます。

## 作り手向けメモ
- 名前 SOIREE、会社 BedroomLab、メーカーコード Blab、プラグインコード Soir(仮に決めたもの)
- MIDI LEARN と自分の曲の保存先: `%APPDATA%\BedroomLab\SOIREE`
- 色は `Source/PluginEditor.h` の上の一覧だけで変えられます
- 叩き方・フィル・ひな形は `Source/dsp/Library.h` に文字の譜面で書いてあります
- 楽器の録音: Virtuosity Drums、Swirly Drums、VCSL(すべて CC0 1.0。`Assets/samples/LICENSE.txt`)。作り直すときは `tools/make_samples.py`
- 本物が無い楽器の代わり: パンデイロとタンボリンはフレームドラム、スルドはフロアタムを低くした音です
- 画面の文字は Cormorant Garamond と Jost(SIL Open Font License。`Assets/FONT_LICENSES.txt`)
- テスト: `tests/render.cpp`(音)、`tests/plugin.cpp`(プラグイン全体。MIDI の割り当て表を消すので開発用)

## 画面のドラムセット

上のドラムは、鳴った所が光ります。クリックするとその音が鳴ります(MIDI LEARN 中は、ノートの割り当て先になります)。
