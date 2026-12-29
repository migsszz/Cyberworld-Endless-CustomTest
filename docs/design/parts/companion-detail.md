---
type: Component
title: "Companion detail"
description: "The lower panel expands the item or person already selected on the main screen."
tags: [design, pet, ui]
group: Components
symbols: ["second_chip_card", "second_library_card", "second_program_shape", "second_row", "second_wrapped", "second_chip_card_large", "second_library_card_large", "second_face_card_large", "second_program_shape_large", "second_battle_side"]
roles: ["LOOK_LABEL_GOLD", "LOOK_NAVY", "LOOK_TEXT", "LOOK_SPENT"]
contains: ["chip-code"]
variants:
  custom: [8, 47, 303, 106, ["Battle · selected chip", "バトル・選択中のチップ"]]
  chips: [130, 29, 184, 160, ["Chip window below · its text, picks and state", "下のチップ選択・説明と選んだチップ"]]
  second-library: [56, 310, 304, 168, ["Library · codes and copies", "ライブラリ・コードと所持数"]]
  second-navicust: [56, 310, 304, 102, ["NaviCust · shape and effect", "ナビカス・形と効果"]]
  second-mail: [56, 310, 304, 107, ["Mail · sender and subject", "メール・送信者と件名"]]
  second-status: [56, 310, 304, 107, ["Status · face and run statistics", "ステータス・顔と周回の情報"]]
  second-town: [56, 310, 304, 107, ["Home · next step", "自宅・次の行動"]]
  second-shop: [56, 310, 304, 132, ["Shop · item and owned copies", "ショップ・品物と所持数"]]
  lower: [9, 45, 301, 110, ["Folder · codes and totals", "フォルダ・コードと集計"]]
  carry: [9, 45, 302, 193, ["Folder by touch · the pack below, a chip carried", "フォルダのタッチ編集・下はパック、チップを運ぶ"]]
ja: ["サブ画面の詳細", "メイン画面で選んだ品物や人物の詳細を下の画面に出します。", "チップは横長カード、プログラムは形のマス、送信者と能力値は見出し付きの行で示します。フォルダの編集中は下にパックを並べ、置く場所をカーソルの金色で囲みます。", "次のドローは伏せ、未確認カードの場所も確保し、補足の行を固定します。運んでいるチップを指で隠しません。", "横長のチップカードは高さ100ピクセルです。プログラムは8ピクセルのマスを縦横7個並べ、補足行は18ピクセルずつ送ります。広いサブ画面ではカードが148ピクセル、絵は3倍、プログラムは16ピクセルのマスになります。フォルダの1枚分は、3DSの下画面で20×29、AYN Thorで40×47です。", "名前とコードで上の選択と下のカードを照合します。最終行を読み、フォルダとパックの数を区別できるか確認します。"]
generated: { by: claude-code/claude-opus-5-6, at: 2026-12-29T01:01:53Z }
sources:
  - resource: docs/design/second-screen.md
  - resource: docs/engine/ui.md
  - resource: src/gfx/pet_look.h
  - resource: docs/screenshots/ui-custom.png
  - resource: docs/screenshots/ui-chips.png
  - resource: docs/screenshots/second-library.png
  - resource: docs/screenshots/second-navicust.png
  - resource: docs/screenshots/second-mail.png
  - resource: docs/screenshots/second-status.png
  - resource: docs/screenshots/second-town.png
  - resource: docs/screenshots/second-shop.png
  - resource: docs/screenshots/ui-lower.png
  - resource: docs/screenshots/ui-carry.png
---

# Companion detail

The lower panel expands the item or person already selected on the main screen.

## Specs

A horizontal chip card uses a 100-pixel block. Programs use a 7 × 7 grid of 8-pixel cells. Supporting rows use an 18-pixel step. On a larger display the card’s block is 148 pixels with its picture three times the original’s size, and a program’s cells are 16 pixels. The block keeps its height for every chip. A chip’s place in the folder is 20 × 29 on the 3DS’s lower screen and 40 × 47 on an AYN Thor’s.

## Do

Use a wide card for a chip, a grid for a program and labelled rows for a sender or a character’s stats. While the folder is edited, stand the pack below it and give the place a carried chip would go to the cursor’s gold.

## Don’t

Don’t reveal a future draw or collapse an unknown card’s space. Keep the supporting rows steady. Don’t let the finger cover the chip it carries.

## Accessibility

Match the top selection to the lower card using the name and code. Check the last description line and distinguish counts in the folder from copies in the pack.

## Related

See [Second display](../second-screen.md) for behaviour and review checks. Compare [Chip card](chip-card.md).
