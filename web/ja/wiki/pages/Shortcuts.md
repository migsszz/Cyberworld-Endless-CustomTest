---
title: ショートカット
summary: Shortcutsは、GBAになかったボタンに役割を1つずつ割り当てる画面です。ボタンひとつでフォルダ、サブチップ、ナビカス、Options、データカプセルを開いたり、早送りやBattle tiltを切り替えたりできます。
categories: Setup, Options
sources: docs/GUIDE.md, docs/game/shortcuts.md, docs/engine/stereo.md, src/core/shortcuts.c, src/core/padmap.c, src/core/keymap.c, src/director/shortcut_run.c
redirects: Quick_buttons, Hotkeys
image: shots/shortcuts-0310.png
caption: Shortcutsの画面、コントローラーのタブ
infobox:
  設定する場所: [[Options]] › Game › Shortcuts
  使えるボタン: [[Controls|操作設定]]で使っていないボタンと、空いているキー
  役割: Fast forward、Data Capsule、Folder、SubChip、NaviCust、Options、Battle tilt、またはなし
  最初から空いているボタン: X（PlayStationのパッドは□、任天堂のパッドはY）と、左スティックの押しこみ
  保存先: `pad.ini`、`keys.ini`
  登場: {{v|0.31.0}}
---
**ショートカット**は、ゲームボーイアドバンスの10個のほかにコントローラーにあるボタンの役割です。ボタン1つに役割は1つ。[[PET]]や[[Options]]を開かなくても、ひと押しでフォルダへ行ったり、バトルの途中でフィールドを傾けたりできます。

## ボタンにできること

| 役割 | 使える場所 | すること |
| --- | --- | --- |
| **Fast forward** | [[Fast_forward|早送り]]が動く場面 | 押すとオンとオフ。押しっぱなしのあいだだけ逆にもできる |
| **Data Capsule** | レイヤー、[[Lan's_HP|熱斗のHP]]、町 | [[Data_Capsule|データカプセル]]を開く |
| **Folder** | レイヤー、熱斗のHP、町 | ロックマンの[[Folder|フォルダ]]をエグゼ6の編集画面で開く |
| **SubChip** | 同じ | エグゼ6のサブチップのページを開く |
| **NaviCust** | 同じ | [[NaviCust|ナビカス]]を開く |
| **Options** | 自分のランならどこでも。バトル中も | Optionsを開く。もう一度押すと閉じる |
| **Battle tilt** | 同じ | [[Display#Battle_tilt|Battle tilt]]のオンとオフ。この機能がある機種で |
| **None** | | なし |

PETの3つのページからは、Bか、開いたときと同じボタンでマップに戻ります。開けるのは、StartでPETを開ける場面だけです。会話中、バトル中、PETの中では、エグゼ6のエラー音が鳴るだけで何も起きません。[[Net_Square|ネットスクエア]]のPETは訪問用のものなので、そこではFolder、SubChip、NaviCust、Options、Battle tiltは何もしません。

![ひと押しでフォルダへ、もう一度で元の場所へ](clips/shortcut-folder-0310.gif)

## 画面

コントローラーのタブとキーボードのタブがあり、LとRで切り替えます。1行がボタン1つで、右にその役割が出ます。左右で役割が変わり、その場で保存されます。

- ボタンやキーを押すと、カーソルがその行へ移ります。空いているキーは、最初に押したときに行が増えます。
- 1つの役割に割り当てられるボタンは4つまでです。
- **START**（またはSTART:DEFAULTをタップ）は、Yesと答えたあと、表示中の機器のショートカットを最初の状態に戻します。

GBAの10個に使っているボタンは、ここには並びません。[[Controls#The_controls_screen|操作設定の画面]]で、ショートカットのあるボタンをGBAのボタンに割り当てると、そのことが表示され、ボタンはこの一覧から消えます。操作設定で空いたボタンは、こちらに加わります。背面パドルは、それを伝えるコントローラーなら行が出ます。

## 最初の状態

| 機器 | 早送り | データカプセル | 空き |
| --- | --- | --- | --- |
| コントローラー | 右トリガー、右スティックの押しこみ | Y（PlayStationのパッドは△、任天堂のパッドはX） | X（□、Y）と左スティックの押しこみ |
| キーボード | Tab、Space | I | ほかのキーすべて。1〜5は最初から一覧にある |
| [[New_3DS]] | ZR | Y | X |

New 3DSのボタンは本体のままなので操作設定はありませんが、この画面はあります。

## ファイル

ショートカットは`pad.ini`と`keys.ini`に、GBAのボタンと並んで書かれます。行の名前は`FAST`、`CAPSULE`、`FOLDER`、`SUBCHIP`、`NAVICUST`、`OPTIONS`、`TILT`で、それぞれにボタンを書くか、空にします（[[Controls#The_files|操作のファイル]]）。{{v|0.31.0}}より前のファイルでも、早送りとデータカプセルに割り当てたボタンはそのままです。

## 歴史

- {{v|0.31.0}}：Shortcutsの画面。早送りとデータカプセルが操作設定の画面からこちらへ。

## ギャラリー

![KEYBOARDのタブ。TにFolderを割り当てたところ](shots/shortcuts-keys-0310.png)
![バトル中にBattle tiltを入れて、切る](clips/shortcut-tilt-0310.gif)
