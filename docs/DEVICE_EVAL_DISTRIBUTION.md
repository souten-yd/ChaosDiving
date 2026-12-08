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

## v0.0.28 統合評価パッケージ
全CI成功後の evaluation-package ジョブで chaosdiving-evaluation-package を生成。両機種bin、Release互換のmanifest.json（id/version/boards/file/size/sha256/icon/color）、chaosdiving-data.zip（data直下の4ファイル、管理者が既存の素材ZIP登録へ）、chaosdiving-cores3-sd.zip、icon.png、SHA256SUMS、QA_ONLY.txt（コミット識別）を格納。bin/SD一致・両機種版・アイコン・共通素材の全digest・異なる機種binを検査。**公開Releaseではない。** ControlDeck登録コードのDraft: https://github.com/souten-yd/ControlDeck/pull/1025 。ControlDeckの既存Release取込は正式Releaseのみで、素材ZIPは別の管理者登録経路。本番登録・マージ・公開は未実施、別途実機確認が必要。
