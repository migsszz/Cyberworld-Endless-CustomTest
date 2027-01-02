/* test_crossmod.h */
#include "test_crossmod.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "bytes.h"
#include "crossmod.h"
#include "crossmod_chips.h"
#include "crossmod_onb.h"
#include "crossmod_strike.h"
#include "crossmod_traits.h"
#include "diver_name.h"
#include "png_read.h"

#define W 64            /* the sheet: a block of each state's, 32 pixels wide */
#define H 32
#define BASE_ANIMS 24
#define BASE_AT (4 + 4 * BASE_ANIMS)

static int failures;
#define CHECK(cond, ...) do { if (!(cond)) { ++failures; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static size_t be32(uint8_t *p, uint32_t v) {
	for (int i = 0; i < 4; ++i) p[i] = (uint8_t)(v >> (24 - 8 * i));
	return 4;
}

static size_t chunk(uint8_t *p, const char *kind, const uint8_t *data, uint32_t len) {
	be32(p, len);
	memcpy(p + 4, kind, 4);
	if (len) memcpy(p + 8, data, len);
	uint32_t crc = 0xFFFFFFFFu;
	for (uint32_t i = 0; i < len + 4; ++i) {
		crc ^= p[4 + i];
		for (int b = 0; b < 8; ++b) crc = crc >> 1 ^ (crc & 1 ? 0xEDB88320u : 0);
	}
	be32(p + 8 + len, ~crc);
	return len + 12;
}

static void remove_at(const char *dir, const char *name) {
	char path[300];
	snprintf(path, sizeof path, "%s/%s", dir, name);
	CHECK(!remove(path), "%s gone", path);
}

/* a picture W x H, two blocks of `inks` colours each on nothing, its rows stored unpacked */
static size_t png_make(uint8_t *out, int inks) {
	static uint8_t raw[7 + H * (1 + 4 * W) + 4];
	const uint16_t len = H * (1 + 4 * W);
	uint8_t head[13] = { 0, 0, 0, W, 0, 0, 0, H, 8, 6, 0, 0, 0 };
	raw[0] = 0x78;
	raw[1] = 0x01;
	raw[2] = 1;
	put16(raw + 3, len);
	put16(raw + 5, (uint16_t)~len);
	uint32_t a = 1, b = 0;
	for (int y = 0; y < H; ++y)
		for (int i = 0; i < 1 + 4 * W; ++i) {
			int x = (i - 1) / 4, c = (i - 1) % 4, ink = (x % 32 + y) % inks;
			bool on = i && x % 32 >= 8 && x % 32 < 24 && y >= 4;
			uint8_t v = !on ? 0 : c == 3 ? 255 : (uint8_t)(c == x / 32 ? 255 - 8 * ink : 8 * ink);
			raw[7 + y * (1 + 4 * W) + i] = v;
			a = (a + v) % 65521;
			b = (b + a) % 65521;
		}
	be32(raw + 7 + len, b << 16 | a);
	size_t n = 8;
	memcpy(out, "\x89PNG\r\n\x1a\n", 8);
	n += chunk(out + n, "IHDR", head, 13);
	n += chunk(out + n, "IDAT", raw, sizeof raw);
	return n + chunk(out + n, "IEND", NULL, 0);
}

static void file_write(const char *dir, const char *name, const void *data, size_t n) {
	char path[300];
	snprintf(path, sizeof path, "%s/%s", dir, name);
	FILE *f = fopen(path, "wb");
	CHECK(f && fwrite(data, 1, n, f) == n, "%s written", path);
	if (f) fclose(f);
}

static void text_write(const char *dir, const char *name, const char *s) { file_write(dir, name, s, strlen(s)); }

/* MegaMan's sprite as BN6 keeps one: each animation two pictures, the first a cue */
static void base_make(uint8_t *b, size_t size) {
	memset(b, 0, size);
	b[3] = BASE_ANIMS;
	for (int a = 0; a < BASE_ANIMS; ++a) {
		put32(b + 4 + 4 * a, (uint32_t)(BASE_AT - 4 + 40 * a));
		b[BASE_AT + 40 * a + 16] = 3;
		b[BASE_AT + 40 * a + 18] = 1;
		b[BASE_AT + 40 * a + 36] = 5;
		b[BASE_AT + 40 * a + 38] = 0x80;
	}
}

static void check_sprite(const Crossmod *m, bool sword) {
	static uint8_t base[BASE_AT + 40 * BASE_ANIMS];
	CrossmodSprite s = { 0 };
	base_make(base, sizeof base);
	bool ok = crossmod_sprite(m, base, sizeof base, 0x20000, &s);
	CHECK(ok, "a sprite made");
	if (!ok) return;
	CHECK((s.slash >= 0) == sword && s.data[3] == 64 + sword, "a slash of its own only with a sword: %d, %d animations", s.slash, s.data[3]);
	for (int a = 0; a < BASE_ANIMS; ++a) {
		size_t at = 4 + (size_t)get32(s.data + 4 + 4 * a);
		CHECK(at + 40 <= s.size && s.data[at + 16] == 3 && s.data[at + 18] == 1 && s.data[at + 36] == 5 && s.data[at + 38] == 0x80,
			"animation %d keeps the times and cues BN6 waits for", a);
		CHECK(4 + (size_t)get32(s.data + at) < s.size && 4 + (size_t)get32(s.data + at + 12) < s.size, "animation %d's pictures in the sprite", a);
	}
	/* (his first part, which a barrier goes over, his shadow alone: its tiles the last of the picture's) */
	const uint8_t *shown = s.data + 4 + get32(s.data + 4), *parts = s.data + 4 + get32(shown + 12), *tiles = s.data + 4 + get32(shown);
	parts += get32(parts);
	int dark = 0, inks = 0;
	const uint32_t its = get32(tiles) / 32 - parts[0];
	for (uint32_t i = 0; i < 32 * its; ++i) {
		const uint8_t two = tiles[4 + 32 * parts[0] + i];
		dark += !!(two & 15) + !!(two >> 4);
		inks |= 1 << (two & 15) | 1 << (two >> 4);
	}
	CHECK(its == 4 && parts[3] == 1 && parts[4] == 1 && parts[5] != 0xFF, "his first part is a shadow's, 32 by 8: tile %d, %d of them", parts[0], (int)its);
	CHECK(dark > 100 && !((inks & ~1) & ((inks & ~1) - 1)), "the shadow of one ink: %d, %x", dark, (unsigned)inks);
	free(s.data);
	CHECK(!crossmod_sprite(m, base, sizeof base, 1000, &s), "refused past its room");
	CHECK(!crossmod_sprite(m, base, 60, 0x20000, &s), "refused on a MegaMan cut short");
}

static bool count(const char *path, void *user) {
	(void)path;
	++*(int *)user;
	return false;
}

static void check_character(const char *roms, const char *dir, const char *swing, CrossmodKind kind) {
	char text[600], path[400], name[CROSSMOD_NAME + 1];
	int found = 0;
	snprintf(text, sizeof text, "animation state=\"PLAYER_IDLE\"\nframe x=\"0\" y=\"0\" w=\"32\" h=\"32\" originx=\"16\" originy=\"30\" duration=\"0.1\"\n\n"
		"animation state=\"PLAYER_%s\"\nframe x=\"32\" y=\"0\" w=\"32\" h=\"32\" originx=\"16\" originy=\"30\" duration=\"4f\"\n"
		"frame x=\"60\" y=\"0\" w=\"32\" h=\"32\" originx=\"16\" originy=\"30\" duration=\"4f\"\n"
		"frame x=\"64\" y=\"0\" w=\"32\" h=\"32\" originx=\"16\" originy=\"30\" duration=\"4f\"\n", swing);
	text_write(dir, "fighter.animation", text);
	CHECK(crossmod_there(dir), "a character there");
	crossmod_name_of(dir, name, sizeof name);
	CHECK(!strcmp(name, "Blocky"), "its name: %s", name);
	CHECK(crossmod_each(roms, count, &found) == false && found == 1, "one found a folder down: %d", found);
	CHECK(crossmod_find(roms, "BLOCKY", path, sizeof path) && !strcmp(path, dir), "found by its name");
	CHECK(!crossmod_find(roms, "", path, sizeof path) && !crossmod_find(roms, "Other", path, sizeof path), "no other found");
	Crossmod *m = crossmod_read(dir);
	CHECK(m != NULL, "it read");
	if (!m) return;
	const CrossmodState *idle = crossmod_state(m, "IDLE");
	CHECK(m->kind == kind && m->w == W && m->h == H && m->nstates == 2, "kind %d, %dx%d, %d states", m->kind, m->w, m->h, m->nstates);
	CHECK(idle && m->frames[idle->first].time == 6 && m->frames[idle->first + 1].time == 4, "seconds and frames both read");
	CHECK(m->nframes == 4 && m->frames[2].w == W - 60 && !m->frames[3].w, "a picture over the sheet's edge ends there, one past it is blank: %d, %d", m->frames[2].w, m->frames[3].w);
	check_sprite(m, kind == CROSSMOD_SWORD);
	crossmod_free(m);
}

/* a shooting picture with a place for his buster, and the buster a state of its own: put over him, or none to put */
static void check_arm(const char *dir, bool buster) {
	char text[1200];
	snprintf(text, sizeof text, "animation state=\"CHARACTER_IDLE\"\nframe x=\"0\" y=\"0\" w=\"32\" h=\"32\" originx=\"16\" originy=\"30\" duration=\"0.1\"\n\n"
		"animation state=\"CHARACTER_SHOOT\"\nframe x=\"0\" y=\"0\" w=\"32\" h=\"32\" originx=\"16\" originy=\"30\" duration=\"2f\"\npoint label=\"Buster\" x=\"30\" y=\"18\"\n"
		"frame x=\"0\" y=\"0\" w=\"32\" h=\"32\" originx=\"16\" originy=\"30\" duration=\"2f\"\npoint label=\"BUSTER\" x=\"28\" y=\"18\"\npoint label=\"Head\" x=\"1\" y=\"1\"\n\n"
		"animation state=\"CHARACTER_SWING_HILT\"\nframe x=\"0\" y=\"0\" w=\"32\" h=\"32\" originx=\"16\" originy=\"30\" duration=\"2f\"\npoint label=\"ENDPOINT\" x=\"9\" y=\"-10\"\n"
		"frame x=\"0\" y=\"0\" w=\"32\" h=\"32\" originx=\"16\" originy=\"30\" duration=\"2f\"\npoint label=\"%s\" x=\"14\" y=\"-20\"\n\n"
		"animation state=\"%s\"\nframe x=\"40\" y=\"8\" w=\"16\" h=\"8\" originy=\"4\" duration=\"2f\"\n", buster ? "ENDPOINT" : "Head", buster ? "BUSTER" : "OTHER");
	text_write(dir, "fighter.animation", text);
	Crossmod *m = crossmod_read(dir);
	CHECK(m != NULL, "an armed one read");
	if (!m) return;
	const CrossmodState *s = crossmod_state(m, "SHOOT");
	const CrossmodFrame *f = &m->frames[s->first];
	CHECK(f[0].armed && f[0].bx == 30 && f[1].bx == 28 && f[1].by == 18, "where his buster goes: %d, %d, %d", f[0].bx, f[1].bx, f[1].by);
	CHECK(!crossmod_arm(m, &m->frames[0]), "none as he stands");
	const CrossmodFrame *arm = crossmod_arm(m, &f[1]);
	CHECK(buster ? arm && arm->x == 40 && arm->w == 16 : !arm, "his buster's picture, the last held");
	const CrossmodReach r = crossmod_reach(m);
	CHECK(r.arm == 12 - 25 && r.blade_x == (buster ? 3 : -2) && r.blade == (buster ? 50 - 36 : 40 - 36) && !r.head,
		"his arm and blade by his points, the last with one: %d, %d, %d, %d", r.arm, r.blade_x, r.blade, r.head);
	check_sprite(m, false);
	crossmod_free(m);
}

/* a swing whose last pictures have a hilt, and so no arm: his last with one held for as long */
static void check_swing(const char *dir) {
	char text[900];
	int n = snprintf(text, sizeof text, "animation state=\"CHARACTER_IDLE\"\nframe x=\"0\" y=\"0\" w=\"32\" h=\"32\" duration=\"0.1\"\n\nanimation state=\"CHARACTER_SWING_HAND\"\n");
	for (int i = 0; i < 4; ++i)
		n += snprintf(text + n, sizeof text - (size_t)n, "frame x=\"%d\" y=\"0\" w=\"16\" h=\"32\" duration=\"2f\"\npoint label=\"%s\" x=\"1\" y=\"1\"\n", 4 * i, i < 2 ? "Head" : "Hilt");
	text_write(dir, "fighter.animation", text);
	Crossmod *m = crossmod_read(dir);
	const CrossmodState *s = m ? crossmod_state(m, "SWING_HAND") : NULL;
	CHECK(s && s->n == 2 && m->frames[s->first + 1].time == 6, "a swing ends with his arm: %d pictures", s ? s->n : -1);
	crossmod_free(m);
}

/* a cape his script puts on him, its pictures over his of the same name by when they show */
static void check_cape(const char *dir, const uint8_t *png, size_t n) {
	static const char own[] = "function player_init(p)\n  p:load_animation(\"fighter.animation\")\n";
	char lua[400];
	text_write(dir, "fighter.animation", "animation state=\"CHARACTER_IDLE\"\nframe x=\"0\" y=\"0\" w=\"32\" h=\"32\" originx=\"16\" originy=\"30\" duration=\"4f\"\n"
		"frame x=\"0\" y=\"0\" w=\"32\" h=\"32\" originx=\"16\" originy=\"30\" duration=\"4f\"\n\nanimation state=\"CHARACTER_HIT\"\nframe x=\"0\" y=\"0\" w=\"32\" h=\"32\" originx=\"16\" originy=\"30\" duration=\"4f\"\n");
	text_write(dir, "cape.animation", "animation state=\"CHARACTER_IDLE\"\nframe x=\"8\" y=\"4\" w=\"16\" h=\"8\" duration=\"4f\"\nframe x=\"0\" y=\"4\" w=\"16\" h=\"8\" duration=\"1f\"\n");
	file_write(dir, "cape.png", png, n);
	for (int on = 0; on < 2; ++on) {
		snprintf(lua, sizeof lua, "%s  %slocal cape = player:create_sync_node()\n  cape:animation():load(\"cape.animation\")\nend\n", own, on ? "" : "-- ");
		text_write(dir, "entry.lua", lua);
		Crossmod *m = crossmod_read(dir);
		const CrossmodState *s = m ? crossmod_state(m, "IDLE") : NULL;
		CHECK(s != NULL, "one with a cape read");
		if (s) {
			const CrossmodFrame *a = crossmod_worn(m, &m->frames[s->first]), *b = crossmod_worn(m, &m->frames[s->first + 1]);
			CHECK(on ? a && b && a->x == 8 && b->x == 0 && a->y == H + 4 && m->h == 2 * H : !a && !b && m->h == H, "his cape, or none where the line is a comment");
			CHECK(!crossmod_worn(m, &m->frames[crossmod_state(m, "HIT")->first]), "none in a state it has not");
			check_sprite(m, false);
		}
		crossmod_free(m);
	}
	snprintf(lua, sizeof lua, "%send\n", own);
	text_write(dir, "entry.lua", lua);
}

/* a character's colours in a Cross's: the one most of him is in turned, skin, greys and his fewer colours left */
static void check_tint(void) {
	uint16_t pal[16] = { 0, 0x1F, 0x0F, 0x7C00, 0x4210, 0x03FF }, out[16];
	const uint32_t pixels[16] = { 900, 400, 300, 20, 200, 100 };
	crossmod_tint(pal, pixels, 0x20C020, out);
	CHECK((out[1] >> 5 & 31) > (out[1] & 31) && (out[2] >> 5 & 31) > (out[2] & 31), "his red is the Cross's green: %x %x", out[1], out[2]);
	CHECK(out[0] == pal[0] && out[4] == pal[4], "greys stay: %x", out[4]);
}

/* who dives, by name, in a line of ours */
static void check_names(void) {
	diver_name_set("Zero");
	CHECK(!strcmp(diver_words("Go, MegaMan! MEGAMAN?"), "Go, Zero! ZERO?"), "named: %s", diver_words("Go, MegaMan! MEGAMAN?"));
	CHECK(!strcmp(diver_words("DarkMegaMan"), "DarkMegaMan") && !strcmp(diver_name(), "Zero"), "another's name stays");
	diver_name_set(NULL);
	CHECK(!strcmp(diver_words("MegaMan"), "MegaMan") && !strcmp(diver_name(), "MegaMan"), "MegaMan again");
}

/* an emotion window of `w` pixels: its frame, face and right end as BN6 has them, a number in it painted over */
static void check_face(int w, bool number) {
	static uint8_t px[4 * 47 * 16];
	uint8_t tiles[CROSSMOD_FACE_BYTES], pal[0x20];
	for (int i = 0; i < w * 16; ++i) {
		int x = i % w, y = i / w;
		bool frame = !x || !y || x == w - 1 || y == 15, digit = x > 36 && x < 40 && y > 4 && y < 9;
		put32(px + 4 * i, frame ? 0xFF800000u : x < 30 ? 0xFF0000FFu : digit ? 0xFFFFFFFFu : 0xFF00C000u);
	}
	Crossmod m = { .emotions = px, .emotions_w = w, .emotions_h = 16, .emotions_count = number };
	CHECK(crossmod_face(&m, tiles, pal), "a window of %d", w);
	/* (tile 9 the right end's second: BN6's window ends at its sixth pixel, the frame's) */
	const uint8_t *end = tiles + 9 * 32 + 4 * 2;
	CHECK(tiles[0] == 0x11 && (end[2] >> 4) == 1 && !end[3] && (end[2] & 15) == 2, "%d wide: its edge where BN6's is: %x %x", w, end[2], end[3]);
	bool left = false;
	for (int i = 0x100; i < CROSSMOD_FACE_BYTES; ++i) left |= (tiles[i] & 15) > 2 || tiles[i] >> 4 > 2;
	CHECK(left == !number, "a number of its own %s", number ? "gone" : "is a picture");
	CHECK(get16(pal + 2) == 0x10 << 10 && get16(pal + 4) == 0x18 << 5, "the frame's colour and what is behind: %x %x", get16(pal + 2), get16(pal + 4));
	m.emotions_w = 30;
	CHECK(!crossmod_face(&m, tiles, pal), "none from a picture too narrow");
}

/* an empty one: his portrait's eyes in it; clear columns past it none of its width */
static void check_empty_face(void) {
	static uint8_t empty[4 * 52 * 16], mug[4 * 40 * 48];
	uint8_t tiles[CROSSMOD_FACE_BYTES], pal[0x20];
	const uint8_t *end = tiles + 9 * 32 + 4 * 2;
	for (int i = 0; i < 52 * 16; ++i) put32(empty + 4 * i, i % 52 >= 43 ? 0 : !(i % 52) || i < 52 || i % 52 == 42 || i >= 52 * 15 ? 0xFF800000u : 0xFF00C000u);
	for (int i = 0; i < 40 * 48; ++i) put32(mug + 4 * i, 0xFF0000FFu);
	Crossmod m = { .emotions = empty, .emotions_w = 52, .emotions_h = 16 };
	CHECK(crossmod_face(&m, tiles, pal) && (end[2] >> 4) == 1 && !end[3] && (tiles[36] & 15) == 2, "a picture wider than its window: %x %x", end[2], end[3]);
	m.mug = mug;
	m.mug_w = 40;
	m.mug_h = 48;
	CHECK(crossmod_face(&m, tiles, pal) && get16(pal + 2 * (tiles[36] & 15)) == 0x1F && (end[2] & 15) == 2, "his portrait in an empty one: %x", get16(pal + 2 * (tiles[36] & 15)));
}

/* what a mod has built in, said: by its package's limits and player_init's own lines */
static void check_built(const char *toml, const char *lua, const char *want) {
	CrossmodTraits t;
	char say[320];
	crossmod_traits_of(toml, lua, &t);
	CHECK(crossmod_traits_any(&t) == (want[0] != 0) && !strcmp(crossmod_traits_say(say, sizeof say, &t), want), "built in \"%s\", not \"%s\"", say, want);
}

static void check_traits(void) {
	check_built(NULL, NULL, "");
	check_built("name = \"A\"\nhealth = 1000\n", "function player_init(player)\nend\n", "");
	check_built("health = 500\nmega_boost = 3\ngiga_boost = -1\ndark_boost = -3\n", NULL, "50 HP, No DarkChips, Mega+3, Giga-1");
	check_built("dark_boost = 2\n", NULL, "DarkChips+2");
	check_built(NULL, "function player_init(player)\n\tplayer:boost_augment(\"x.Programs.SuperArmor\", 1)\n\tif x then y() end\n\tplayer:boost_augment(\"x.Programs.UnderShirt\", 1)\nend\n",
		"SuperArmor, UnderShirt");
	/* (a form's own, a comment's and another function's are not his) */
	check_built(NULL, "function player_init(player)\n\tform.on_activate_func = function()\n\t\tplayer:boost_augment(\"x.SuperArmor\", 1)\n\tend\n"
		"\t-- player:boost_augment(\"x.Shield\", 1)\nend\nfunction other(player)\n\tplayer:boost_augment(\"x.AirShoes\", 1)\nend\n", "");
	check_built(NULL, "function player_init(player)\n\tlocal a = AuxProp.new()\n\t\t:require_hit_element(Element.Fire)\n\t\t:increase_hit_damage(\"DAMAGE\")\n"
		"\tplayer:add_aux_prop(a)\nend\n", "Fire x2");
	check_built(NULL, "function player_init(player)\n\tplayer:set_element(Element.Aqua)\nend\n", "Elec x2");
	/* (the package's word for his element, and its tile effects' rule said out) */
	check_built("element = \"wood\"\n", "function player_init(player)\n\tplayer:ignore_negative_tile_effects(true)\nend\n", "FloatShoes, Fire x2");
	check_built("secondary_element = \"fire\"\nelement = \"null\"\n", NULL, "");
}

static void check_png(const uint8_t *png, size_t n) {
	int w = 0, h = 0;
	uint8_t *px = png_read(png, n, &w, &h);
	CHECK(px && w == W && h == H && px[3] == 0 && px[4 * (10 * W + 8) + 3] == 255, "a picture read: %dx%d", w, h);
	free(px);
	uint8_t *bad = malloc(n);
	for (size_t cut = 0; bad && cut < n; cut += 97) CHECK(!png_read(png, cut, &w, &h), "refused cut at %d", (int)cut);
	/* (each byte of its header another: no crash, whatever it says) */
	for (size_t i = 0; bad && i < 60; ++i) {
		memcpy(bad, png, n);
		bad[i] ^= 0xFF;
		free(png_read(bad, n, &w, &h));
	}
	free(bad);
	uint8_t px15[W * H * 4], out[W * H];
	uint16_t pal[16];
	for (int i = 0; i < W * H; ++i) put32(px15 + 4 * i, 0xFF000000u | (uint32_t)(i % 40) * 0x050301u);
	crossmod_window(px15, W, H, -8, -8, W, H, 15, out, pal);
	int most = 0;
	for (int i = 0; i < W * H; ++i) most = out[i] > most ? out[i] : most;
	CHECK(!out[0] && most == 15, "forty colours in fifteen, and nothing past the edge: %d", most);
}

/* its charged attack by the words of its script */
/* one with a saber's three slashes, a shield in a sheet past his own and sparks: each move an animation past MegaMan's, timed as the mod has it */
static void check_kit(const char *dir, const uint8_t *png, size_t n) {
	static const char *const his[] = { "BUSTER", "CBUSTER", "Z-SABER_1", "Z-SABER_2", "Z-SABER_3" }, *const more[] = { "SHIELD_START", "SHIELD_LOOP", "SHIELD_END", "SHIELD_THROW", "BOOMERANG" };
	static uint8_t base[BASE_AT + 40 * BASE_ANIMS];
	char text[8000];
	size_t len = (size_t)snprintf(text, sizeof text, "animation state=\"PLAYER_IDLE\"\nframe duration=\"0.1\" x=\"0\" y=\"0\" w=\"32\" h=\"32\" originx=\"16\" originy=\"28\"\n");
	for (int s = 0; s < 5; ++s) {
		len += (size_t)snprintf(text + len, sizeof text - len, "animation state=\"PLAYER_%s\"\n", his[s]);
		for (int i = 0; i < 8; ++i) len += (size_t)snprintf(text + len, sizeof text - len, "frame duration=\"3f\" x=\"%d\" y=\"0\" w=\"32\" h=\"32\" originx=\"16\" originy=\"28\"\n", i % 2 * 32);
	}
	text_write(dir, "fighter.animation", text);
	len = 0;
	for (int s = 0; s < 5; ++s) {
		len += (size_t)snprintf(text + len, sizeof text - len, "animation state=\"%s\"\n", more[s]);
		for (int i = 0; i < 6; ++i) len += (size_t)snprintf(text + len, sizeof text - len, "frame duration=\"2f\" x=\"%d\" y=\"0\" w=\"32\" h=\"32\" originx=\"16\" originy=\"28\"\n", i % 2 * 32);
	}
	Crossmod *m = crossmod_read(dir);
	CHECK(m && crossmod_combo(m) && !crossmod_shields(m) && m->chips == CROSSMOD_HELD_COMBO && m->charged == CROSSMOD_SHOT, "a saber's slashes for a held sword, his gun's shot for B, and no shield without its sheet");
	crossmod_free(m);
	file_write(dir, "EX_Skills.png", png, n);
	text_write(dir, "EX_Skills.animation", text);
	m = crossmod_read(dir);
	CHECK(m && crossmod_shields(m), "his shield in the sheet past his own");
	base_make(base, sizeof base);
	CrossmodSprite s = { 0 };
	CHECK(m && crossmod_sprite(m, base, sizeof base, 0x20000, &s), "his sprite with them made");
	if (s.data) {
		const CrossmodMove *saber = &s.moves[CROSSMOD_MOVE_SABER];
		for (int i = 0; i < CROSSMOD_MOVE_STRIKE; ++i) CHECK(s.moves[i].anim >= 64 && s.moves[i].anim < s.data[3], "move %d an animation past MegaMan's", i);
		CHECK(saber[0].time == 24 && saber[0].hit == 3 && saber[1].hit == 0 && saber[2].hit == 6 && saber[0].next == 15, "its times: %d, %d, %d", saber[0].time, saber[0].hit, saber[0].next);
		/* (the same picture in two states is in the sprite once) */
		CHECK(get32(s.data + 4 + get32(s.data + 4 + 4 * (size_t)saber[0].anim)) == get32(s.data + 4 + get32(s.data + 4 + 4 * (size_t)saber[1].anim)), "a picture drawn twice made once");
		free(s.data);
	}
	static const char *const thrown[] = { NULL, "BOOMERANG" }, *const none[] = { "NOT_THERE" };
	s = (CrossmodSprite){ 0 };
	CHECK(m && crossmod_effect(m, thrown, 2, 8, 0, 0x4000, &s) && s.data[3] == 2, "his shield in the air made");
	free(s.data);
	CHECK(m && !crossmod_effect(m, none, 1, 0, 0, 0x4000, &s) && !crossmod_effect(m, thrown, 2, 8, 0, 200, &s), "refused without its state, and past its room");
	crossmod_free(m);
}

/* one in the newer notation (no quotes, a state by its name alone), its files in names of the script's, its colours set by it,
 * with a charged attack of its own, what flies by it and who stands by him for it */
static void check_strike(const char *dir, const uint8_t *png, size_t n) {
	static uint8_t base[BASE_AT + 40 * BASE_ANIMS];
	static const struct { const char *word; CrossmodCharged charged; } of[] = { { "create_tornado(p)", CROSSMOD_TORNADO }, { "nothing(p)", CROSSMOD_SHOT } };
	char lua[700];
	file_write(dir, "sheet_x.png", png, n);
	text_write(dir, "fighter.animation", "animation \"CHARACTER_IDLE\"\nframe x=0 y=0 w=32 h=32 originx=16 originy=30 duration=6f\n"
		"animation \"CHARACTER_THROW\"\nframe x=32 y=0 w=32 h=32 originx=16 originy=30 duration=3f\nframe x=0 y=0 w=32 h=32 originx=16 originy=30 duration=3f\n"
		"animation \"NADO\"\nframe x=8 y=4 w=16 h=20 originx=8 originy=20 duration=2f\nframe x=40 y=4 w=16 h=20 originx=8 originy=20 duration=2f\n");
	remove_at(dir, "fighter.png");
	remove_at(dir, "EX_Skills.png");   /* (the last one's further sheet, read by its name) */
	remove_at(dir, "EX_Skills.animation");
	for (size_t i = 0; i < sizeof of / sizeof *of; ++i) {
		snprintf(lua, sizeof lua, "local art = Resources.load_texture(\"sheet_x.png\")\nlocal other = Resources.load_animation(\"none.animation\")\n"
			"function player_init(player)\n  player:set_texture(art)\n  player:load_animation(\"fighter.animation\")\n  player.charged_attack_func = function() return %s end\nend\n", of[i].word);
		text_write(dir, "entry.lua", lua);
		Crossmod *m = crossmod_read(dir);
		CHECK(m && m->nframes == 5 && m->frames[1].w == 32 && m->charged == of[i].charged, "strike %d: %d pictures, attack %d", (int)i, m ? m->nframes : -1, m ? (int)m->charged : -1);
		if (!m) continue;
		base_make(base, sizeof base);
		CrossmodSprite s = { 0 };
		CHECK(crossmod_sprite(m, base, sizeof base, 0x20000, &s), "his sprite made");
		CHECK(!s.data || (s.moves[CROSSMOD_MOVE_STRIKE].anim > 0) == (of[i].charged != CROSSMOD_SHOT), "his attack a move of his own: %d", s.moves[CROSSMOD_MOVE_STRIKE].anim);
		free(s.data);
		static const char *const flies[] = { NULL, "NADO", "NADO" };
		size_t plain = 0;
		for (int stays = 0; stays < 90; stays += 45) {
			s = (CrossmodSprite){ 0 };
			CHECK(crossmod_effect(m, flies, 3, 0, stays, 0x4000, &s) && s.data[3] == 3, "what leaves him made, %d", stays);
			/* (what stays has its pictures over again for as long) */
			CHECK(stays ? s.size > plain : s.size > 0, "%d and %d bytes", (int)plain, (int)s.size);
			plain = s.size;
			free(s.data);
		}
		crossmod_free(m);
	}
	for (CrossmodCharged c = CROSSMOD_TORNADO; c <= CROSSMOD_SHURIKEN; ++c) {
		const CrossmodStrike *s = crossmod_strike(c);
		CHECK(s && s->name && s->how && s->pose && s->at < s->ends && crossmod_strike_power(s, 5) > crossmod_strike_power(s, 1), "charged attack %d whole", (int)c);
	}
	CHECK(!crossmod_strike(CROSSMOD_SHOT), "MegaMan's shot is none of them");
	remove_at(dir, "sheet_x.png");
	file_write(dir, "fighter.png", png, n);
}

static void check_moves(void) {
	static const struct { CrossmodKind kind; const char *lua; CrossmodCharged charged; CrossmodHeld chips; int rate; } of[] = {
		{ CROSSMOD_BUSTER, NULL, CROSSMOD_SHOT, false },
		{ CROSSMOD_SWORD, "", CROSSMOD_SLASH, false },
		{ CROSSMOD_BUSTER, "p.charged_attack_func = function() return Buster.new(p, true, 10) end", CROSSMOD_SHOT, false },
		/* (a card kept in a name of the script's, and one kept that the charge does not use) */
		{ CROSSMOD_BUSTER, "local bub = from_package(\"a.Bubbler\")\np.charged_attack_func = function()\nbub.damage = 20\nreturn Action.from_card(p, bub) end", CROSSMOD_BUBBLER, false },
		{ CROSSMOD_BUSTER, "local bub = from_package(\"a.Bubbler\")\np.charged_attack_func = function() return Buster.new(p, true, bubble) end", CROSSMOD_SHOT, false },
		/* (its own damage an Attack, kept to 20) */
		{ CROSSMOD_BUSTER, "p.charged_attack_func = function()\nreturn Buster.new(p, true, math.min(6,p:attack_level())*16)\nend", CROSSMOD_SHOT, false, 16 },
		{ CROSSMOD_BUSTER, "p.charged_attack_func = function()\nreturn Buster.new(p, true, p:attack_level() * 900)\nend", CROSSMOD_SHOT, false, 20 },
		{ CROSSMOD_BUSTER, "p.charged_attack_func = function()\nreturn Buster.new(p, true, p:attack_level())\nend x = 2 * 30", CROSSMOD_SHOT, false },
		/* (what it does in a form it changes into is not his) */
		{ CROSSMOD_BUSTER, "require(\"a/sword.lua\") require(\"a/cannon.lua\") local dive = player:create_form()\n dive.charged_card_func = function(c) if Element.None or Element.Sword then end end", CROSSMOD_SHOT, false },
		{ CROSSMOD_BUSTER, "p.charged_attack_func = function()\n-- HelzRoln first\nx(\"Purin.Card.Class99.Hidden.014\") y(\"a.HelzRoln\") end", CROSSMOD_SHOOTING, false },
		{ CROSSMOD_BUSTER, "p.charged_attack_func = function() y(\"a.HelzRoln\") end", CROSSMOD_ROLLING, false },
		{ CROSSMOD_BUSTER, "p.charged_attack_func = function() end p.normal_attack_func = function() y(\"a.HelzRoln\") end", CROSSMOD_SHOT, false },
		{ CROSSMOD_BUSTER, "require(\"a/sword.lua\") require(\"a/cannon.lua\") p.charged_card_func = function(c) if Element.None or Element.Sword then end end", CROSSMOD_SHOT, CROSSMOD_HELD_CHIPS },
		/* (files of a mod's own, and one that stands beside a saber) */
		{ CROSSMOD_BUSTER, "local buster_shooting = require(\"attacks/buster_shooting.lua\")\np.charged_attack_func = function() return buster_shooting(p) end", CROSSMOD_SHOOTING, false },
		{ CROSSMOD_BUSTER, "local wave = require(\"./blightwave/entry.lua\")\np.charged_attack_func = function() return wave(p) end", CROSSMOD_WAVE, false },
		{ CROSSMOD_SWORD, "local helz = require(\"attacks/helz_rolling.lua\")\np.charged_card_func = function(c) if c.element == Element.None then return helz(p) end end", CROSSMOD_SLASH, CROSSMOD_HELD_ROLLING },
		{ CROSSMOD_BUSTER, "local helz = require(\"attacks/helz_rolling.lua\")\np.charged_card_func = function(c) if c.element == Element.None then return x(p) end end", CROSSMOD_SHOT, false },
		{ CROSSMOD_BUSTER, "p.charged_card_func = function(c) if Element.None or Element.Sword then end end", CROSSMOD_SHOT, false },
	};
	for (size_t i = 0; i < sizeof of / sizeof *of; ++i) {
		Crossmod m = { .kind = of[i].kind };
		crossmod_moves(&m, of[i].lua);
		CHECK(m.charged == of[i].charged && m.chips == of[i].chips && m.rate == of[i].rate, "script %d: attack %d, chips %d, rate %d", (int)i, m.charged, m.chips, m.rate);
	}
}

/* what stands in for MegaMan besides: his walk on the net (53 animations of BN6's, two pictures each), his portrait and
 * his emotion window's moods, each a sheet of its own beside the package */
static void check_field(const char *dir, const uint8_t *png, size_t n) {
	enum { ANIMS = 60, AT = 4 + 4 * ANIMS };
	static uint8_t base[AT + 40 * ANIMS];
	static const char *const ways[] = { "U", "UR", "R", "DR", "D", "DL", "L", "UL" };
	char text[4000];
	size_t len = 0;
	CrossmodSprite s = { 0 };
	CHECK(!crossmod_part(dir, CROSSMOD_WALK) && !crossmod_part(dir, CROSSMOD_TALK) && !crossmod_part(dir, CROSSMOD_MOODS), "none of them without its sheet");
	for (int i = 0; i < 16; ++i)
		len += (size_t)snprintf(text + len, sizeof text - len, "animation state=\"%s_%s\"\nframe x=\"%d\" y=\"0\" w=\"32\" h=\"33\" originx=\"16\" originy=\"28\" duration=\"0.1\"\n",
			i < 8 ? "IDLE" : "WALK", ways[i % 8], i / 8 * 32);
	file_write(dir, "overworld.png", png, n);
	text_write(dir, "overworld.animation", text);
	memset(base, 0, sizeof base);
	base[3] = ANIMS;
	for (int a = 0; a < ANIMS; ++a) {
		put32(base + 4 + 4 * a, (uint32_t)(AT - 4 + 40 * a));
		base[AT + 40 * a + 16] = base[AT + 40 * a + 36] = 4;
		base[AT + 40 * a + 38] = 0xC0;
	}
	Crossmod *m = crossmod_part(dir, CROSSMOD_WALK);
	/* (a picture that runs a row past its sheet is cut, not blank) */
	CHECK(m && m->nstates == 16 && m->frames[0].h == H, "his walk read");
	CHECK(m && crossmod_field(m, base, sizeof base, 0x10000, &s) && s.data[3] == ANIMS, "his sprite on the field made");
	if (s.data) {
		uint32_t still = get32(s.data + 4 + get32(s.data + 4)), walks = get32(s.data + 4 + get32(s.data + 4 + 4 * 8));
		CHECK(still != walks, "he stands and walks by pictures of their own");
		for (int a = 0; a < ANIMS; ++a) {
			size_t at = 4 + (size_t)get32(s.data + 4 + 4 * a);
			CHECK(at + 40 <= s.size && s.data[at + 16] == 4 && s.data[at + 38] == 0xC0 && 4 + (size_t)get32(s.data + at + 32) < s.size, "the field's animation %d keeps its times", a);
		}
		/* (coming: none of him, then him; going the other way round) */
		uint32_t in = 4 + get32(s.data + 4 + 4 * 25), out = 4 + get32(s.data + 4 + 4 * 33);
		CHECK(get32(s.data + in) == get32(s.data + out + 20) && get32(s.data + in + 20) == get32(s.data + out) && get32(s.data + in) != get32(s.data + out), "he comes and goes");
		free(s.data);
	}
	CHECK(m && !crossmod_field(m, base, sizeof base, 2000, &s) && !crossmod_field(m, base, 90, 0x10000, &s), "the field's refused past its room, and on a MegaMan cut short");
	crossmod_free(m);
	/* (one drawn between the grid's ways alone walks every way) */
	text_write(dir, "overworld.animation", "animation state=\"IDLE_DR\"\nframe x=\"0\" y=\"0\" w=\"32\" h=\"32\"\n\nanimation state=\"WALK_DR\"\nframe x=\"32\" y=\"0\" w=\"32\" h=\"32\"\n");
	m = crossmod_part(dir, CROSSMOD_WALK);
	s = (CrossmodSprite){ 0 };
	CHECK(m && crossmod_field(m, base, sizeof base, 0x10000, &s), "a walk drawn between the ways alone");
	/* (a run of its own past the room: his walk's pictures in its place) */
	const size_t room = s.size;
	free(s.data);
	crossmod_free(m);
	text_write(dir, "overworld.animation", "animation state=\"IDLE_DR\"\nframe x=\"0\" y=\"0\" w=\"32\" h=\"32\"\n\nanimation state=\"WALK_DR\"\nframe x=\"32\" y=\"0\" w=\"32\" h=\"32\"\n\n"
		"animation state=\"RUN_DR\"\nframe x=\"16\" y=\"0\" w=\"32\" h=\"32\"\n");
	m = crossmod_part(dir, CROSSMOD_WALK);
	s = (CrossmodSprite){ 0 };
	CHECK(m && crossmod_field(m, base, sizeof base, room, &s) && s.size == room, "a run past the room shown as his walk");
	free(s.data);
	crossmod_free(m);
}

static void check_portrait(const char *dir, const uint8_t *png, size_t n) {
	file_write(dir, "mug.png", png, n);
	text_write(dir, "mug.animation", "animation state=\"IDLE\"\nframe x=\"0\" y=\"0\" w=\"32\" h=\"32\"\n\nanimation state=\"TALK\"\nframe x=\"32\" y=\"0\" w=\"32\" h=\"32\"\n");
	Crossmod *m = crossmod_part(dir, CROSSMOD_TALK);
	CrossmodSprite s = { 0 };
	CHECK(m && crossmod_mug(m, 0x1000, &s) && s.data[3] == 1 && s.tiles >= 30 && s.tiles <= 54 && s.data[0] == s.tiles, "his portrait made: %d tiles", s.tiles);
	free(s.data);
	CHECK(m && !crossmod_mug(m, 900, &s), "the portrait refused past its room");
	crossmod_free(m);
	file_write(dir, "emotions.png", png, n);
	text_write(dir, "emotions.animation", "animation state=\"DEFAULT2\"\nframe x=\"0\" y=\"0\" w=\"44\" h=\"16\"\n\nanimation state=\"SYNCHRO\"\nframe x=\"0\" y=\"16\" w=\"44\" h=\"16\"\n");
	uint8_t tiles[CROSSMOD_FACE_BYTES], pal[0x20];
	m = crossmod_part(dir, CROSSMOD_MOODS);
	CHECK(m && crossmod_mood(m, "DEFAULT", tiles, pal) && crossmod_mood(m, "SYNCHRO", tiles, pal) && !crossmod_mood(m, "ANGER", tiles, pal), "the moods it has, and no other");
	crossmod_free(m);
}

/* one of OpenNetBattle's: no package.toml, older names, its arm in a swing apart */
static void check_onb(const char *roms, const char *dir, const uint8_t *png, size_t n) {
	char toml[300], path[300], found[300] = "";
	const char *name = strrchr(dir, '/') + 1;
	snprintf(toml, sizeof toml, "%s/package.toml", dir);
	remove(toml);
	snprintf(path, sizeof path, "%s/emotions.animation", dir);
	remove(path);
	text_write(dir, "entry.lua", "function package_init(package)\n  package:declare_package_id(\"made.up\")\nend\n");
	CHECK(!crossmod_there(dir), "OpenNetBattle's package of something else refused");
	file_write(dir, "fighter.png", png, n);
	file_write(dir, "emotions.png", png, n);
	text_write(dir, "entry.lua", "function package_init(package)\n  package:declare_package_id(\"made.up\")\n  package:set_emotions_texture_path(_modpath..\"emotions.png\")\nend\n\n"
		"function player_init(player)\n  -- player:set_name(\"Nobody\")\n  player:set_name(\"Old Blocky\")\n  player:set_health(1500)\n  player:set_element(Element.Aqua)\n"
		"  local base_texture = Engine.load_texture(_folderpath..\"fighter.png\")\n  local path = _folderpath..\"old.animation\"\n  player:set_animation(path)\n  player:set_texture(base_texture)\nend\n");
	text_write(dir, "old.animation", "animation state=\"PLAYER_IDLE\"\nframe duration=\"0.1\" x=\"0\" y=\"0\" w=\"32\" h=\"32\" originx=\"16\" originy=\"28\"\n"
		"animation state=\"PLAYER_SHOOTING\"\nframe duration=\"0.1\" x=\"0\" y=\"0\" w=\"32\" h=\"32\" originx=\"16\" originy=\"28\"\npoint label=\"Buster\" x=\"20\" y=\"10\"\n"
		"animation state=\"PLAYER_SWORD\"\nframe duration=\"0.1\" x=\"0\" y=\"0\" w=\"32\" h=\"32\" originx=\"16\" originy=\"28\"\npoint label=\"Hilt\" x=\"0\" y=\"0\"\n"
		"frame duration=\"0.1\" x=\"0\" y=\"0\" w=\"32\" h=\"32\" originx=\"16\" originy=\"28\"\npoint label=\"Hilt\" x=\"20\" y=\"9\"\n"
		"frame duration=\"0.1\" x=\"0\" y=\"0\" w=\"32\" h=\"32\" originx=\"16\" originy=\"28\"\npoint label=\"Hilt\" x=\"10\" y=\"5\"\n"
		"animation state=\"HILT\"\nframe duration=\"0.1\" x=\"32\" y=\"0\" w=\"8\" h=\"8\" originx=\"1\" originy=\"3\"\npoint label=\"endpoint\" x=\"7\" y=\"4\"\n");
	CHECK(crossmod_there(dir) && crossmod_find(roms, name, found, sizeof found), "OpenNetBattle's character found, by his script");
	Crossmod *m = crossmod_read(dir);
	CHECK(m && !strcmp(m->name, "Old Blocky") && m->kind == CROSSMOD_BUSTER && crossmod_state(m, "SHOOT"), "his name, and no saber in what every one of them has: %s", m ? m->name : "none");
	const CrossmodState *s = m ? crossmod_state(m, "SWING_HILT") : NULL;
	CHECK(s && s->n == 3, "his swing whole");
	if (s && s->n == 3) {
		const CrossmodFrame *f = &m->frames[s->first], *arm = crossmod_arm(m, f + 1);
		CHECK(!crossmod_arm(m, f) && arm && arm->x == 32 && arm->w == 8 && f[1].bx == 20 && f[1].by == 9, "his arm in his hand from the second picture on");
		CHECK(f[1].blade && f[1].ex == 26 && f[1].ey == 10 && crossmod_arm(m, f + 2) == arm && f[2].bx == 10, "the blade past its end, its last picture held");
	}
	crossmod_free(m);
	CrossmodTraits t;
	char buf[200];
	CHECK(crossmod_traits(dir, &t) && !strcmp(crossmod_traits_say(buf, sizeof buf, &t), "150 HP, Elec x2"), "his HP and element: %s", buf);
	m = crossmod_part(dir, CROSSMOD_MOODS);
	CHECK(m && m->nstates == 1 && crossmod_state(m, "DEFAULT"), "a low sheet is the one window");
	crossmod_free(m);
	snprintf(path, sizeof path, "%s/old.animation", dir);
	remove(path);
	static char text[ONB_MOODS_TEXT];
	onb_moods(43, 160, text);
	CHECK(strstr(text, "\"ANXIOUS\"\nframe x=\"0\" y=\"64\" w=\"43\" h=\"16\"") && strstr(text, "\"HAPPY\"\nframe x=\"0\" y=\"144\""), "all ten of them in their order");
}

/* the chips he charges by holding A and his special, by his script's words: the element and the time as he says them */
static void check_chips(void) {
#define ASKS(e, t) "p.calculate_card_charge_time_func = function(_, c)\nif c.element == " e " then\n" t "\nend\nend\n"
#define DOES(f) "p.charged_card_func = function(_, c)\n" f "\nend\n"
	static const struct { const char *lua, *name; int element, time; CrossmodSpecial special; } of[] = {
		{ ASKS("Element.Sword", "return 20") DOES("return step:wrap_action(a)"), "Chip, stepping up", 5, 20, CROSSMOD_NO_SPECIAL },
		{ ASKS("Element.Elec", "return 0") DOES("return make(\"FlashBomb\")"), "Flash bomb", 2, 60, CROSSMOD_NO_SPECIAL },
		{ "local CARD_CHARGE_TIME = 45\nplayer:increase_card_multiplier(1)\n" ASKS("Element.Fire", "return CARD_CHARGE_TIME") DOES("return Action.from_card(p, c)"), "Chip x2", 0, 45, CROSSMOD_NO_SPECIAL },
		/* (one that gives the card back as it is, one he has no picture for, and one that is a comment) */
		{ ASKS("Element.Sword", "return 20") DOES("return Action.from_card(p, c)"), "", 0, 0, CROSSMOD_NO_SPECIAL },
		{ ASKS("Element.Wind", "return 90") DOES("return create_tornado(p)"), "", 0, 0, CROSSMOD_NO_SPECIAL },
		{ ASKS("Element.Sword", "return 20") DOES("-- step:wrap_action(a)\n"), "", 0, 0, CROSSMOD_NO_SPECIAL },
		{ "player.special_attack_func = function() return create_antidamage(p) end", "", 0, 0, CROSSMOD_ANTIDMG },
		{ "player.special_attack_func = function() return shield_reflect(p) end", "", 0, 0, CROSSMOD_REFLECT },
		{ "create_antidamage(p)", "", 0, 0, CROSSMOD_NO_SPECIAL },
	};
	for (size_t i = 0; i < sizeof of / sizeof *of; ++i) {
		Crossmod m = { .kind = CROSSMOD_BUSTER };
		char how[40];
		crossmod_moves(&m, of[i].lua);
		CHECK(!strcmp(crossmod_hold_name(&m.holds), of[i].name) && m.holds.element == of[i].element && m.holds.time == of[i].time && m.special == of[i].special,
			"script %d: \"%s\" of element %d in %d, special %d", (int)i, crossmod_hold_name(&m.holds), m.holds.element, m.holds.time, (int)m.special);
		CHECK((m.chips == CROSSMOD_HELD_ELEMENT) == (of[i].name[0] != 0), "script %d: held %d", (int)i, (int)m.chips);
		if (!i) { crossmod_hold_how(&m.holds, how, sizeof how); CHECK(!strcmp(how, "HOLD SWORD CHIP"), "%s", how); }
	}
}

/* an encounter's package: a foe in a folder of its own, his pictures put together by his script, his ranks and what he does */
static void check_encounter(const char *dir, const uint8_t *png, size_t n) {
	static const char *const files[] = { "entry.lua", "Foe/entry.lua", "Foe/foe.png", "Foe/foe.animation", "Foe/gfx/stararrow.png", "Foe/gfx/stararrow.animation" };
	char foe[200], gfx[220], name[40];
	snprintf(foe, sizeof foe, "%s/Foe", dir);
	snprintf(gfx, sizeof gfx, "%s/gfx", foe);
	CHECK(!mkdir(foe, 0700) && !mkdir(gfx, 0700), "his folders");
	remove_at(dir, "entry.lua");
	text_write(dir, "entry.lua", "function package_requires_scripts()\n  Engine.define_character(\"made.up\", _modpath..\"Foe\")\nend\nfunction package_build(mob)\nend\n");
	text_write(foe, "entry.lua", "local sheet = Engine.load_texture(_modpath..\"foe.png\")\nlocal star = Engine.load_texture(_modpath..\"gfx/stararrow.png\")\n"
		"function package_init(self)\n  self:set_name(\"Star Foe\")\n  self:set_texture(sheet, true)\n  anim:load(_modpath..\"foe.animation\")\n"
		"  anim:set_state(\"IDLE\", {\n  {duration=10, state=\"IDLE_1\"},\n  {duration=4, state=\"IDLE_2\"},\n  })\n"
		"  if rank == Rank.V1 then\n    self:set_health(500)\n    self.damage = 20\n  elseif rank == Rank.SP then\n    self:set_health(1500)\n    self.damage = 100\n    end\n"
		"  create_stararrow(self)\nend\n");
	file_write(foe, "foe.png", png, n);
	file_write(foe, "gfx/stararrow.png", png, n);
#define FRAME "\"\nframe duration=\"0.1\" x=\"0\" y=\"0\" w=\"32\" h=\"32\" originx=\"16\" originy=\"28\"\n"
	text_write(foe, "foe.animation", "animation state=\"IDLE_1" FRAME "animation state=\"IDLE_2" FRAME "animation state=\"WARP_1" FRAME "animation state=\"FLINCH_1" FRAME "animation state=\"STARARROW" FRAME);
	text_write(foe, "gfx/stararrow.animation", "animation state=\"0" FRAME);
	crossmod_foe_name(dir, name, sizeof name);
	CHECK(crossmod_foe_there(dir) && !crossmod_there(dir) && !strcmp(name, "Star Foe"), "an encounter and no character: %s", name);
	static const int hp[] = { 500, 500, 500, 1500 }, hit[] = { 20, 20, 20, 100 };
	for (int r = 0; r < CROSSMOD_RANKS; ++r) {
		Crossmod *m = crossmod_foe_read(dir, (CrossmodRank)r);
		const CrossmodState *s = m ? crossmod_state(m, "IDLE") : NULL;
		CHECK(s && s->n == 2 && m->frames[s->first].time == 10 && m->frames[s->first + 1].time == 4 && crossmod_state(m, "HIT"), "rank %d: put together", r);
		CHECK(m && m->ranks[r].hp == hp[r] && m->ranks[r].hit == hit[r], "rank %d: HP %d, damage %d", r, m ? m->ranks[r].hp : 0, m ? m->ranks[r].hit : 0);
		CHECK(m && m->nboss >= 2 && m->boss[0] == CROSSMOD_STAR_ARROW && m->boss[m->nboss - 1] == CROSSMOD_WARP && crossmod_thing(m, "stararrow:0"), "rank %d: what he does, %d of them", r, m ? m->nboss : 0);
		crossmod_free(m);
	}
	remove_at(foe, "foe.png");
	CHECK(!crossmod_foe_read(dir, CROSSMOD_V1), "none without his pictures");
	for (size_t i = 0; i < sizeof files / sizeof *files; ++i) {
		char path[400];
		snprintf(path, sizeof path, "%s/%s", dir, files[i]);
		remove(path);
	}
	CHECK(!rmdir(gfx) && !rmdir(foe), "his folders gone");
}

int test_crossmod(void) {
	static uint8_t png[W * H * 4 + 1000];
	char roms[] = "/tmp/cw-crossmod-XXXXXX", crosses[100], dir[120];
	size_t n = png_make(png, 20);
	check_png(png, n);
	check_moves();
	check_chips();
	if (!mkdtemp(roms)) { CHECK(false, "a folder"); return failures; }
	snprintf(crosses, sizeof crosses, "%s/Crosses", roms);
	snprintf(dir, sizeof dir, "%s/Blocky", crosses);
	CHECK(!mkdir(crosses, 0700) && !mkdir(dir, 0700), "its folders");
	text_write(dir, "package.toml", "[package]\ncategory = \"mob\"\nname = \"Blocky\"\n");
	CHECK(!crossmod_there(dir) && !crossmod_read(dir), "a package that is no player refused");
	text_write(dir, "package.toml", "[package]\ncategory = \"player\"\nid = \"made.up\"\nname = \"Blocky\"\n");
	text_write(dir, "entry.lua", "function player_init(p)\n  p:load_animation(\"fighter.animation\")\nend\n");
	CHECK(!crossmod_read(dir), "one with no pictures refused");
	file_write(dir, "fighter.png", png, n);
	check_character(roms, dir, "SHOOT", CROSSMOD_BUSTER);
	check_arm(dir, true);
	check_arm(dir, false);
	check_swing(dir);
	check_cape(dir, png, n);
	check_tint();
	check_names();
	check_traits();
	check_face(43, false);
	check_face(47, true);
	check_empty_face();
	check_character(roms, dir, "SABER", CROSSMOD_SWORD);
	check_field(dir, png, n);
	check_portrait(dir, png, n);
	check_kit(dir, png, n);
	check_strike(dir, png, n);
	check_onb(roms, dir, png, n);
	check_encounter(dir, png, n);
	static const char *const files[] = { "EX_Skills.png", "EX_Skills.animation", "cape.png", "cape.animation", "overworld.png", "overworld.animation", "mug.png", "mug.animation", "emotions.png", "emotions.animation", "package.toml", "entry.lua", "fighter.png", "fighter.animation" };
	for (size_t i = 0; i < sizeof files / sizeof *files; ++i) {
		char path[300];
		snprintf(path, sizeof path, "%s/%s", dir, files[i]);
		remove(path);
	}
	rmdir(dir);
	rmdir(crosses);
	rmdir(roms);
	return failures;
}
