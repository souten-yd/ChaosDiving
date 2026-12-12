# ChaosDiving 開発規約
- M5BootLoader の [AGENTS.md](https://github.com/souten-yd/M5BootLoader/blob/feat/elf-os/AGENTS.md) を作業前に読む。M5 の機器・アプリ・M5OS・速さ・取り込みの決まりはそこに 1 か所にまとまっている（2026-12-14 に統合。docs/rules.md は廃止）。
- 両機種を同時に開発。機種差は Board.h に閉じ込める。独自 OTA 禁止、pio run -t upload 禁止、NVS/区画表を消さない。実機書き込みは上流規約を守る。
- 素材は assets/ を正本にし、SD→ControlDeck HTTP→内蔵を shim に任せる。取得は場面開始前、照合失敗時は内蔵へ。鍵を記録しない。
- PR・報告・Releaseノートは日本語。設計PRは承認なしにマージしない。CIと両機種の実機検証を区別。
- 速さは M5BootLoader の AGENTS.md 4 章と [perf-checklist](https://github.com/souten-yd/M5BootLoader/blob/feat/elf-os/docs/perf-checklist.md) に従う。作り始めと大きな改修の前に「A. 作り始めに決めること」、遅いときは「B. 遅いときの順番」。試した手は記録の章と「C. 試した手の一覧」に数字で足すだけでなく、学びをチェックリストの A・B と決まりそのものへ反映して書き直す（足す・直す・まとめる・消す）。結果が出たとき・取り込むとき・Release のときに磨く（2026-12-14 利用者「軽量化をノウハウとしてチェックリストに整備し、今後もブラッシュアップする」「チェックリストやルールをブラッシュアップという意図」）。取り込む前に、本体の版（cores3-launcher・stopwatch-launcher）と ELF の両方のビルド・ctest・ASan・実機を通す。
