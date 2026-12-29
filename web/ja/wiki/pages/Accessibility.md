---
title: アクセシビリティ
summary: OptionsのAccessibilityページでは、受けるダメージや回復の値段からバトルの速さまで、自分のランの難しさと速さを決められます。色のフィルター、やわらかいフラッシュ、画面のゆれを止める設定もあります。
categories: Setup, Options
sources: docs/GUIDE.md, docs/game/accessibility.md, docs/game/economy/subchips.md, docs/engine/lcd.md, src/core/assist.c, src/core/options_assist_text.c, src/director/assist_run.c
redirects: Assist, Difficulty_options, Colour_filter, Colour-blind_filter
hatnote: ランを始めるときの難しさは[[Threat]]、準備画面の助っ人は[[Unlocks#Helpers|助っ人]]へ。
image: shots/ui-access.png
caption: Accessibilityのページ。OptionsのACCESSのタブ
infobox:
  設定する場所: [[Options]] › Access
  シングルプレイだけ: Damage taken、Damage dealt、HP after battle、After a defeat、Healing prices、Random battles、Battle speed
  どこでも: Colour filter、Filter strength、Flashes、Shaking
  最初の状態: ゲームの本来の設定
  使ったラン: すべてに数えられる
  登場: {{v|0.31.0}}
---
**アクセシビリティ**は[[Options]]の3ページ目で、タブの名前は**ACCESS**です。7つの行で、自分のランの難しさと速さを決められます。残りの行は映像だけを変えます。どの行も最初はゲームの本来の設定で、ランの途中でもいつでも変えられ、次のフレームから効きます。

## 行の一覧

| 行 | 選択肢（最初の状態が先頭） | `settings.ini` |
| --- | --- | --- |
| **Damage taken**（受けるダメージ） | 100%、75%、50%、25%、None | `damage_taken = 100`から`0` |
| **Damage dealt**（与えるダメージ） | 100%、150%、200%、300% | `damage_dealt` |
| **HP after battle**（バトル後のHP） | As it is、Full | `hp_after_battle = kept`または`full` |
| **After a defeat**（負けたあと） | Run ends、Last save | `after_defeat = run_ends`または`last_save` |
| **Healing prices**（回復の値段） | Rising、Flat | `healing_prices = rising`または`flat` |
| **Random battles**（ランダムバトル） | All、Half、None | `random_battles = all`、`half`、`none` |
| **Battle speed**（バトルの速さ） | 100%、90%、80%、70%、60% | `battle_speed` |
| **Colour filter**（色のフィルター） | Off、Protan、Deutan、Tritan | `colour_filter = off`、`protan`、`deutan`、`tritan` |
| **Filter strength**（フィルターの強さ） | 100%、75%、50%、25%。フィルターを使っているときだけ表示 | `colour_filter_strength` |
| **Flashes**（フラッシュ） | Full、Soft | `flashes = full`または`soft` |
| **Shaking**（画面のゆれ） | Full、Off | `shaking = full`または`off` |

**START**（またはSTART:DEFAULTをタップ）は、Yesと答えたあと、このページを最初の状態に戻します。

![行を順に変えていくところ](clips/access-0310.gif)

## ランの中で

**Damage taken**は、攻撃を受けたロックマンが失うHPです。毒や、[[NaviCust|ナビカス]]のバグで減るHPにも効きます。Noneでも攻撃を受ければひるみ、[[Rival|ブルースとの競争]]の「攻撃を受けない」勝負では受けた回数に数えられます。**Damage dealt**は敵が失うHPです。岩などの障害物のHPは変わりません。

**HP after battle**をFullにすると、バトルのたびにロックマンのHPが全回復します。逃げたバトルのあとも同じです。[[Liberation_Missions|リベレートミッション]]では、仲間もそれぞれのバトルのあとに全回復します。

**After a defeat**をLast saveにすると、GAME OVERのあと、最後にセーブされたところからHP満タンでランが続きます。ランは、レイヤーに着いたときと、ガーディアンデータが現れたときに自動でセーブされます（[[Saves#When_a_run_is_saved|ランがセーブされるとき]]）。[[Guardians|ガーディアン]]が覚えたそのバトルの記憶は残ります（[[Deletion|デリート]]）。

![GAME OVERのあと、レイヤーに戻る](clips/last-save-0310.gif)

**Healing prices**をFlatにすると、回復用のサブチップが第1幕の値段のままになります。[[Shops|ネットディーラー]]でも[[Home_shop|アスタランド]]でも同じです。1つの店で買えるのは、これまでどおり1個です。

| サブチップ | Flat | Risingの第6幕 |
| --- | --- | --- |
| Heal25% | 100 | 700 |
| Heal50% | 500 | 1,400 |
| Heal100% | 1,000 | 2,800 |

**Random battles**は、Halfならエグゼ6のランダムバトルを1回おきに、Noneならすべて省き、出口は最初から開いています。ガーディアン、ブルースとの勝負、サーバー、ロックマンが自分から入る戦いや引き受けた戦いは、これまでどおり始まります。

**Battle speed**が遅くするのは、バトルの戦っている時間だけです。60%では、毎秒60フレームの代わりに36フレームで進みます。カスタム画面、リザルト、マップはエグゼ6の速さのままで、音楽のテンポも変わりません。

![同じバトルを100%と60%で](clips/battle-speed-0310.gif)

## 映像

### 色のフィルター

![フィルターなしで見たナビカスの4色](shots/navicust-nofilter-0310.png)
![同じブロックをDeutanで](shots/navicust-deutan-0310.png)

エグゼ6には、色だけで伝えることがいくつかあります。ナビカスのどのブロックがとなり合ってよいか、[[Mystery_Data|ミステリーデータ]]に鍵がかかっているか、などです。フィルターは、見分けにくい色どうしを離します。

| フィルター | 感じにくい色 |
| --- | --- |
| **Protan** | 赤 |
| **Deutan** | 緑 |
| **Tritan** | 青 |

カーソルがこの行にあるあいだ、下の枠にナビカスの6色のブロックと3種類のミステリーデータが、いまの画面の色で並びます。検査を受けたことがなくても、すべてが違って見えるまで変えてみてください。黒、白、灰色は変わりません。**Filter strength**はフィルターの強さです。ゲームが描くものすべてに、[[Second_screen|2画面目]]も含めて、[[Display#The_GBA's_screen|Colour correction]]の上からかかります。

### フラッシュ

エグゼ6では、強いチップやデリートで画面全体が白くなります。プログラムアドバンスのTwinLdrsでは12回続きます。**Soft**にすると、急に明るくなった画面は暗く始まり、1秒ほどかけて明るくなります。1回のフラッシュはかすかな明滅になり、続けて光るときは暗いままです。バトルの始まりの白い画面は少し長くなります。小さなものは、それでも点滅することがあります。光の点滅で体調をくずすおそれのある人にとって安全だとは、ゲームもこのページも言えません。

### 画面のゆれ

**Off**にすると、地震や強い攻撃でも画面はゆれません。[[NetBattles|ネットバトル]]とクルーのバトルではゆれます。ゆれも、ふたりのゲームが照らし合わせる内容の一部だからです。

## オンライン

[[Net_Square|ネットスクエア]]、ネットバトル、今週の[[DeepNet|ディープネット]]では全員が同じ条件で遊ぶので、最初の7行はお休みです。ページでは灰色で表示され、設定はそのまま残り、自分のランに戻るとまた効きます。映像の行はどこでも効きます。

## 記録のあつかい

どの行を使ったランも、[[Unlocks|開くもの]]、記録、エンブレムのすべてに数えられます。まとめのHELPには**Assist**とだけ出て、どの行かは書かれません。[[Anonymous_statistics|匿名の統計]]を送る設定のときも同じです。

## 歴史

- {{v|0.31.0}}：Accessibilityのページ。
