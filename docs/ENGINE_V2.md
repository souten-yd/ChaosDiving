# ChaosDiving engine v2

「動き・音楽・絵がファミコンレベル」への大改修の土台。ゲームの仕組み（`include/chaos/game.hpp` ほか）は変えず、描画・動き・音・素材の読み込みだけを差し替えられるようにした。見た目は仮素材。実機の測定は未実施（下の手順で測る。数値の見積りは「推定」と書く）。

## 構成
| 層 | 場所 | host 試験 |
|---|---|---|
| 形式の読み手 | `include/engine/format.hpp`（CDS2 スプライト・CDL2 層・CDA2 音・CDM2 目録） | test_engine_store |
| 描画の基礎 | `gfx.hpp`（Surface・blit・色キー・4bit アルファ・反転・クリップ・加算）`layers.hpp`（視差・タイル）`anim.hpp` | test_engine_core |
| 動き | `ease.hpp`（easing 15 種・Tween・Spring・smoothDamp・CameraFollow）`particles.hpp``transition.hpp` | test_engine_core |
| 差分の転送 | `dirty.hpp`（変わったタイル→少数の矩形。準備コストで併合） | test_engine_core |
| 音 | `adpcm.hpp``mixer.hpp`（音楽 1 本＋効果音 6 声・クロスフェード・ducking・先読みストリーム） | test_engine_audio |
| 読み込み | `store.hpp`（外→本体の予備→無し・CRC・予算） | test_engine_store |
| 実機の層 | `src/engine_dev.h`（launcher::assets の読み口・Presenter・M5.Speaker 出力）`src/dive_v2.h`（潜水画面の結線） | ビルド＋実機 |
| 道具 | `tools/cdpack.py` `make_placeholder_v2.py` `pack_assets.py`、試験 `test_cdpack.py` | CI |
| 不具合の記録 | `docs/ASSET_PIPELINE_ISSUES.md` | |

純粋な部分は Arduino に依存せず、同じヘッダが host の試験と firmware で動く（byte 入れ替えの canvas も `Surface.swapped` で両方試験）。

## 素材の形式 v2（全部リトルエンディアン・データは 4 バイト境界）
パックは「ファイルの束」。1 ファイル＝1 つの組。どの道（SD・Wi-Fi・本体）でも同じファイル名で届く（launcher::assets のパス）。`manifest2.bin` が全体の目録で、読み手は大きさと CRC32 を照合する。

- **CDS2（スプライトの組）**: ヘッダ 16B（mode 0=色キー・1=4bit アルファ、key、スプライト数、コマ数、CRC）→ 名前表（16 文字・コマの開始と数・loop 0 繰り返し/1 一度/2 往復）→ コマ表（オフセット・w・h・**原点 ox,oy**・**時間 ms**）→ 画素（RGB565、A4 は直後に w*h の 4bit）。透過色の既定は 0xF81F（MediaForge の rgb565 と同じ）。
- **CDL2（層）**: kind 0=画像（視差スクロール）/1=タイル（`tileSize` ごとの絵＋ cols×rows の番号表。0xFFFF=空）。mode は色キー/4bit アルファ/不透明（memcpy の速い経路）。視差の速さは q8.8（256=カメラと同じ）、wrapX/wrapY、offsetY。タイルは 1 枚の画素数が偶数であること。
  - **8bit パレット（mode 3 色キー・4 不透明。v0.9.7〜）**: 画素は 1 画素 1 バイトの番号（w*h バイト・タイルは枚ごと）。ヘッダ 44 に u32 palOff（256×u16 RGB565 の表・4 の倍数・cdpack は 48 に置く）、30 に u8 keyIdx（mode 3 の透明の番号＝cdpack は 255・表のその番号は key の色）。画素は表の後ろ（4 の倍数）。alphaOff は使わない（A4 は 16bit のまま）。読み手は PSRAM から読む量が半分になり、描くときは `d[x]=lut[番号]`（lut＝表を色替え・出力のバイト順まで焼いた 512B。描く呼び出しごと・描き手ごとに `PalLut` をスタックへ。共有しない）。
  - cdpack は 256 色以下の層・タイル（色キーなら key 以外が 255 色まで）を自動でパレットにする（無劣化）。256 色を超える層（bg_wide など）・A4 は 16bit のまま。0.9.6 と同じ 16bit だけの束は `cdpack.py --no-pal8`（環境変数 CDPACK_NO_PAL8=1・項目の "pal8": false）。CDS2（スプライト）は今回は 16bit のまま。
  - 古い読み手（〜0.9.6）は mode>2 を false で拒む（test_pal8 が 0.9.6 の format.hpp の写しで確かめる）。素材だけ先に配ると古い本体では層が読めない＝本体と束は一緒に配る。
- **CDA2（音）**: モノラル。codec 0=PCM16・1=IMA-ADPCM。固定長ブロックなのでどこからでも読み始められる（ループ・ストリームが軽い）。ADPCM は blockBytes 256 で 505 サンプル/ブロック（8..512、4 の倍数）。ループは loopStart/loopEnd（サンプル。loopEnd=0 でなし）。role 0=効果音・1=音楽。
- **CDM2（目録）**: 40B×N（パス 28 文字以内・種類・stream フラグ・大きさ・CRC32）＋ packVersion。

読み手は全範囲を検査し、壊れたファイル（1 ビット反転・途中で切れ・奇数アドレス）は `false` で返す（試験済み。sanitizer でも通る）。

### 入力と pack.json
入力は PNG の連番・スプライトシート＋Aseprite 互換 JSON（`frames` は配列でもハッシュでも可。`frameTags`＝1 タグ 1 スプライト、1 タグだけなら `name`。`slices` の `anchor`/`pivot` が原点。トリムされたコマの原点は補正する）・MediaForge の `rgb565`＋寸法 JSON・WAV（8/16/24bit）。

`assets/v2/pack.json` を置くと、仮素材の代わりにそれが使われる（ビルドで自動）。例:
```json
{"packVersion": 2, "items": [
 {"out":"spr_main.cds","type":"sprites","builtin":true,"sprites":[
   {"name":"diver_idle","frames":["diver/a0.png","diver/a1.png"],"ms":120,"origin":[12,20]},
   {"name":"hero","sheet":"hero.png","json":"hero.json","origin":"bottom-center"},
   {"name":"kingyo","rgb565":"kingyo.rgb565","json":"kingyo.json","loop":"pingpong"},
   {"name":"coin","png":"coin.png","grid":[16,16],"ms":80}]},
 {"out":"bg_far.cdl","type":"layer","image":"far.png","mode":"key","parallax":[0.2,0.1],"wrap":[true,false],"builtin":true},
 {"out":"tiles.cdl","type":"tilemap","tileset":"tiles.png","tileSize":[32,32],"map":[[0]],"mode":"key","builtin":true},
 {"out":"bgm_long.cda","type":"music","wav":"bgm.wav","rate":22050,"loop":[1.5,40.0],"stream":true},
 {"out":"sfx_pop.cda","type":"sfx","wav":"pop.wav","builtin":true}]}
```
- `builtin:true` のファイルだけが firmware に埋め込まれる（外の道が全部だめなときの予備）。**予備は小さく**（仮素材で約 95KB）。大きい素材は外へ。
- `loop` は秒（小数）かサンプル（整数）。`loopWhole:true` で全体。効果音の `codec` 既定は `auto`（ADPCM の SNR が 20dB 未満なら PCM。ASSET-001）。
- 名前は ASCII・スプライト 16 文字以内・パス 28 文字以内。

### デザイン担当が素材を入れる手順
1. `assets/v2/` に PNG・JSON・WAV と `pack.json` を置く（`python tools/make_placeholder_v2.py <dir>` が各入り口の見本を作る）。
2. `pip install pillow` → `python tools/cdpack.py assets/v2/pack.json build/mypack` で単体確認（SNR の注意が出る）。
3. `python tools/pack_assets.py`（pio・CI でも自動）で `build/asset-pack/` と本体の予備（`include/generated_engine.h`）ができる。`manifest.json` に sha256 つきで載る（ControlDeck 登録の既存の仕組み）。
4. 実機へは 3 つの道: 本体（予備のみ）/ CoreS3 の SD（`/apps/chaosdiving/data/` に `build/asset-pack/` の中身をコピー）/ StopWatch の Wi-Fi（ControlDeck の `/apps/chaosdiving/data/` から。取り込みは `Store::enqueue/loadNext` で 1 つずつ）。ファイル名は変えない。`packVersion` を上げる。
5. コードから使う名前は `src/dive_v2.h` の `enter()`（`spr_main.cds` `spr_fx.cds` `bg_far.cdl` `bg_mid.cdl` `bg_wide.cdl` `tiles.cdl` と sprite 名 `diver_idle` `fish_aji/tai/tako/star` `glow` `bubble`、音 `sfx_*.cda` `bgm_dive.cda` `bgm_long.cda`）。名前が無ければ手続きの形で描く（落ちない）。

## 描画
- 面（canvas）は RGB565 の 1 枚（CoreS3 320×240=150KB、StopWatch は丸い画面の UI 全体 384×342=263KB）。潜水画面は毎フレーム「グラデーション→視差の層→地形タイル→目印→魚→ダイバー→粒子→画面切り替えの覆い」の順に描き、上下の HUD 帯は変わったときだけ描き直す（canvas は残る）。
- 転送の方式（`present` コマンドで実行中に切り替え）: `full`・`diff`・`dma`・`dbuf`・`dbufdiff`。ChaosHead が CoreS3 で実測した方式（dbufdiff が最良）を移した。差分は 32×16 のタイルで比べ、`dirty.hpp` が矩形にまとめる（既定: 準備コストを 1500 画素と見なして併合・80% 超なら全面・16 矩形まで）。**この係数は実機で決める**（`DiffOptions`）。
- StopWatch の窓の始点は偶数に丸める（AMOLED は奇数の始点で崩れる恐れ。要実機確認）。丸い縁の空気メーターは面に重なる点を面へ、外の点を画面へ直接描く。
- canvas の置き場: CoreS3 は内部 RAM に空き（面＋90KB）があれば内部、なければ PSRAM。`canvas internal|psram` で A/B できる。StopWatch は PSRAM。

## 予算（推定。実機で確認する）
| | CoreS3 | StopWatch |
|---|---|---|
| firmware | 1,414,576 → 1,570,448（+155,872。うち仮素材の予備 約 100KB） | 1,443,504 → 1,596,416（+152,912。パーティション上限 4MB の 38%） |
| 静的 RAM | 97,500 → 145,460（+約 48KB。ミキサーの復号バッファ・粒子・Ctx） | 103,576 → 151,552 |
| PSRAM（面・写し・素材） | 面 150KB＋写し 150KB＋素材予算 3MB＋音の輪 8KB | 面 263KB＋写し 263KB＋素材 3MB |
| 全面 push | 約 31ms（ChaosHead の実測。40MHz SPI） | 未測定（QSPI AMOLED） |
| 30fps（33ms）の見込み | 差分転送が前提。静止に近い画面は 1〜5 タイル、スクロール中は全面に近づく | 面が 1.7 倍。まず `present` の 5 方式を測る |
- 素材 1 枚の目安（RGB565）: 24×24×8 コマ＝9KB（4bit アルファなら +25%）、320×200 の背景＝125KB、ADPCM 音楽＝22.05kHz で約 11KB/秒（3 分で約 2MB・ストリームなら RAM は輪の 8KB だけ）、効果音 0.3 秒＝約 2.5KB。素材予算 3MB の使い方は `ENGINE_STORE used=` を見る。
- Wi-Fi の道は音楽をストリームしない（細かい読みが遅い）ので、全体を PSRAM に取る（予算に収まらなければ本体の予備へ）。

## 音
M5.Speaker のチャンネル 2 へ 32kHz モノの混ぜた音を 2048 サンプル（64ms）ずつ最大 2 つ先に積む。音楽は先読みの輪（32 ブロック＝約 0.5 秒）を `loop()` で少しずつ満たす（SD への小さな読みで描画を止めない）。効果音の優先度 1 以上で音楽が 0.35 倍へ下がる（40ms で下がり 350ms で戻る）。場面切り替えは音楽をクロスフェード（既定 0.5〜0.6 秒）。音量はミキサー（master・music・sfx）とスピーカー本体（既存の SND LOW/HIGH）の両方。音が OFF のときは何も鳴らさない。
素材が無ければ従来のトーン（`chaos/audio.hpp`）で鳴る。

## 実機で測る（Opus が行う。ここには実機に触れる手順は無い）
前提: ランチャー経由で書き込み済み。潜水画面（DIVE）に入ってから行う。
1. `python tools/device/measure_engine.py --port /dev/ttyACM0 --label cores3 --sec 20 --stress 0,16 --json out.json` が 5 方式×負荷を自動で回して表を出す。手動なら、シリアルに `present dbufdiff`・`stress 16`・`perf reset`・（20 秒）・`perf`。
2. 見る行: `ENGINE`（`fps_x10` が 300 以上、`slow33`/`slow50` が少ない）、`ENGINE_PRESENT`（`diff`/`rects`/`skipped`/`bytes`）、区間 `scene`（1 フレームの全体）`compose``particles``present``mix``stream`、`frame_interval`。
3. 音: `ENGINE_AUDIO` の `gaps`・`music_underruns`・`stream_misses` が 0。`music long` で長い曲（外の道が要る）、`sfx 0..7`、`music off`。
4. 素材の道: SD なし→本体の予備（`ENGINE_STORE external=0 builtin>0`）、SD に `build/asset-pack/` を置く→`external=1`・`streams=1`、StopWatch は Wi-Fi（`route=1`・streams=0）。壊した 1 ファイル→`crc_bad`/`size_bad` が増えて予備へ落ちる。
5. メモリ: `ENGINE_MEM`（`heap`・`largest`・`psram`）。`canvas internal` で内部へ置けるか。
6. 比較: `engine off`（従来の描画）との fps・見た目。
7. 調整する係数: `DiffOptions.setupPixels`（矩形 1 つの準備を画素数に換算）・`fullPercent`、`AudioOut` の 2048/4 面、`Store` の予算、`ringBlocks`。
コマンド一覧は `help`。

## 未解決・要確認
- 実機の fps・転送方式の優劣（StopWatch の QSPI AMOLED は特に未測定）、canvas の置き場。
- 面が StopWatch の丸い画面の外（四隅）まで転送している（無駄）。行ごとの幅を円で切る最適化は未実装。
- SD の読み（音楽の輪の補充）と画面の DMA の競合は launcher の `quiesce`（waitDMA+endWrite）に任せている。実機で `stream_misses` を見る。
- 素材の不具合は `docs/ASSET_PIPELINE_ISSUES.md`（ASSET-007・008 が未解決）。
