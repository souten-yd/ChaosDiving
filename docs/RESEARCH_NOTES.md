# ChaosDiving — 調査の要点 v0.1

- 2026-12-08。ゲーム性の調査と UI/UX の調査（どちらも同日に実施）を整理したもの。
- 企画への反映は [GAME_DESIGN_PLAN.md](GAME_DESIGN_PLAN.md)、画面の案は [UX_PROPOSALS.md](UX_PROPOSALS.md)。
- 節の番号（G1〜G5、U1〜U6）は、ほかの 2 つの文書から参照している。

## 1. 読み方

- **事実**: 出典のページに書かれていること。「検索の要約」と書いた物は、検索結果の要約だけで本文を確かめていない。
- **推測**: 調査した側・設計した側の解釈。出典はない。
- **未確認**: 調べたが出典を取れなかったこと。
- 出典の種類も区別する。開発者の談話・公式の指針は強く、個人のブログ・レビュー・コミュニティの要約は弱い。
- v0.2 の改訂では追加の Web 調査はしていない。この文書は 2 つの調査の整理である。

## 2. ゲーム性

### G1. 潜水＋経営（DAVE THE DIVER）

事実

| 内容 | 種類 | 出典 |
|---|---|---|
| 昼の潜水と夜の店を分けたら大きく良くなった。同時だとどちらにも集中できなかった。核のループの反復は避けられず、VIP などの副次の活動で単調さを抑えた。VIP の来店で、新しい操作が既存のループへ足される | 開発者の談話 | https://www.gamedeveloper.com/design/dave-the-diver |
| 夜の営業は、メニュー・研究・SNS・人の割り当てを毎晩やるので雑用に感じた。人が自走した後も注ぐ操作が残る。料理の演出は繰り返すと飛ばすようになった | 批評 | https://epiloguegaming.com/the-shallow-depths-of-dave-the-diver/ |
| 潜水は最初 15 分ほどだったが、酸素と深さの強化で 1 時間の規模へ膨らみ、締まったループが失われた。序盤 4 時間は熱中し、その後冷めた | 批評 | 同上 |
| ミニゲームが多く出来がそろわない、経営は人を雇うと深みが尽きる、反復的、という声。多様さを長所とする声も多い | 検索の要約（本文は未確認） | https://www.metacritic.com/game/pc/dave-the-diver/user-reviews 、 https://www.escapistmagazine.com/ |
| 日本語: 経営は「割り切りが要る」が評価は高め。中盤からの潜水の単調さ、釣りの退屈さ、第 3 章の停滞を挙げる個人のレビューがある | 検索の要約 | https://www.famitsu.com/game/title/51508/reviews |

推測と反映

- 潜水を 1〜4 分に固定し、強化は「長く潜れる」ではなく「同じ時間で届く範囲と質」へ → GAME_DESIGN_PLAN.md §2.4。「中央値が 4 分を超えたら失敗」という線は本作の仮説。
- 営業の準備は「前回と同じ」を既定に → §5.2。
- 演出は 2 回目から短く、いつでも飛ばせる → §5.2、UX_PROPOSALS.md §3.7。
- 新しい操作は既存のループへ足す形で。独立したミニゲームを増やさない → §4.2 の条件。
- 小画面では営業を「結果のカード＋任意の関わり」にする案 → v0.2 ではさらに進めて、営業中の操作を置かないことにした。昼と夜を分けて良くなったという開発者の談話とは、「同時にやらせない」という点で矛盾しない（営業は自動で、注意を取らない）。ただし店が物足りなくなる恐れは未解決（§13）。

### G2. 放置・自動の戦闘

事実

| 内容 | 種類 | 出典 |
|---|---|---|
| 能動は放置より多く稼ぐが、放置の損は小さく。離れている間の分は上限つきでためる。上限が戻る間隔を時計ごとに変える（例: 20 分・5 時間・2 日） | 設計者の経験則 | https://ericguan.substack.com/p/idle-game-design-principles |
| 放置を能動より少し劣る程度に保つ手段: 放置だけのボーナス、クリックの待ち時間（連打できない）、進みを失わない | 開発者の記録 | https://fourda.itch.io/four-divine-abidings-full/devlog/981439/active-or-idle |
| Legends of Idleon: 技能は放置の方が効率が良いことがあり、戦闘や一部の敵は能動だけ。得意な分野を分けている。離れている間は遅いという不満もある | コミュニティの要約（公式ではない） | https://steamcommunity.com/app/1476970/discussions/0/599645722517736977/ |
| Soda Dungeon 2: 自動の戦闘と細かな指示で浅くも深くも遊べるのは好評。15 分以上入力がないのは放置に寄りすぎという声、アプリを閉じると進まない不満、広告の不満 | ストアとレビューの要約 | https://store.steampowered.com/app/946050/Soda_Dungeon_2/ 、 https://mobilesyrup.com/2020/07/05/soda-dunegon-2-review/ |

推測

- 離れている間の報酬の満足は、量よりも「何が起きたかが読める」ことと「次に何をするかの判断が増える」ことから来る（出典なし）。
- 「放置が最適になる問題」を扱った具体的な事例は、上の物のほかには見つからなかった（未確認）。

反映

- 放置と手動で得る物の種類を分ける → §5.3（ドローン＝量・定番・部品、手動＝新種・品質・星もの・ビーコン）。
- 蓄積の上限は「戻る目安」として見せる。満杯で止まり、それまでの分は失わない → §5.3。
- 短・中・長の 3 便 → §5.3。
- 帰還結果は要約 3 行＋目玉 1 つ＋次の手 → §5.6、UX_PROPOSALS.md §3.7。
- 計算は決定論、ネット不要、時刻の逆行は経過 0 → §5.3、§10。
- 能動の優位は倍率ではなく、選べる行き先・初めての発見・品質の天井で作る。連打に報いない → §5.3。

### G3. 釣り

事実

| 内容 | 種類 | 出典 |
|---|---|---|
| Stardew Valley の作者は「序盤は難しすぎた」と認めつつ、「多くの人が嫌うが自分は楽しいと思う」と擁護 | 報道（作者の発言） | https://www.pcgamer.com/games/life-sim/a-lot-of-people-hate-it-but-i-think-its-fun-eric-barone-backs-stardew-valleys-fishing-minigame-but-does-admit-that-it-starts-too-hard |
| 「釣りを飛ばす」mod が約 250 万回落とされた | 報道 | https://www.videogamer.com/news/stardew-valleys-creator-admits-the-games-minigame-is-too-hard |
| 帯の小ささと魚の動きで序盤に詰まる投稿が多い | 報道 | https://gamerant.com/stardew-valley-frustrating-fishing-video/ |
| Dredge の柱は「釣りは苛立たしくあってはならない」。魚は自動で釣れ、入力はリスクと報酬を足すだけ。罰を軽くする設定がある | 開発者の談話 | https://www.gamedeveloper.com/design/trawling-in-the-deep-how-black-salt-games-made-spooky-fishing-rpg-i-dredge-i- |
| Dredge は「落ち着くが不穏」「連打ではなくタイミング」と評価。「10 分も 10 時間も同じ」という単調さの指摘も | レビュー | https://press-start.com.au/reviews/ps5-reviews/2023/03/24/dredge-review-a-trophy-catch/ 、 https://www.nme.com/reviews/dredge-review-3418763 |

未確認: つりライフの不満点（一次の資料なし）。

推測と反映

- 失敗しても逃げるだけで罰なし。精密な操作は上積みに限る → §5.4。
- 序盤の動きは 1 種類、新しい動きは 1 魚種ずつ → §5.4。
- 支援はいつでも選べる（mod の数を需要の根拠とする）→ §5.4、UX_PROPOSALS.md §3.3。
- 単調さへの手当ては、動作の種類ではなく場所・潮で「何が来るか」を変える → §5.4。
- 円形の時計では、アタリを触覚・音・光の 3 重で出すと画面を見続けなくてよい（推測）→ UX_PROPOSALS.md §3.3。

### G4. 「シンプルだが奥深い」1 入力の設計

事実

| 内容 | 種類 | 出典 |
|---|---|---|
| Downwell: 操作は左右と 1 ボタン。撃つことが減速・攻撃・回避・道を開くことを兼ねる。弾の制限、連続のリスクと見返り、ランごとの生成、ランの後の解放 | 分析記事 | https://www.gamedeveloper.com/design/downwell-design-analysis 、 https://gamedeveloper.com/design/elegance-not-simplicity-devs-weigh-in-on-i-downwell-s-i-irresistible-charm |
| Vampire Survivors: 最初の 1 分を移動と生存だけに削り、理解の前に成功を作る。深さは操作ではなく組合せから | 記事 | https://store.epicgames.com/news/vampire-survivors-built-genre-autoshooter-bullet-heaven 、 https://birdor-blog.pages.dev/vampire-survivors-low-friction-success-case-study/ （個人のブログ） |
| Dome Keeper: 採掘はできる限り単純に作り、複雑さは仕組みの相互作用から。波までの時間の制限が、向き・資源・積載の小さな判断を何百も生む。静かな採掘と緊張する防衛の対比 | 開発者の談話 | https://www.gamedeveloper.com/business/how-dome-keeper-focuses-on-systems-that-feed-into-one-another |

未確認: Tiny Wings、Alto、Luck be a Landlord（出典を取れず）。

推測と反映

- 操作は「泳ぐ・包む」だけにし、各操作に複数の意味を持たせる → §2.2。v0.2 では、泡が空気を使うことで「捕獲＝空気の支出」とした（Downwell の「1 つの入力が複数を兼ねる」の抽象的な学び。仕組みそのものは別物）。
- 初回の 1 分は泳ぐ→獲る→帰る→売るだけ → §4.4。
- 深さは空気・積載・深さ（帰り道）の相互作用から → §2。
- ランの終わりに必ず何かが残る → §2.5。
- 小画面では見える範囲を狭くし、1 画面 1 判断にする（推測）。

### G5. 潜って持ち帰る押し引き

事実

| 内容 | 種類 | 出典 |
|---|---|---|
| Dredge: 出る→獲る→売る→強化→出る→夜に捕まる。燃料は「補給のボタンに意味がない」としてやめ、時間（動くと昼夜が進む）を唯一の資源にした。リスクを主要な操作に結び付ける。積み荷は文字の一覧では遊びにならないので、船に魚を詰めるパズルにした。解いた能力はどの海域でも役立つようにして再訪を促す | 開発者の談話 | https://www.gamedeveloper.com/design/trawling-in-the-deep-how-black-salt-games-made-spooky-fishing-rpg-i-dredge-i- |
| 同上の分析 | 検索の要約 | https://pausemenu.substack.com/p/dredge-and-the-art-of-controlled |
| Dome Keeper: 採掘の時間と防衛への帰還が競い、欲張りを罰する。一方、2 つの種類の遊びで注意が分かれる、強化が似た形に偏る、2 周目から読めてしまう、との指摘 | 記事・レビュー（一部は要約） | https://www.techradar.com/features/dome-keepers-pacific-rim-style-monsters-test-your-self-restraint 、 https://shacknews.com/article/132448/dome-keeper-review |
| Dredge への批判: 昼夜の進みが速すぎる、操作のミスで暗闇に入ってしまう | レビューの要約（Shacknews、GameSpot。個別の URL は未取得） | — |

推測と反映

- 空気を残量だけでなく「帰りに要る分」として常に見せる → §2.1、UX_PROPOSALS.md §3.2。
- 積み荷を形合わせのパズルにするかは、小画面の指の精度しだい。まずは枠の数だけにする（推測。効果は大きいが負荷も高い）→ §5.1、§7.2。
- 救助の罰は軽く。怖さは演出で → §2.3。
- 装備はどの海域でも役立つようにする → §2.4。
- 空気の減りは序盤は遅めにし、1 回のミスで危機にしない → §5.1。

## 3. UI/UX

### U1. 円形の時計の指針

事実

| 内容 | 種類 | 出典 |
|---|---|---|
| 重要な用事を 1〜2 個に絞る。数秒で終わらせ、腕の疲れを避ける。複雑な物・長い物は電話の側へ | 公式の指針 | https://developer.android.com/design/ui/wear/guides/foundations/design-principles |
| 最小の丸い画面（192dp）から設計する。225dp が小と大の境。余白は絶対値でなく割合で決める | 公式の指針 | https://developer.android.com/design/ui/wear/guides/foundations/screen-sizes |
| タッチの的は 48×48dp を推奨、小さい画面で 40×40dp まで。見た目より当たりを広げてよい | 公式の指針（一部は検索の要約） | 同上、 https://developer.android.com/training/wearables/design/screen-shapes |
| 余白は矩形 2.5%、丸 5.2% | 二次の情報（Google の公式では未確認） | https://www.sap.com/design-system/fiori-design-android/sap-fiori-for-wear-os/foundation/wear-os-layout |

未確認: Apple の時計向けの指針（ページが動的で本文を取れなかった）。一瞥で分かること、約 44pt 以上の的、短い文、という一般論は出典で確かめていない。

推測と反映

- 半径 233px から 16px の余白（約 6.9%）は 5.2% を上回り妥当。円の中の検査を機械的に → UX_PROPOSALS.md §2.7、GAME_DESIGN_PLAN.md §10.1。
- 64px は 466px の約 14% で、48dp/192dp の 25% より小さい。主要な操作は 72〜80px を検討 → UX_PROPOSALS.md §2.6。
- 復帰→結果のカード→数秒で閉じる → §3.8。

### U2. 時計の上のゲーム

事実

| 内容 | 種類 | 出典 |
|---|---|---|
| 時計は動きの速い遊びに向かない。軽いパズルや、育成・時間の要素のある遊びが向く。指が画面を隠す問題は電話より深刻 | 意見の記事 | https://techcrunch.com/2014/07/06/how-real-will-wearable-games-be/ |
| 上位に挙がるのは、通知と短い選択肢の文字の冒険など、短時間・少ない操作の物 | 紹介の記事 | https://www.imore.com/best-games-apple-watch |
| 指 1 本が画面の半分以上を隠すことがある。本体の外（バンド・縁）からの入力が精度を上げた | 研究 | https://discovery.ucl.ac.uk/id/eprint/1555566/1/WRISTBAND.IO%20Expanding%20Input%20and%20Output%20Spaces%20of%20a%20Smartwatch.pdf |

未確認: コミュニティでの不評の実例、時計のゲームの評価の実データ。

推測と反映

- 短い遊び＋放置の遠征＋知らせのカードという構成は「向く」側。動きのある潜水が最も危うい → StopWatch の既定を自動の泡に（UX_PROPOSALS.md §3.2）、未解決として GAME_DESIGN_PLAN.md §13。
- 10〜30 秒で 1 区切りになる設計 → GAME_DESIGN_PLAN.md §4.3。

### U3. 小画面・指 1 本の操作

事実

| 内容 | 種類 | 出典 |
|---|---|---|
| タッチの的の最小はおよそ 1cm 四方 | 調査機関の記事 | https://www.nngroup.com/articles/touch-target-size/ |
| 親指では 1cm でも誤りが多い | 研究 | https://www.microsoft.com/en-us/research/wp-content/uploads/2008/01/p1399-karlson.pdf |
| 隠れた所を吹き出しで見せる方法（ずらしたカーソル）が、遮りへの古典的な手当て | 研究 | https://research.google.com/pubs/archive/37154.pdf |
| フィッツの法則はそのままではタッチに合わず、指のあいまいさの項が要る | 解説 | https://faculty.washington.edu/ajko/books/user-interface-software-and-technology/pointing |
| 仮想のスティックは触った感じがなく指が外れやすい。触れた位置に出す方式が緩める。タップ・ドラッグでの移動は自然だが、対象が小さい・多いと失敗する | 開発者の談話、フォーラム | https://www.pocketgamer.biz/best-of-british-grey-alien-games-talks-the-pros-and-cons-of-touchscreen-controls/ 、 https://discussions.unity.com/t/opinions-wanted-why-are-joystick-controls-so-terrible-on-mobile/640042 |
| 画面上の仮想の操作を減らし、ゲームの中の動作へ割り当てる | 公式の指針 | https://developer.apple.com/design/human-interface-guidelines/game-controls.md |

未確認: 自動の狙い、対象への吸い付き、先行入力、コヨーテタイムの原典。以下の値は一般的な実装の知識による推測。

推測と反映

- 仮想のスティックは採らない。タップで移動、魚のタップで寄って包む → UX_PROPOSALS.md §2.1。
- 魚の当たりは見た目の 1.5〜2 倍、近い対象へ吸い付く → §2.2。
- 見る対象を指の真下に置かない。離した瞬間に輪を出す。ためるときは照準をずらす → §2.4。
- 先行入力 0.15〜0.25 秒 → §2.3。
- CoreS3 は 1mm が約 8px。44px は約 5.5mm で 1cm より小さい。主要なボタンは 64px 以上 → §2.6。
- StopWatch の物理ボタンを浮上に使う案 → §2.1（未決）。

### U4. ジュース（揺れ・止め・振動）

事実

| 内容 | 種類 | 出典 |
|---|---|---|
| ジュースは入力への視覚・聴覚・触覚の反応の全般。良い遊びの代わりにはならない。核になる動作を強める | 記事 | https://gamedeveloper.com/design/squeezing-more-juice-out-of-your-game-design- |
| 止めは軽い当たり 2〜3 コマ、重い当たり 8〜12 コマ、20 コマ超は不具合に見える。対象だけを止めると引っ掛かりに見える | 個人のブログ | https://gamejuice.pages.dev/articles/hit-stop-frame-trick |
| 揺れは強さの値を二乗して軽重を分け、すぐ弱める。止めてから揺らす 2 拍が気持ちよい | 個人のブログ | https://molbv.github.io/blog/2025-06-24-juice-polish.html 、 https://dev.to/saltmire/godot-4-screen-shake-and-hit-stop-in-one-script-11eh |
| 振動は短くはっきりした合図に向き、複雑な情報には向かない。音・映像と併せる。多すぎると不快で電池を使うので切れるように。短い基本の振動は約 20ms 未満。動作と因果で結び付ける | 公式の資料 | https://developers.facebook.com/documentation/games/build/haptic-feedback 、 https://developers.meta.com/horizon/design/haptics-best-practices/ 、 https://source.android.com/docs/core/interaction/haptics/haptics-constants-primitives 、 https://developer-mdn.apple.com/design/human-interface-guidelines/patterns/playing-haptics |

未確認: Vlambeer の講演の全文。低い性能の機械で揺れ・粒を効かせる具体的な方法（推測で補った）。

推測と反映

- CoreS3（振動なし）は、揺れ 2〜4px・0.1〜0.15 秒、白い 1 コマ、泡の粒（最大 8〜16、使い回し）、短い音で代える。揺れは世界の層だけ → UX_PROPOSALS.md §5。
- StopWatch の振動は意味ごとに 3〜4 種類 → §5。
- 止めはゲームの時間を止めるだけで描画の負荷は増えない。効果は小さな矩形の更新で → §5。
- 強さは設定で 3 段 → §9。

### U5. 色覚・見やすさ・AMOLED・世界の中の表示

事実

| 内容 | 種類 | 出典 |
|---|---|---|
| 常時表示は黒 85% 以上、白の塗りつぶしを避ける、塗りより輪郭、要素を定期的にずらす | 公式の指針 | https://developer.android.com/training/wearables/always-on |
| 残像と焼き付きは別 | 報道 | https://9to5google.com/2022/10/20/pixel-watch-screen-burn-in/ |
| 色だけに頼らず形・文字・音を併せる。コントラストを確保する | 公式の指針 | https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/102 、 https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/103 、 https://gameaccessibilityguidelines.com/?p=3273 |
| 赤は暗く見える人がいる。橙と青の対比は多くの型で効く。色覚モードは出来が難しく評判が悪くなりがちで、色を自由に選びたい要望が多い | 同上の指針の記述 | 同上 |
| ドット絵は単色の影で見分けられなければ、色を足しても直らない。実寸で明暗の背景に置いて確かめる。色数を絞る | 個人の解説 | https://photonstorm.com/art/tutorials-art/16x16-pixel-art-tutorial |
| Dead Space は体力を背中に、弾を武器に出す。普段は背景になじみ、被害で点滅する。ただし読み取りやすさが第一で、すべてを世界の中に入れるのは設計を狭める | 記事・個人の分析 | https://www.pcgamer.com/ea-was-a-bit-freaked-out-the-making-of-dead-space 、 https://www.giantbomb.com/profile/gamer_152/blog/markers-ii-where-are-all-the-dead-space-uis/249557/ 、 https://www.wayline.io/blog/diegetic-interfaces-game-design |

未確認: 水中の酸素の表示の先例の詳しい UI。

推測と反映

- 固定の表示を暗く細く、止まった画面は減光と数 px のずらし → UX_PROPOSALS.md §6。
- 空気は背中のタンクと泡、数字は警告のときだけ → §4、§3.2。
- いつも出すのは空気だけ。荷と深さは変わったときに数秒 → §4。
- 魚は影で種が分かること。大きさの目安は CoreS3 で 24〜32px、StopWatch で 32〜48px（実寸で確かめる）→ GAME_DESIGN_PLAN.md §9。
- 海域は明るさでも分ける → §9。
- 色覚モードではなく警告の色を選べる設定に → UX_PROPOSALS.md §7。

### U6. 説明なしで覚えさせる

事実

| 内容 | 種類 | 出典 |
|---|---|---|
| スーパーマリオブラザーズの 1-1: 最初の敵を避けにくい位置に置いて跳ぶことを自然に学ばせ、安全な所で試せる。文字を使わず、見せて教える | 事典・分析 | https://en.wikipedia.org/wiki/World_1-1 、 https://kottke.org/24/08/0045144-on-the-genius-design-of 、 https://medium.com/swlh/the-perfect-game-tutorial-analyzing-super-marios-level-design-92f08c28bdf7 |

未確認: Celeste、携帯のゲームの初回体験の個別の事例。

推測と反映

- 最初の潜水は安全な浅瀬・敵なし・魚が 1 匹寄ってくる所から → GAME_DESIGN_PLAN.md §4.4、UX_PROPOSALS.md §8。
- 空気は泡で見せ、帰りの分に近づいて初めて浮上が光る（因果で学ぶ）→ 同上。
- 最初の失敗を罰さない → §2.3、§4.4。
- 初回の完了の割合を測る → §6 の H5。

## 4. 取得できなかったもの・弱い所

| 対象 | 状況 |
|---|---|
| Reddit の本文、Steam の個別の討論の引用、5ch のまとめ | 取得できず。コミュニティの声は、報道・レビュー・フォーラムの要約に頼っている |
| 日本語の「だるい」系の評価 | 確度の高い出典なし（個人のレビューの要約だけ） |
| Subnautica、Luck be a Landlord、Cast n Chill、Tiny Wings、Alto、Melvor Idle、つりライフの不満点 | 有用な出典なし。本書では扱わず、推測でも補っていない |
| Apple の時計向けの指針 | 本文を取れず |
| 時計のゲームの不評の実例（r/WearOS など） | 取得できず |
| 吸い付き・先行入力・コヨーテタイムの原典 | 取得できず。値は一般的な実装の知識 |
| Vlambeer の講演の全文、Dead Space の公式の資料、GDC の原典 | 二次の記事だけ |
| 「潜水＋寿司」「泡で包む」などの仕組みが他の作品と重なっていないか | 調べていない。独自性は設計上の意図であり、重なりがないことは確かめていない |
| StopWatch の実機の仕様（物理ボタンの数、振動の制御、部分更新の速さ） | 公式のページの記述だけ。実機は未検証 |

次に調べる価値が高い順（推測）: ①時計・小型の機械でのタップ移動の遊びの実例と不評の理由 ②「泡で包む」に近い捕獲の仕組みの先例と重なり ③放置の遠征の結果の見せ方の実例。

## 5. 参考作品の整理（v0.1 から移した表）

公開の情報と公開の画面写真に基づく。面白さの因果は設計上の仮説。「寿司屋の経営」「釣り」「放置のダンジョン」は依頼に作品名がなかったので代表例を選んだ。「深世界」はカプコンの『深世海 Into the Depths』と解釈した。**どの作品も抽象的な学びとしてだけ扱い、固有のキャラクター・絵・文章・名前・UI は真似しない。**

| 参考 | 主な機能（事実） | 面白さの構造（推測） | 絵と演出（観察） | 本作での抽象的な学び |
|---|---|---|---|---|
| 海鮮!!すし街道 | レーン、職人、ネタの組合せ、施設、客の満足、コンテスト | 配置と育成が売上に見える。組合せの発見 | 見下ろしの小さな人物、彩度の高い料理 | 3 皿の組み方が客に効く。店の景色が育つ |
| DAVE THE DIVER | 昼の潜水と捕獲、酸素と持ち帰り、夜の寿司店、装備 | 探索がすぐ商売になる循環。危険と利益 | 2D の人物と 3D の背景、明るい浅瀬と暗い深部 | 循環の強さ。準備の雑用化と潜水の肥大化は避ける（G1） |
| 深世海 Into the Depths | 海底の探索、酸素、水圧、資源、遺物 | 未知への好奇心、限られた資源の判断、環境で語る | 層のある岩、暗い海、局所の光、光る生き物 | 暗さと光で語る。文章を増やさない |
| Soda Dungeon 2 | 隊の編成、自動の戦闘、街の拡張 | 準備と結果を分ける。自己ベスト | 横からの隊列、輪郭のはっきりした敵 | 準備→結果→次の手。閉じても進む（G2） |
| つりライフ | 釣り、タイミング、図鑑、島 | 予想→アタリ→成功→初めての発見 | 明るい見下ろしのドット、大きなボタン | 気軽さ、図鑑 |
| Stardew Valley（釣り） | 魚の動きの差、帯、道具、場所と季節 | 魚ごとの動きを覚える技能 | 縦の帯、はっきりした魚影 | 難しさの入口を低く。支援を常に（G3） |
| Dredge | 釣り、積み荷、昼夜、強化 | 見えるリスク。苛立たせない釣り | — | 帰りの分を見せる。失敗に罰なし（G3、G5） |
| Dome Keeper | 採掘と防衛、積載 | 単純な操作と資源の相互作用 | — | 空気・積載・深さ（G4、G5） |
| Downwell | 1 ボタンが複数を兼ねる | 多目的の入力、弾の制限 | — | 泡＝捕獲＝空気（G4） |

作品の公式・ストアのページ（参照 2026-12-08。v0.1 の調査）

- https://kairosoft.net/game/appli/osushi.html
- https://store.steampowered.com/app/1868140/DAVE_THE_DIVER/ 、 https://pressmintrocket.oopy.io/dave_the_diver
- https://www.nintendo.com/jp/topics/article/729f0822-250e-43ff-b285-10cc7daff78e 、 https://prtimes.jp/main/html/rd/p/000001030.000013450.html
- https://store.steampowered.com/app/946050/Soda_Dungeon_2 、 https://armorgamesstudios.com/games/soda-dungeon-2
- https://play.google.com/store/apps/details?id=jp.globalgear.turi 、 https://www.4gamer.net/games/614/G061485/20220121041/ 、 https://gamewith.jp/gamedb/7443
- https://stardewvalleywiki.com/Fishing 、 https://stardewvalleywiki.com/Fish （攻略の情報は二次の資料）
- 機種: https://docs.m5stack.com/en/core/CoreS3 、 https://docs.m5stack.com/en/core/StopWatch

## 6. 示唆と反映先の対応

| 示唆 | 節 | 反映先 |
|---|---|---|
| 潜水の時間を膨らませない強化 | G1 | GAME_DESIGN_PLAN.md §2.4 |
| 営業の準備は「前回と同じ」 | G1 | §5.2、UX §3.4 |
| 演出は 2 回目から短く | G1 | §5.2、UX §3.7 |
| 放置と手動で得る物の種類を分ける | G2 | §1.1 の 5、§5.3 |
| 遠征は短・中・長、上限は目安 | G2 | §5.3、UX §3.5 |
| 帰還結果は要約 3 行＋目玉 1 つ | G2 | §5.6、UX §3.7 |
| 釣りは失敗に罰なし・支援は常時・序盤の動きは 1 種 | G3 | §5.4、UX §3.3 |
| 1 つの操作に複数の意味 | G4 | §2.2 |
| 初回 1 分の流れ | G4、U6 | §4.4、UX §8 |
| ランの後に必ず残る進み | G4 | §2.5 |
| 帰りの分を見せる | G5 | §2.1、UX §3.2 |
| 主要な的は StopWatch 72〜80px、CoreS3 64px | U1、U3 | UX §2.6 |
| 仮想のスティックは採らない、吸い付き | U3 | UX §2.1、§2.2 |
| 世界の中の表示＋警告のときだけ数字 | U5 | UX §4 |
| 振動は少数の意味に、CoreS3 は揺れ・光・音 | U4 | UX §5 |
| AMOLED の固定の表示を暗く細く | U5 | UX §6 |
| 色だけに頼らない、影で見分ける | U5 | UX §7、§9 |
| 文字なしの初回 | U6 | UX §8 |
