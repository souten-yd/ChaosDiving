# 実機評価用の配布準備 v0.0.23

PR #1 の Actions で対象コミットの全ジョブが成功したものを使用。Releaseではなく試験用artifact。ユーザー承認と両機種H01〜H10の結果が揃うまで公開リリース・ControlDeck本番登録を行わない。

| 機種 | Actions artifact | ファームウェア |
|---|---|---|
| CoreS3 | chaosdiving-cores3-launcher | chaosdiving-cores3-launcher.bin |
| StopWatch | chaosdiving-stopwatch-launcher | chaosdiving-launcher.bin |

CoreS3では展開した artifact の apps/chaosdiving/ に app.bin, app.json, data/manifest.json, palette.bin/art.bin/audio.bin が揃う。data配下に3素材。ランチャーのSD経由インストールを使用。SDへ書く場合は上流 tools/sdctl.py の現在の --help と rules.md を確認し、正しい機器/ポートを指定する。StopWatchにはSDがないため、上流のControlDeck目録インストール経路を使用する。未登録状態では目録から取得できない。独自フラッシュ書き込み、区画変更、NVS消去は禁止。

## ControlDeck連携の次工程
上流M5BootLoader app-guide 5章の指定どおり、ControlDeck backend/app/companion/apps.py の APPS に repo souten-yd/ChaosDiving、両機種の資産名を登録する別PRを作成。実機合格後に承認されたGitHub Releaseを取り込み、SHA256、icon/color/description、素材のdata_manifestとRangeを確認。目録の実装現状を確認してから変更する。端末からGitHub/NASを直接参照しない。機器鍵をログに残さない。

## 評価
HARDWARE_QA.mdに各機種の結果を記録。USBシリアル perf reset → 同じ潜水/釣り操作 → perf。render requests, skipped_tiles, skipped_hud, tile_banner_bytes と既存のp95を記録。tile_banner_bytesはタイルとバナーのpushImageデータ量の推計（他の描画・バス制御を含まない）。端末の実測値、目視で残像・欠け・ゲージの更新漏れを確認。キャッシュ使用量CoreS3約12.8KiB相当(50×257B)、StopWatch約18KiB(72×257B)。実測のRAM余裕を必ず確認する。
