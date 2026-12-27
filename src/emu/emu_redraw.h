/* The core's last picture drawn again from a changed copy of its video
 * memory (docs/engine/emulation/redraw.md): what the GBA lays on one
 * screen, laid out for two. The game's own memory is never written, so a
 * replay, a save and a NetBattle run as if nothing had moved. mGBA alone:
 * gpSP's systems have no second screen, and nothing is drawn again there. */
#ifndef CW_EMU_REDRAW_H
#define CW_EMU_REDRAW_H

#include <stdbool.h>
#include <stdint.h>

/* A frame's video memory: what its picture is drawn from */
typedef struct EmuVideo {
	_Alignas(4) uint8_t vram[0x18000];
	_Alignas(4) uint8_t oam[0x400], pal[0x400];
	_Alignas(4) uint8_t io[0x60];   /* the display's registers, 0x04000000 on */
} EmuVideo;

/* A pixel nothing was drawn on (the backdrop shows): mGBA's flags in its
 * top byte, which every layer's pixel clears */
#define EMU_REDRAW_BARE(px) ((px) >> 24 == 0xFC)

/* The last frame's video memory copied (its registers as its last line
 * had them); only between frames, as emu_memory. False where nothing is
 * drawn again. */
bool emu_redraw_take(EmuVideo *v);
/* The picture `v` makes, by the core's own renderer, which reads it alone:
 * 240x160 pixels as emu_video's. False where nothing is drawn again. */
bool emu_redraw(EmuVideo *v, uint32_t *out);
/* `picture`, made from `v`, in the place of the core's until it draws its
 * next: emu_video gives it, and the two below read `v` for whoever works
 * out the picture's depth from the memory under it. Both stay the
 * caller's to keep. */
void emu_redraw_show(const uint32_t *picture, const EmuVideo *v);

/* The video memory the shown picture was drawn from: `len` bytes at `a`
 * (VRAM, OAM or the palette) in place, as emu_memory's, and copied, as
 * emu_read_bytes' (the registers too) */
const uint8_t *emu_shown_memory(uint32_t a, uint32_t len);
void emu_shown_bytes(uint32_t a, uint8_t *out, uint32_t len);

#endif
