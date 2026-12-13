# 試しの命令の目録（USB シリアル・`t <命令>`）

実機の試験は USB シリアルからこの命令で回す（M5BootLoader の AGENTS.md 3 章 11）。命令の本体は `src/main.cpp` の `testCommand`。
**保存しない**と書いた物は NVS に残らない（利用者の設定を変えない）。保存する物（`t gfx Ns` など）は、試しの後に必ず戻す。

| 命令 | すること |
|---|---|
| `t dive` | 港から潜る（嵐の日の確認も飛ばす） |
| `t dun N` | 潜水中にダンジョン N へ入る |
| `t at z [r c]` | 区 z の行 r・列 c の近くへ飛ぶ（深い所を同じ所で測る） |
| `t go dx [dy]` | 今の所から dx,dy へ泳がせる（区の境目を越えるコマを測る） |
| `t air [0\|1]` | 潜水の空気を満タンに保つ。**保存しない**。長い潜水を同じ深さで測るとき（1 分目と 5 分目の比較など）。2026-12-14 |
| `t objs` | 潜水の物の数（魚・群れ・かけら・粒・events・区の物・弧の取っておきの作り直し）。長い潜水で何が増えるかを見る |
| `t end` | 潜水を終えて港へ戻す |
| `t back` | 港の「終わる」と同じ道で OS のホームへ戻る |
| `t leave` | 潜水の素材を手放す |
| `t key a\|b\|ab\|pwr [ms]`・`t tap x y`・`t rawtap x y` | 物理ボタン・タップを押す（`rawtap` は補正の前の座標） |
| `t setkey` | 設定の物理ボタンと同じ道で設定を開く・閉じる |
| `t ui` | 今の画面の id・送った回数・開いている物 |
| `t shot` | 描く面を base64 で送る（M5BootLoader の `tools/shot2png.py` で絵に） |
| `t state`・`t stack`・`t heapmap` | 状態・スタックとヒープ・PSRAM の 16KB 以上の塊の並び |
| `t prof [reset]`・`t tl`・`t scrprof [reset]` | 潜水の段ごとの時間・1 コマの流れ・画面の描きと送りの時間 |
| `t gfx 0\|1\|2\|3[s]`・`t gfxc HEX`・`t gfxc3 0\|1` | 画質（`s` を付けると NVS に残す。付けなければ保存しない） |
| `t snd N` | 音の段。**保存しない** |
| `t aprefill 0\|1`・`t amxpush 0\|1` | 画面を描く前に音を満たすか・送る間に音の錠を外すか（音割れの切り分け） |
| `t scrfail` | 港の札が揃わなかった状態を作る |
| `t dual`・`t rest`・`t rspan`・`t rdma`・`t rsend`・`t gfxsend`・`t pwr` | 描く形・送り方の試し（詳しくは `src/main.cpp` の注記） |
