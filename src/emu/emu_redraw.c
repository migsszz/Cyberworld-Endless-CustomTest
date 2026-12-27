/* emu_redraw.h. A second software renderer of mGBA's, on memory of ours:
 * the display's registers, the palette, VRAM and OAM given to it as the
 * core's bus gives them, then its 160 lines drawn. */
#include "emu_redraw.h"

#include <stddef.h>
#include <string.h>

#include "emu.h"

static const EmuVideo *shown;   /* what the picture in the core's place is made of */

/* `len` bytes at `a` of the memory put in the core's place, NULL where the
 * core's own is shown or `a` is none of it */
static const uint8_t *put_at(uint32_t a, uint32_t len) {
	if (!shown || !emu_video_replaced()) return NULL;
	const uint8_t *from;
	uint32_t size, off = a & 0xFFFFFFu;
	switch (a >> 24) {
	case 4: from = shown->io; size = sizeof shown->io; break;
	case 5: from = shown->pal; size = sizeof shown->pal; break;
	case 6: from = shown->vram; size = sizeof shown->vram; break;
	case 7: from = shown->oam; size = sizeof shown->oam; break;
	default: return NULL;
	}
	return off <= size && len <= size - off ? from + off : NULL;
}

const uint8_t *emu_shown_memory(uint32_t a, uint32_t len) {
	const uint8_t *put = put_at(a, len);
	return put ? put : emu_memory(a, len);
}

void emu_shown_bytes(uint32_t a, uint8_t *out, uint32_t len) {
	const uint8_t *put = put_at(a, len);
	if (put) memcpy(out, put, len);
	else emu_read_bytes(a, out, len);
}

#ifndef CW_GPSP
#include <stdlib.h>

#include <mgba/internal/gba/renderers/video-software.h>

static struct GBAVideoSoftwareRenderer *r;
static bool begun;   /* it has drawn a picture */

bool emu_redraw_take(EmuVideo *v) {
	const uint8_t *vram = emu_memory(0x06000000u, sizeof v->vram), *oam = emu_memory(0x07000000u, sizeof v->oam);
	const uint8_t *pal = emu_memory(0x05000000u, sizeof v->pal);
	/* (the renderer now, so no picture asked for later can go without) */
	if (!r && (r = calloc(1, sizeof *r))) GBAVideoSoftwareRendererCreate(r);
	if (!r || !vram || !oam || !pal) return false;
	memcpy(v->vram, vram, sizeof v->vram);
	memcpy(v->oam, oam, sizeof v->oam);
	memcpy(v->pal, pal, sizeof v->pal);
	emu_read_bytes(0x04000000u, v->io, sizeof v->io);
	return true;
}

static uint16_t half(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }

/* (the display's registers alone: mGBA logs a write to any other of these) */
static bool drawn_by(uint32_t reg) { return reg != 0x04 && reg != 0x06 && reg != 0x4E && reg < 0x56; }

/* the shown memory's picture into `out`, 240x160 pixels */
static void draw(uint32_t *out) {
	static uint16_t colour[sizeof shown->pal / 2];   /* the renderer's palette as it stands */
	struct GBAVideoRenderer *d = &r->d;
	/* (the renderer reads this memory and writes none of it) */
	EmuVideo *v = (EmuVideo *)(uintptr_t)shown;
	r->outputBuffer = (color_t *)out;
	r->outputBufferStride = EMU_W;
	d->vram = (uint16_t *)(void *)v->vram;
	d->palette = (uint16_t *)(void *)v->pal;
	d->oam = (union GBAOAM *)(void *)v->oam;
	if (!begun) d->init(d);
	/* (a background the engine leaves out of the core's picture stays out: emu_video_layer) */
	for (unsigned i = 0; i < 4; ++i) d->disableBG[i] = !emu_video_layer_shown(i);
	for (uint32_t reg = 0; reg < sizeof v->io; reg += 2)
		if (drawn_by(reg)) d->writeVideoRegister(d, reg, half(v->io + reg));
	/* (a colour is worked out four ways as it is written: the changed ones alone) */
	for (uint32_t c = 0; c < sizeof v->pal; c += 2) {
		uint16_t now = half(v->pal + c);
		if (begun && now == colour[c / 2]) continue;
		colour[c / 2] = now;
		d->writePalette(d, c, now);
	}
	begun = true;
	d->writeVRAM(d, 0);
	d->writeOAM(d, 0);
	for (int y = 0; y < EMU_H; ++y) d->drawScanline(d, y);
	d->finishFrame(d);
}

void emu_redraw_show(const EmuVideo *v) {
	shown = v;
	emu_video_instead(draw);
}
#else
bool emu_redraw_take(EmuVideo *v) { (void)v; return false; }
void emu_redraw_show(const EmuVideo *v) { shown = v; }
#endif
