---
type: Component
title: "Live preview"
description: "A live preview demonstrates the effect of the selection while the controls stay available."
tags: [design, pet, ui]
group: Components
symbols: ["options_scene_draw", "options_colours_draw", "looks_screen_draw"]
roles: ["LOOK_SLOT", "LOOK_GREEN_HI", "LOOK_PAGE"]
contains: []
variants:
  display: [7, 92, 110, 61, ["Display · scene beside the effect", "画面・効果の横の見本"]]
  filter: [7, 92, 54, 61, ["Colour filter · the colours it moves", "カラーフィルター・変わる色"]]
  looks: [6, 17, 51, 99, ["Colours · face and body", "カラー・顔と全身"]]
  den: [13, 40, 61, 54, ["Den · resident beside facts", "庭・情報の横のウイルス"]]
ja: ["ライブプレビュー", "操作できる状態を保ったまま選択の効果を見せます。", "画面設定は説明欄に見本を入れます。カラーフィルターは場面ではなく、色だけで区別するものを並べます。カラーは顔と全身を独立した列に置き、色見本を残します。", "動く見本を操作対象に見せません。ラボのパネル配置には専用の操作状態が必要です。", "画面設定は説明の隣の枠に見本を置きます。カラーフィルターは半分の幅の枠に、エグゼ6のブロックと結晶を静止したまま置きます。カラーは動く全身と顔に1列使います。操作欄に選択を残します。", "明るい瞬間と暗い瞬間で止め、アニメの終了を待たずに選択した値とカーソルを確認します。"]
generated: { by: claude-code/claude-opus-5-6, at: 2026-12-29T18:37:13Z }
sources:
  - resource: docs/design/settings.md
  - resource: docs/engine/ui.md
  - resource: src/gfx/pet_look.h
  - resource: docs/screenshots/ui-display.png
  - resource: docs/screenshots/ui-filter.png
  - resource: docs/screenshots/ui-looks.png
  - resource: docs/screenshots/ui-den.png
---

# Live preview

A live preview demonstrates the effect of the selection while the controls stay available.

## Specs

Display puts a scene inside a slot beside the note. Colour filter puts BN6’s own blocks and crystals there, still, in a slot half as wide, since its note needs the room. Colours gives the moving body and portrait a column. The controls retain the active selection.

## Do

Use a slot inside the note for Display. For Colour filter show the few things the setting is about instead of a scene that may lack them. In Colours, give the portrait and body their own column so the palette stays visible.

## Don’t

Don’t let a moving example appear to own the cursor. The Lab’s battle panels can be edited and need their own placement state.

## Accessibility

Pause the example on a bright frame and a dark frame. Read the selected value and find the cursor without waiting for the animation to finish.

## Related

See [Setup and settings](../settings.md) for behaviour and review checks. Compare [Item preview](item-preview.md).
