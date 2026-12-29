---
type: Screen
title: "Second display"
description: "Use the companion display to explain the current selection on the primary screen, to hold the chip window itself where the player asks for it, and to edit the folder by touch."
tags: [design, pet, ui]
group: Screens
symbols: ["second_draw", "second_folder_draw", "second_battle_draw", "second_frame", "second_row", "second_slot", "second_stripes", "second_wrapped", "second_chip_card", "second_library_card", "second_program_shape", "second_color_swatch", "second_status_draw", "second_library_draw", "second_forms_draw", "second_frame_body", "second_frame_rest", "second_large", "second_folder_places", "second_folder_touch_update", "second_chip_card_large", "second_library_card_large", "second_face_card_large", "second_program_shape_large", "second_battle_side", "second_chips_draw"]
stories: ["lower", "carry", "custom", "chips", "chips-large", "custom-large", "lower-large", "carry-large", "folder"]
roles: ["LOOK_LABEL_GOLD", "LOOK_SPENT", "LOOK_SLOT_EDGE", "LOOK_EXIT", "LOOK_TEXT"]
ja_rules: {"Usage": "現在の選択を補う情報をサブ画面に置きます。フォルダでは各枠にコードを添え、下に集計を置きます。フォルダの編集中は30枚の下にパックを1ページずつ並べ、指でチップを選んで運べます。設定のChip selectを2nd screenにすると、エグゼ6が描くチップ選択のウィンドウがサブ画面に移り、その横にはウィンドウに出ない情報だけを置きます。", "Avoid": "次のチップを予告すると隠れた情報が分かります。既に確認できる情報に限ります。ボタンでできないことを指だけの操作にしません。", "Accessibility": "サブ画面の原寸で2列のコードを読みます。画面を片方ずつ見てもメインの選択が理解できるか確認します。チップ選択のウィンドウは親指で一つずつタップし、同じチップをボタンだけでも選べるか確かめます。フォルダは運ぶ操作を使わず、タップだけでも編集します。選んだチップは白い枠だけでなく、枠から浮いた位置でも分かります。", "Behaviour": "見られる情報だけを示し、次のドローや隠れた敵の行動は伏せます。共通のラベル色と使用済みの色を使います。サブ画面には専用の描画面があります。チップが変わっても各ブロックの高さは同じで、下の項目は動きません。チップ選択のウィンドウに触れるとエグゼ6のカーソルが動き、指を離すと決まります。フォルダの編集でタップしたチップは枠から浮き、次にタップしたチップと入れ替わります。運んでいるチップは指より上に大きく描き、置く場所をカーソルの金色で囲みます。どちらもエグゼ6のカーソルが本来のボタン操作で行うので、枚数の制限やメッセージも元のままです。ボタン操作もそのまま使えます。", "Review": "メインの選択とサブ画面全体を並べ、カード、枠、数値の位置を確認します。メインの表示密度を変えてもサブ画面を保ちます。3DS、AYN Thor、Retroid Pocket Duoの320×240、413×360、426×320で見ます。チップをフォルダの上端と左右の端へ運び、置く場所が隠れないか確認します。"}
site: {"story": "lower", "size": [320, 240], "label": ["Folder · second display", "フォルダ・サブ画面"], "also": {"carry": ["Folder · chip carried by touch", "フォルダ・チップを運ぶ"], "custom": ["Battle · second display", "バトル・サブ画面"], "chips": ["Battle · chip window below", "バトル・下のチップ選択"]}, "pairs": {"second-library": ["Library · both screens", "ライブラリ・両画面"], "second-status": ["Status · both screens", "ステータス・両画面"], "second-navicust": ["NaviCust · both screens", "ナビカス・両画面"], "second-mail": ["Mail · both screens", "メール・両画面"], "second-shop": ["Shop · both screens", "ショップ・両画面"], "second-town": ["Home · both screens", "自宅・両画面"]}}
ja: ["サブ画面", "メイン画面で選んでいるものをもう一つの画面で説明します。希望すれば、チップ選択のウィンドウそのものを置けます。フォルダはタッチで編集できます。", "PETの枠に場所と所持情報を載せます。中身はメイン画面に合わせて変わり、選択中のものは両方の画面で同じ見せ方をします。3DSの下画面より広いときは、まず絵と数字を大きくし、空いた場所に小さい画面では省いた情報を、役に立つ順に上から置きます。"]
generated: { by: claude-code/claude-opus-5-6, at: 2026-12-27T22:18:57Z }
sources:
  - resource: docs/engine/ui.md
  - resource: src/gfx/pet_look.h
  - resource: src/second/second.c
  - resource: src/second/second_folder.c
  - resource: src/second/second_battle.c
  - resource: src/second/second_frame.c
  - resource: src/second/second_card.c
  - resource: src/second/second_pet.c
  - resource: src/second/second_chips.c
  - resource: src/emu/custom_touch.c
  - resource: src/second/second_folder_touch.c
  - resource: src/emu/folder_touch.c
  - resource: docs/research/sources.md
---

# Second display

Use the companion display to explain the current selection on the primary screen, to hold the chip window itself where the player asks for it, and to edit the folder by touch.

## Usage

Move supporting facts about the current selection to the companion display. The Folder view keeps chip codes with their slots and totals below. While a folder is edited its thirty chips stand over the pack, a page of it at a time, for a finger to take and carry. With Options' Chip select at 2nd screen the chip window itself stands here, as BN6 draws it, and the companion has what the window does not say.

## Structure

The PET frame holds place and resources. The body follows the player’s screen. Keep the selected object in the same visual language as the primary display. Where a display holds more than the 3DS’s lower screen does, enlarge the picture and the numbers first. Then fill the room with what the smaller layout leaves out, the most useful highest.

## Avoid

A prediction of the next chip would reveal hidden game state. Limit the companion to information the player can already inspect. Give the finger nothing the buttons cannot do.

## Behaviour

Show what the player can already inspect. Never reveal the next draw or a hidden enemy action. Use the shared label ink and the spent colour for a used chip. The lower display has its own surface. A block keeps its height from one chip to the next, so nothing under it moves with the cursor. A finger on the chip window walks BN6’s own cursor and takes as it lets go. In the folder editor a tapped chip stands out of its slot, and the next one tapped changes places with it. A chip on the finger is drawn larger and above it, the place it would go to in the cursor’s gold. BN6’s cursor does both by its own keys, so its limits and messages hold. Every button still works.

## Accessibility

Read across the two rows of codes at the second display’s own size. Check that the primary selection remains understandable when looking at one screen at a time. Tap each target of the chip window with a thumb and pick the same chips with the buttons alone. Edit a folder by taps without carrying a chip. The chip picked shows by its raised place as well as by its white frame.

## Review

Inspect the full lower frame alongside the primary selection. Check the card, slot and count positions. A primary-screen density change must leave this display intact. Look at a panel at 320 × 240, 413 × 360 and 426 × 320, the sizes of the 3DS, the AYN Thor and the Retroid Pocket Duo. Carry a chip to the folder’s top row and to both sides and see that the place under it stays in view.

## Related

[Colour by role](palette.md) · [Cards and previews](cards.md) · [PET collections](library-pages.md) · [Setup and settings](settings.md)
