/* png_read.h: the chunks gathered, unpacked by inflate.h, each row's filter
 * undone and its pixels spread to four bytes. */
#include "png_read.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "inflate.h"

enum { GREY = 0, RGB = 2, INDEXED = 3, GREY_ALPHA = 4, RGBA = 6 };

typedef struct {
	uint32_t w, h;
	int depth, type;
	uint8_t pal[256][4];
	int colours;
	int key[3];   /* the colour a tRNS chunk makes clear, -1 none */
} Head;

static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

static int channels(int type) {
	return type == RGB ? 3 : type == RGBA ? 4 : type == GREY_ALPHA ? 2 : 1;
}

static bool head_read(const uint8_t *p, uint32_t len, Head *h) {
	if (len < 13) return false;
	h->w = be32(p);
	h->h = be32(p + 4);
	h->depth = p[8];
	h->type = p[9];
	if (!h->w || !h->h || h->w > PNG_READ_MOST || h->h > PNG_READ_MOST || p[10] || p[11] || p[12]) return false;
	if (h->type != GREY && h->type != RGB && h->type != INDEXED && h->type != GREY_ALPHA && h->type != RGBA) return false;
	bool packed = h->type == GREY || h->type == INDEXED;
	return h->depth == 8 || (packed && (h->depth == 1 || h->depth == 2 || h->depth == 4));
}

static void clear_read(const uint8_t *p, uint32_t len, Head *h) {
	if (h->type == INDEXED) for (uint32_t i = 0; i < len && i < 256; ++i) h->pal[i][3] = p[i];
	else if (h->type == GREY && len >= 2) h->key[0] = p[1];
	else if (h->type == RGB && len >= 6) for (int i = 0; i < 3; ++i) h->key[i] = p[2 * i + 1];
}

/* the chunks: the header's fields, and the pixels' packed bytes put end to end into `packed` */
static bool chunks(const uint8_t *data, size_t n, Head *h, uint8_t *packed, size_t *got) {
	static const uint8_t sign[8] = { 0x89, 'P', 'N', 'G', 13, 10, 26, 10 };
	if (n < 8 || memcmp(data, sign, 8)) return false;
	bool any = false;
	*got = 0;
	for (size_t at = 8; at + 12 <= n;) {
		uint32_t len = be32(data + at);
		const uint8_t *kind = data + at + 4, *p = data + at + 8;
		if (len > n - at - 12) return false;
		if (!memcmp(kind, "IHDR", 4)) { if (!head_read(p, len, h)) return false; any = true; }
		else if (!any) return false;
		else if (!memcmp(kind, "PLTE", 4)) {
			h->colours = (int)(len / 3 < 256 ? len / 3 : 256);
			for (int i = 0; i < h->colours; ++i) { memcpy(h->pal[i], p + 3 * i, 3); h->pal[i][3] = 255; }
		} else if (!memcmp(kind, "tRNS", 4)) clear_read(p, len, h);
		else if (!memcmp(kind, "IDAT", 4)) { memcpy(packed + *got, p, len); *got += len; }
		else if (!memcmp(kind, "IEND", 4)) break;
		at += 12 + (size_t)len;
	}
	return any && *got > 2;
}

static int paeth(int a, int b, int c) {
	int p = a + b - c, pa = abs(p - a), pb = abs(p - b), pc = abs(p - c);
	return pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
}

/* a row's filter undone in place, `up` the row above (zeros over the first) */
static bool unfilter(int filter, uint8_t *row, const uint8_t *up, size_t n, size_t bpp) {
	for (size_t i = 0; i < n; ++i) {
		int a = i >= bpp ? row[i - bpp] : 0, b = up[i], c = i >= bpp ? up[i - bpp] : 0, add;
		switch (filter) {
		case 0: return true;
		case 1: add = a; break;
		case 2: add = b; break;
		case 3: add = (a + b) / 2; break;
		case 4: add = paeth(a, b, c); break;
		default: return false;
		}
		row[i] = (uint8_t)(row[i] + add);
	}
	return true;
}

static void spread(const Head *h, const uint8_t *row, uint8_t *out) {
	int ch = channels(h->type), top = (1 << h->depth) - 1;
	for (uint32_t x = 0; x < h->w; ++x, out += 4) {
		const uint8_t *p = row + x * (uint32_t)ch;
		if (h->type == RGB || h->type == RGBA) {
			memcpy(out, p, 3);
			out[3] = h->type == RGBA ? p[3] : p[0] == h->key[0] && p[1] == h->key[1] && p[2] == h->key[2] ? 0 : 255;
			continue;
		}
		if (h->type == GREY_ALPHA) { out[0] = out[1] = out[2] = p[0]; out[3] = p[1]; continue; }
		uint32_t bit = x * (uint32_t)h->depth;
		int v = row[bit / 8] >> (8 - h->depth - (int)(bit % 8)) & top;
		if (h->type == INDEXED) memcpy(out, h->pal[v], 4);
		else { out[0] = out[1] = out[2] = (uint8_t)(v * 255 / top); out[3] = v == h->key[0] ? 0 : 255; }
	}
}

uint8_t *png_read(const uint8_t *data, size_t n, int *w, int *h) {
	Head hd;
	memset(&hd, 0, sizeof hd);
	hd.key[0] = hd.key[1] = hd.key[2] = -1;
	size_t len = 0;
	uint8_t *packed = malloc(n ? n : 1), *rows = NULL, *out = NULL;
	if (packed && data && chunks(data, n, &hd, packed, &len)) {
		size_t bits = (size_t)channels(hd.type) * (size_t)hd.depth, row = (hd.w * bits + 7) / 8, bpp = bits < 8 ? 1 : bits / 8;
		size_t all = (row + 1) * hd.h, got = 0;
		/* (a row of zeros before the first; zlib's two bytes before the raw stream) */
		rows = calloc(1, all + row + 1);
		out = malloc((size_t)hd.w * hd.h * 4);
		bool ok = rows && out && inflate_raw(packed + 2, len - 2, rows + row + 1, all, &got) && got == all;
		for (uint32_t y = 0; ok && y < hd.h; ++y) {
			uint8_t *r = rows + (row + 1) * (y + 1);
			ok = unfilter(r[0], r + 1, r - row, row, bpp);
			if (ok) spread(&hd, r + 1, out + (size_t)hd.w * 4 * y);
		}
		if (!ok) { free(out); out = NULL; }
	}
	free(rows);
	free(packed);
	if (out) { *w = (int)hd.w; *h = (int)hd.h; }
	return out;
}
