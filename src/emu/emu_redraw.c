/* emu_redraw.h. A second software renderer of mGBA's, on memory of ours:
 * the display's registers, the palette, VRAM and OAM given to it as the
 * core's bus gives them, then its 160 lines drawn. */
#include "emu_redraw.h"

#include <stddef.h>
#include <string.h>

#include "emu.h"

static const uint32_t *shown;
static const EmuVideo *shown_from;

void emu_redraw_show(const uint32_t *picture, const EmuVideo *v) {
	shown = picture;
	shown_from = v;
	emu_video_instead(picture);
}

/* `len` bytes at `a` of the memory put in the core's place, NULL where the
 * core's own is shown or `a` is none of it */
static const uint8_t *put_at(uint32_t a, uint32_t len) {
	if (!shown || emu_video() != shown) return NULL;
	const uint8_t *from;
	uint32_t size, off = a & 0xFFFFFFu;
	switch (a >> 24) {
	case 4: from = shown_from->io; size = sizeof shown_from->io; break;
	case 5: from = shown_from->pal; size = sizeof shown_from->pal; break;
	case 6: from = shown_from->vram; size = sizeof shown_from->vram; break;
	case 7: from = shown_from->oam; size = sizeof shown_from->oam; break;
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

bool emu_redraw_take(EmuVideo *v) {
	const uint8_t *vram = emu_memory(0x06000000u, sizeof v->vram), *oam = emu_memory(0x07000000u, sizeof v->oam);
	const uint8_t *pal = emu_memory(0x05000000u, sizeof v->pal);
	if (!vram || !oam || !pal) return false;
	memcpy(v->vram, vram, sizeof v->vram);
	memcpy(v->oam, oam, sizeof v->oam);
	memcpy(v->pal, pal, sizeof v->pal);
	emu_read_bytes(0x04000000u, v->io, sizeof v->io);
	return true;
}

static uint16_t half(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }

/* (the display's registers alone: mGBA logs a write to any other of these) */
static bool drawn_by(uint32_t reg) { return reg != 0x04 && reg != 0x06 && reg != 0x4E && reg < 0x56; }

bool emu_redraw(EmuVideo *v, uint32_t *out) {
	static struct GBAVideoSoftwareRenderer *r;
	const bool first = !r;
	if (first && !(r = calloc(1, sizeof *r))) return false;
	struct GBAVideoRenderer *d = &r->d;
	if (first) GBAVideoSoftwareRendererCreate(r);
	r->outputBuffer = (color_t *)out;
	r->outputBufferStride = EMU_W;
	d->vram = (uint16_t *)(void *)v->vram;
	d->palette = (uint16_t *)(void *)v->pal;
	d->oam = (union GBAOAM *)(void *)v->oam;
	if (first) d->init(d);
	/* (a background the engine leaves out of the core's picture stays out: emu_video_layer) */
	for (unsigned i = 0; i < 4; ++i) d->disableBG[i] = !emu_video_layer_shown(i);
	for (uint32_t reg = 0; reg < sizeof v->io; reg += 2)
		if (drawn_by(reg)) d->writeVideoRegister(d, reg, half(v->io + reg));
	for (uint32_t c = 0; c < sizeof v->pal; c += 2) d->writePalette(d, c, half(v->pal + c));
	d->writeVRAM(d, 0);
	d->writeOAM(d, 0);
	for (int y = 0; y < EMU_H; ++y) d->drawScanline(d, y);
	d->finishFrame(d);
	return true;
}
#else
bool emu_redraw_take(EmuVideo *v) { (void)v; return false; }
bool emu_redraw(EmuVideo *v, uint32_t *out) { (void)v; (void)out; return false; }
#endif
