# ChaosDiving
M5Stack CoreS3 / StopWatch 向け海洋レトロSFゲーム。現在は初期試作 v0.0.12。
- [設計](docs/GAME_DESIGN_PLAN.md) / [無限海域・嵐](docs/PROCEDURAL_WORLD_V0_5.md) / [実装状況](docs/IMPLEMENTATION_STATUS.md)
- [M5BootLoader規約](https://github.com/souten-yd/M5BootLoader/blob/main/docs/app-guide.md) に従う。
## ビルド（書き込み禁止）
```sh
pio run -e cores3-launcher
pio run -e stopwatch-launcher
cmake -S test -B build/test && cmake --build build/test && ctest --test-dir build/test --output-on-failure
```
pioarduino 55.03.313、M5Unified/M5GFX 0.3.1固定。**pio run -t upload を使わない。** ランチャーから導入。CIのartifactにchaosdiving-launcher.bin / chaosdiving-cores3-launcher.bin（別artifact）とSD用 apps/chaosdiving/ を含める。ControlDeckの目録登録は後続。
## 操作（両機種）
港 DIVE、海中タップでマス移動、魚に到達で泡捕獲、画面が追従し、右端の出口で次区画・左端で前区画、SURFACEで帰還。結果CONTINUE、港LAUNCHERで戻る。時計は中央320×240のタッチのみ。日数は正常帰還で進む、7日または空気ゼロで海域が変わる。恒久コインは保持。
## 素材
assets/palette.json と assets/art.json → tools/pack_assets.py → build/asset-pack/ および内蔵ヘッダ。SDは /apps/chaosdiving/data/、ControlDeckも同じ相対パスで提供。shimによる自動選択、サイズ/CRC照合、不一致は内蔵へ。通信は起動時のみ。Wi-Fi鍵の書換えなし。
既存コンセプトの潜水士・魚を16×16論理タイルに変換し2倍表示。試作は実機未検証、詳しくは実装状況を参照。

## v0.0.3 操作
港 MENUで4種の食材から除外する1皿を選択（星もの研究前は固定）。SELLで1匹売却。FISH→CAST→緑帯に入った時にREEL。成功で在庫追加、日数は変わらない。潜水で3区画ごとのビーコンにタップ移動すると帰還起点になり、無事帰還後は次の出発地点になる。死亡/嵐で起点を失う。旧セーブは読み込み互換。

## v0.0.4 操作
DRONE: ビーコン点灯後、回収/探査・5分/1h/8h・外すモジュールを選択、SEND、終了後CLAIM。時計未設定ならランチャー側で時刻設定。嵐/死亡は途中結果を残す。GEAR: コインと部品で4装備を各2段強化。12バイオームは新世界から適用。旧セーブ互換。実機未検証。

## v0.0.5 操作
潜水の危険セルは赤黄の足元マーク。帰還余裕が不足する泡捕獲は再タップで確定。釣りはCAST→HOLDを長押し/離す、適正帯で巻き進める。AUTOで支援。港のBOOKで魚図鑑、MAPでバイオーム記録。評判は営業結果で成長。実機未検証。

## v0.0.6 画面
StopWatchの潜水は384×192の視野と外周空気計、下部RETURNに変更。その他画面は共通320×240。港に星船と寿司屋、評判に応じる灯り、7日目の嵐予兆。寿司・ウキ・釣り場のドット絵、潜水士の2フレーム泳ぎ表現。実機未検証。

## v0.0.7 泡と遊泳
魚が種ごとの周期で泳ぐ。魚を短くタップで適正サイズの泡、長押しで1〜3段の泡（250/600/950msが境界）、離して確定。小さい泡は発射せず、大きすぎる泡は余分な空気を使う。押した魚を固定、24px超のドラッグで取消。危険なら再タップ。移動のみのタップは捕獲しない。

## v0.0.8 生態系・経営
16魚種、12バイオームの生息分布。魚種は図鑑で個別記録、在庫は従来4食材系統。適正サイズの長押し泡は上質、売却価格+50%。MENUのSIGは看板料理（需要+1、基準価格+20%）、左側は除外皿、SELLは個別売却。REQUESTは通常3系統の求む札、営業販売で+12G、期限なし。図鑑NEXTで4ページ。旧セーブ互換。

## v0.0.9 海図と記録
第2/5/8区画の発光端末をタップして回収し、無事帰還すると記録と部品が確定。BOOK→RECORDSで閲覧。MAPは確定到達済み区画の実地形をPREV/NEXTで閲覧。嵐・死亡で海図を初期化、確定研究は維持。旧セーブ互換。

## v0.0.10 演出
帰還時に営業・嵐・救助のドット絵を再生。SKIPで結果、CONTINUEで港へ。報酬と世界更新は演出前に保存。ウキ稼働中は星船通路を描画。実機未検証。

## v0.0.11 複合海域と施設
新生成器は第4区画以降に2バイオームの混在と回収施設を生成。SALVAGEは部品2、ARCHIVEは24G、無事帰還で確定。1潜水最大3施設、同一施設は1回、次の日に再出現。旧周期は次のリセットまで従来地形。実機未検証。

## v0.0.12 恒久研究
GEAR→LAB。潜水・経営・回収の各2研究、NEXTで系統変更。記録片/星もの解析/先行研究とコイン・部品が必要。選択後もう一度タップで確定。研究効果は死亡・嵐でも維持。旧140Bセーブ読み込み互換。実機未検証。
