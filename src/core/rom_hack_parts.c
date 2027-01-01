/* rom_hack_parts.h. The hack changes its cartridge in place and puts what it
 * adds past the cartridge's 8 MB, which only its own code, tables and words
 * reach: what stands there stays, and a part is put back by the cartridge's
 * bytes in the places the hack's map gives it (RomHack.map). */
#include "rom_hack_parts.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rom.h"
#include "rom_file.h"
#include "rom_patch.h"

#define HEAD 0xB0

static unsigned wanted = HACK_ALL;

unsigned rom_hack_wanted(void) { return wanted; }

void rom_hack_want(HackPart part, bool on) { wanted = on ? wanted | 1u << part : wanted & ~(1u << part); }

const char *rom_hack_part_key(HackPart part) {
	static const char *const keys[HACK_PARTS] = { "addon_sprites", "addon_sounds", "addon_music", "addon_ui", "addon_enemies", "addon_chips", "addon_crosses" };
	return keys[part];
}

const RomHack *rom_hack_with(HackPart part) {
	return R.layout && R.layout->hack && R.layout->hack_parts & 1u << part ? R.layout->hack : NULL;
}

const RomHack *rom_hack_with_code(void) {
	return R.layout && R.layout->hack && R.layout->hack_parts & HACK_CODE ? R.layout->hack : NULL;
}

/* ---- the Crosses' rows ---- */

static uint8_t rows[2][ROM_HACK_ROWS_SIZE];
static bool rows_kept[2];

void rom_hack_rows_keep(const uint8_t *hack, const uint8_t *cartridge) {
	const uint8_t *of[2] = { hack, cartridge };
	for (int i = 0; i < 2; ++i)
		if ((rows_kept[i] = of[i] != NULL)) memcpy(rows[i], of[i] + ROM_HACK_ROWS, sizeof rows[i]);
}

const uint8_t *rom_hack_rows(bool cartridge) { return rows_kept[cartridge] ? rows[cartridge] : NULL; }

/* ---- the songs' table ---- */

#define SONG_ROW 8        /* a song's header, then its player's number twice */
#define SONGS 474
#define PLAYER_MUSIC 31

static uint32_t word_at(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void word_put(uint8_t *p, uint32_t v) { for (int i = 0; i < 4; ++i) p[i] = (uint8_t)(v >> 8 * i); }

/* The parts a row plays with, a bit each: a sound the hack's own code plays (RomHack.sounds) goes with any of its code */
static unsigned song_parts(const RomHack *hack, const uint8_t *row, int song) {
	for (const uint16_t *own = hack->sounds; *own; ++own)
		if (*own == song) return HACK_CODE;
	return 1u << (row[4] == PLAYER_MUSIC ? HACK_MUSIC : HACK_SOUNDS);
}

static void songs_back(uint8_t *at, const uint8_t *cartridge, const RomHack *hack, unsigned parts) {
	for (int s = 0; s < SONGS; ++s, at += SONG_ROW, cartridge += SONG_ROW)
		if (!(parts & song_parts(hack, at, s))) memcpy(at, cartridge, SONG_ROW);
}

/* ---- the sprites' lists ---- */

#define BUS 0x08000000u
#define COMPRESSED 0x80000000u
#define ANIMS_MOST 0x4000u   /* (far past the longest table of them) */

/* A list's sprite as it is read: its bytes from its animations' table on */
typedef struct { const uint8_t *p; size_t len; uint8_t *open; int n; } Sprite;

static uint32_t in_sprite(const Sprite *s, uint32_t at) { return s->len >= 4 && at <= s->len - 4 ? word_at(s->p + at) : ~0u; }

/* The sprite of the list's word at `at`: `n` its animations, as many as its
 * table of offsets has before the first thing one of them points at, 0 for no sprite */
static Sprite sprite_open(const uint8_t *rom, uint32_t at, const RomHack *hack) {
	Sprite s = { 0 };
	uint32_t word = word_at(rom + at), from = (word & ~COMPRESSED) - BUS, least = ANIMS_MOST;
	if (word == hack->sprite_none || from >= ROM_SIZE) return s;
	s.p = rom + from;
	s.len = ROM_SIZE - from;
	/* (compressed, a word of its length is ahead of its header) */
	if (word & COMPRESSED) s.p = s.open = lz77_decompress(rom + from, ROM_SIZE - from, &s.len);
	size_t head = s.open ? 8 : 4;
	if (!s.p || s.len <= head) return s;
	s.p += head;
	s.len -= head;
	for (; 4 * (uint32_t)s.n < least && 4 * (size_t)s.n + 4 <= s.len; ++s.n) {
		uint32_t off = in_sprite(&s, 4 * (uint32_t)s.n);
		if (off < least) least = off;
	}
	return s;
}

#define FRAME 20          /* a frame: its tiles, colours, small picture and objects, by offset, its frames shown, then its flags */
#define FRAME_FLAGS 18
#define FRAME_LAST 0xC0   /* (the last, or the last before it goes round) */
#define FRAMES_MOST 64
#define OBJECTS_MOST 128

/* Whether a frame has a pixel that is not clear: one in the first tiles of an object of its */
static bool frame_draws(const Sprite *s, uint32_t at) {
	uint32_t tiles = in_sprite(s, at), small = in_sprite(s, at + 8), lists = in_sprite(s, at + 12);
	uint32_t bytes = in_sprite(s, tiles), pick = small + in_sprite(s, small);
	if (bytes > s->len || tiles + 4 > s->len || pick >= s->len || lists > s->len) return false;
	uint32_t obj = lists + in_sprite(s, lists + 4u * s->p[pick]);
	for (int i = 0; i < OBJECTS_MOST && (size_t)obj + 5 <= s->len; ++i, obj += 5) {
		const uint8_t *o = s->p + obj;
		if (o[0] == 0xFF && o[1] == 0xFF) break;
		static const uint8_t area[3][4] = { { 1, 4, 16, 64 }, { 2, 4, 8, 32 }, { 2, 4, 8, 32 } };
		uint32_t first = o[0] * 32u, n = (o[4] & 3) < 3 ? area[o[4] & 3][o[3] & 3] * 32u : 0;
		for (uint32_t b = first; b < first + n && b < bytes && tiles + 4 + b < s->len; ++b)
			if (s->p[tiles + 4 + b]) return true;
	}
	return false;
}

static bool animation_draws(const Sprite *s, int i) {
	uint32_t at = in_sprite(s, 4 * (uint32_t)i);
	for (int f = 0; f < FRAMES_MOST && at < s->len && s->len - at >= FRAME; ++f, at += FRAME) {
		if (frame_draws(s, at)) return true;
		if (s->p[at + FRAME_FLAGS] & FRAME_LAST) break;
	}
	return false;
}

/* Whether `look` does for the code `other` was drawn for: no fewer
 * animations, and of those not one in eight blank where the other draws */
static bool sprite_fits(const uint8_t *look, const uint8_t *other, uint32_t at, const RomHack *hack, bool drawn) {
	Sprite l = sprite_open(look, at, hack), o = sprite_open(other, at, hack);
	bool fits = l.n >= o.n;
	int blank = 0;
	for (int i = 0; fits && drawn && i < o.n; ++i) blank += !animation_draws(&l, i) && animation_draws(&o, i);
	free(l.open);
	free(o.open);
	return fits && 8 * blank <= o.n;
}

static bool within(const RomHackRange *r, uint32_t at) {
	for (; r && r->end; ++r)
		if (at >= r->from && at < r->end) return true;
	return false;
}

/* The lists' words where the sprites and the code are not all one ROM's: `look`'s wherever the code of
 * `other` that asks for them is served by it. Where each game's code asks for one, the fuller does */
static void sprites_mix(uint8_t *data, const uint8_t *own, const uint8_t *cartridge, const RomHack *hack, unsigned parts) {
	bool sprites = parts & 1u << HACK_SPRITES, crosses = parts & 1u << HACK_CROSSES;
	bool code = sprites != !!(parts & 1u << HACK_ENEMIES) || sprites != !!(parts & 1u << HACK_CHIPS);
	const uint8_t *look = sprites ? own : cartridge, *other = sprites ? cartridge : own;
	for (uint32_t at = hack->sprites_first; at < hack->sprites_end; at += 4) {
		/* (whether a move of the ROM the look is not from asks for it) */
		bool asked = code || (crosses != sprites && within(hack->cross_sprites, at));
		bool armour = within(hack->cross_worn, at);
		bool fits = !asked || word_at(look + at) == word_at(other + at) || sprite_fits(look, other, at, hack, !armour);
		memcpy(data + at, (crosses && armour ? own : fits ? look : other) + at, 4);
	}
}

/* The animations of the sprite of the list's word at `at` */
static int animations(const uint8_t *rom, uint32_t at, const RomHack *hack) {
	Sprite s = sprite_open(rom, at, hack);
	free(s.open);
	return s.n;
}

/* Poses of the sprite of the list's word at `at` turned into its others, if it is the hack's own figure of him: laid out plain, with no fewer than `most` */
static void poses_turn(uint8_t *data, const uint8_t *hacks, uint32_t at, const RomHack *hack, int most) {
	uint32_t word = word_at(data + at), table = word - BUS + 4;
	if (word != word_at(hacks + at) || word & COMPRESSED || table >= ROM_SIZE - 4 * ANIMS_MOST || animations(hacks, at, hack) < most) return;
	for (const RomHackPose *p = hack->poses; p && p->by; ++p)
		if (p->pose < most && p->by < most) memcpy(data + table + 4 * p->pose, hacks + table + 4 * p->by, 4);
}

/* The cartridge's Crosses on the hack's figures: MegaMan's body, the first
 * of the lists, and each Cross's own over it, whose later poses are other ones */
static void poses_mix(uint8_t *data, const uint8_t *hacks, const RomHack *hack) {
	int most = animations(hacks, hack->sprites_first, hack);
	poses_turn(data, hacks, hack->sprites_first, hack, most);
	for (const RomHackRange *w = hack->cross_worn; w && w->end; ++w)
		for (uint32_t at = w->from; at < w->end; at += 4) poses_turn(data, hacks, at, hack, most);
}

/* ---- the Navis its chips call up ---- */

#define NAVIS_REF 0x031CCCu       /* the word naming the sprites' list 2, the Navis' */
#define NAVIS 23                  /* ... its entries */
#define SPARE_REF 0x031CE8u       /* ... naming the last, 9: the one list with blank entries that nothing of ours moves, grows or fills */
#define SPARE_OFFSET 0x24u        /* ... as the sprite load is given it */
#define MOVS_R0 0x2000u           /* movs r0,#, r1's and r2's 0x100 past each */
#define NAVIS_OFFSET 8u           /* list 2 as the sprite load is given it */

/* A Navi chip's routine, by the chip's subfamily from 1 on: where it loads his sprite (r1 the list, r2 his number), and
 * where it unpacks a packed one before (r0 the list, r1 the number), 0 where it does not; the type his object is */
static const struct { uint32_t list, number, unpack; uint8_t type; } chip_navis[] = {
	{ 0x0C3F84, 0x0C3F86, 0, 0x3C }, { 0x0BA916, 0x0BA918, 0, 0x07 }, { 0x0BAB56, 0x0BAB58, 0, 0x08 }, { 0x0BB7E2, 0x0BB7E4, 0, 0x0D },
	{ 0x0BCEA6, 0x0BCEA8, 0, 0x15 }, { 0x0BD1B2, 0x0BD1B4, 0, 0x16 }, { 0x0BAD5A, 0x0BAD5C, 0, 0x09 }, { 0x0BB05E, 0x0BB060, 0, 0x0A },
	{ 0x0BB4B2, 0x0BB4B4, 0, 0x0C }, { 0x0BD436, 0x0BD438, 0, 0x17 }, { 0x0BD7AA, 0x0BD7AC, 0, 0x18 }, { 0x0BA746, 0x0BA748, 0x0BA73E, 0x06 },
	{ 0x0BB266, 0x0BB268, 0x0BB25E, 0x0B }, { 0x0BBC0A, 0x0BBC0C, 0x0BBC02, 0x0E }, { 0x0BBFAE, 0x0BBFB0, 0x0BBFA6, 0x0F }, { 0x0BC332, 0x0BC334, 0x0BC32A, 0x10 },
	{ 0x0B9AAC, 0x0B9AAE, 0x0B9AA2, 0x01 } };

static bool moves(const uint8_t *rom, uint32_t at, uint32_t reg) { return ((uint32_t)rom[at] | (uint32_t)rom[at + 1] << 8) >> 8 == (MOVS_R0 + 0x100 * reg) >> 8; }

/* The next entry from `*i` on of the list at `list` with no sprite in any of the three: -1 none */
static int spare_entry(const uint8_t *data, const uint8_t *own, const uint8_t *cartridge, const RomHack *hack, uint32_t list, int *i) {
	for (uint32_t at; *i < 256 && (at = list + 4 * (uint32_t)*i) < hack->sprites_end;) {
		int k = (*i)++;
		if (word_at(data + at) == hack->sprite_none && word_at(own + at) == hack->sprite_none && word_at(cartridge + at) == hack->sprite_none) return k;
	}
	return -1;
}

/* ... and what he brings with him (DiveMan's ring of water, ElementMan's rods): the number of list 2 it asks for and
 * the entry it has instead, in the last ROM mixed, 0 none */
static struct { uint8_t number, entry; } brought[sizeof chip_navis / sizeof *chip_navis];

/* `word` in an entry of its own in `data`, by its number: 0 where none is left */
static uint8_t entry_of(uint8_t *data, const uint8_t *own, const uint8_t *cartridge, const RomHack *hack, uint32_t word, int *next) {
	const uint32_t spare = word_at(cartridge + SPARE_REF) - BUS;
	int entry = spare_entry(data, own, cartridge, hack, spare, next);
	if (entry < 0) return 0;
	word_put(data + spare + 4u * (uint32_t)entry, word);
	return (uint8_t)entry;
}

/* Whether chip Navi `i`'s code is there to be turned to another entry, in the mix and the chips' game */
static bool chip_navi_known(const uint8_t *data, const uint8_t *chips, size_t i) {
	const uint32_t at = chip_navis[i].list, unpack = chip_navis[i].unpack;
	if (!moves(data, chip_navis[i].number, 2) || !moves(chips, chip_navis[i].number, 2) || !moves(data, at, 1) || data[at] != NAVIS_OFFSET) return false;
	return !unpack || (moves(data, unpack, 0) && moves(data, unpack + 2, 1));
}

/* ... turned to entry `entry` of list 9. What the boss's code throws is drawn from the old one, unpacked as it was where
 * the new is not `packed` */
static void chip_navi_turn(uint8_t *data, size_t i, uint8_t entry, bool packed) {
	data[chip_navis[i].list] = SPARE_OFFSET;
	data[chip_navis[i].number] = entry;
	if (packed) { data[chip_navis[i].unpack] = SPARE_OFFSET; data[chip_navis[i].unpack + 2] = entry; }
}

/* A Navi chip and the boss of his number draw one entry of list 2, and the
 * code that calls him up is the hack's with its Enemies or its Chips, its
 * number too. So with one of the two alone the hack's Cancer chip was the
 * cartridge's DiveMan, whose boss needs more poses than Cancer has, and the
 * cartridge's GroundMan chip another Navi. Each such chip has an entry of its
 * own: the Navi of the game the chips are of, dressed as Sprites says where
 * that fits and both games' chip calls up one number. What he brings is the
 * same object as the boss's, so only its load can tell them apart
 * (hack_chip_navis.h) */
static void chip_navis_mix(uint8_t *data, const uint8_t *own, const uint8_t *cartridge, const RomHack *hack, unsigned parts) {
	const uint8_t *chips = parts & 1u << HACK_CHIPS ? own : cartridge, *look = parts & 1u << HACK_SPRITES ? own : cartridge;
	const uint32_t list = word_at(cartridge + NAVIS_REF) - BUS, spare = word_at(cartridge + SPARE_REF) - BUS;
	int next = 1;
	if (list < hack->sprites_first || list >= hack->sprites_end || spare < hack->sprites_first || spare >= hack->sprites_end) return;
	for (size_t i = 0; i < sizeof chip_navis / sizeof *chip_navis; ++i) {
		if (!chip_navi_known(data, chips, i) || chips[chip_navis[i].number] >= NAVIS) continue;
		const uint32_t number = chip_navis[i].number;
		const uint8_t his = chips[number], asked = cartridge[number];
		const bool dressed = look != chips && own[number] == asked && sprite_fits(look, chips, list + 4u * his, hack, true);
		const uint32_t navi = word_at((dressed ? look : chips) + list + 4u * his), with = word_at(chips + list + 4u * asked);
		const bool packed = navi & COMPRESSED, there = data[number] < NAVIS && word_at(data + list + 4u * data[number]) == navi;
		uint8_t entry = there || (packed && !chip_navis[i].unpack) ? 0 : entry_of(data, own, cartridge, hack, navi, &next);
		if (entry) chip_navi_turn(data, i, entry, packed);
		/* (the objects are by the cartridge's code, which the hack leaves: they ask for its Navi's number) */
		if (his != asked) entry = with & COMPRESSED || with == word_at(data + list + 4u * asked) ? 0 : entry_of(data, own, cartridge, hack, with, &next);
		if (entry) { brought[i].number = asked; brought[i].entry = entry; }
	}
}

int rom_hack_chip_navi(int type, int number) {
	for (size_t i = 0; i < sizeof chip_navis / sizeof *chip_navis; ++i)
		if (chip_navis[i].type == type) return brought[i].entry && brought[i].number == number ? brought[i].entry : -1;
	return -1;
}

/* ---- the attacks its Crosses strike with ---- */

#define ATTACKS_REF 0x0117D4u     /* MegaMan's attacks by number: a routine each, 148 */
#define ATTACKS 148
#define CHIP_WRITE 0x0126EAu      /* an attack's variables from chip record r0, its family back in r0 */
#define CHIPS_AT 0x021DA8u
#define CHIP_SIZE 0x2Cu
#define CHIP_COUNT 411
#define ATTACK_SIZE 0x40u         /* one here: its jump, its record, its number */
#define WRITE_SIZE 0x40u
#define STRIKE 0x0126E4u          /* CHIP_WRITE's first entry, for a chip picked: the player's one, and every enemy's by number */
#define STRIKE_POOL 0x0126F0u     /* (its third, which nothing calls: room for an address) */
#define STRIKES_FROM 0x3000u      /* past the attacks: an entry for enemies, then their records */
#define SHOTS_FROM 0x7800u        /* ... then the charged shots */
#define SHOTS_SIZE 0x400u

/* Where code and data of the mix's own go: past the hack's file, 0 with no room there */
static uint32_t room_at(const RomHack *hack) {
	uint32_t base = ((uint32_t)hack->size + 0xFFFu) & ~0xFFFu;
	return base >= GBA_ROM_SIZE && base + SHOTS_FROM + SHOTS_SIZE <= ROM_SIZE ? base : 0;
}

static uint32_t half_at(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8; }
static void half_put(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }

/* The record routine `at` strikes with where that is all it does (push {lr}; r0 the record; bl CHIP_WRITE; pop {pc}), else -1 */
static int attack_record(const uint8_t *data, uint32_t at) {
	if (at >= GBA_ROM_SIZE - 10 || half_at(data + at) != 0xB500 || half_at(data + at + 8) != 0xBD00) return -1;
	uint32_t load = half_at(data + at + 2), high = half_at(data + at + 4), low = half_at(data + at + 6);
	if (high >> 11 != 0x1E || low >> 11 != 0x1F || at + 8 + ((high & 0x7FF) << 12 | (low & 0x7FF) << 1) != CHIP_WRITE) return -1;
	uint32_t id = load >> 8 == 0x20 ? load & 0xFF : load >> 8 == 0x48 ? word_at(data + ((at + 6) & ~3u) + 4 * (load & 0xFF)) : CHIP_COUNT;
	return id < CHIP_COUNT ? (int)id : -1;
}

/* Its Crosses without its Chips: a charged shot is a chip's record, by
 * number, which on the cartridge is another attack (its ice cube for
 * Cancer's bubble). Each strikes with a copy of the hack's own, past the
 * hack's file, by a routine that writes what CHIP_WRITE does of a record given by address */
static void attacks_mix(uint8_t *data, const uint8_t *own, const RomHack *hack) {
	static const uint16_t write[] = {
		0xB550, 0x1C06,           /* push {r4,r6,lr}; adds r6,r0,#0 */
		0x8DB0, 0x82B8,           /* the record's number to the attack's +0x14 */
		0x6931, 0x60F9,           /* +0x10 to +0xC */
		0x8B70, 0x7AB1, 0x0409, 0x1809, 0x60B9,   /* its damage and +0xA above it to +8 */
		0x7D31, 0x7179,           /* +0x14 to +5 */
		0x2100, 0x80F9, 0x7139,   /* +6 and +4 clear */
		0x7B31, 0x70F9,           /* +0xC to +3 */
		0x7931, 0x79B2, 0x4803, 0x5C80, 0x4301, 0x70B9,   /* +4 with its element's bit to +2 */
		0x7AF0, 0xBD50,           /* its family; pop {r4,r6,pc} */
		0x46C0, 0x46C0 };         /* (to a word: the elements' bits') */
	uint32_t base = room_at(hack), to = base + WRITE_SIZE;
	_Static_assert(WRITE_SIZE + ATTACKS * ATTACK_SIZE <= STRIKES_FROM, "the attacks end before the enemies' records");
	if (!base) return;
	for (size_t i = 0; i < sizeof write / sizeof *write; ++i) half_put(data + base + 2 * i, write[i]);
	word_put(data + base + sizeof write, 0x080129E4u);
	for (int i = 0; i < ATTACKS; ++i) {
		int id = attack_record(data, (word_at(data + ATTACKS_REF + 4 * i) & ~1u) - BUS);
		const uint8_t *record = own + CHIPS_AT + CHIP_SIZE * (uint32_t)(id < 0 ? 0 : id);
		if (id < 0 || !memcmp(record, data + (record - own), CHIP_SIZE)) continue;
		/* ldr r0,=the record; ldr r3,=the routine; bx r3 */
		half_put(data + to, 0x4801);
		half_put(data + to + 2, 0x4B02);
		half_put(data + to + 4, 0x4718);
		half_put(data + to + 6, 0x46C0);
		word_put(data + to + 8, BUS + to + 16);
		word_put(data + to + 12, BUS + base + 1);
		memcpy(data + to + 16, record, CHIP_SIZE);
		half_put(data + to + 16 + CHIP_SIZE, (uint32_t)id);
		word_put(data + ATTACKS_REF + 4 * i, BUS + to + 1);
		to += ATTACK_SIZE;
	}
}

/* Its Crosses against the cartridge's enemies, whom its charged shots were
 * not made for: each charged shot as it is, then its damage set again, by the
 * Attack as the cartridge's Crosses' are (0x08012642) */
static void shots_mix(uint8_t *data, const RomHack *hack) {
	static const uint16_t shot[] = {
		0xB500, 0x4B06, 0xF000, 0xF809,   /* push {lr}; the attack it was */
		0xB401, 0x2000, 0x2100,           /* push {r0}: its family; movs r0,#the base; movs r1,#an Attack's */
		0x4B04, 0xF000, 0xF803, 0x8138,   /* r0 and r1 an Attack, to the attack's +8 */
		0xBC01, 0xBD00,                   /* pop {r0}; pop {pc} */
		0x4718 };                         /* bx r3 (then the two) */
	enum { SHOT = sizeof shot + 8, BASE = 5, EACH = 6 };
	_Static_assert(STRIKES_FROM + 0x100u + CHIP_COUNT * CHIP_SIZE <= SHOTS_FROM, "the enemies' records end before the shots");
	uint32_t base = room_at(hack), to = base + SHOTS_FROM;
	for (const RomHackShot *s = hack->shots; base && s && s->power && to + SHOT <= base + SHOTS_FROM + SHOTS_SIZE; ++s, to += SHOT) {
		uint8_t *at = data + ATTACKS_REF + 4u * s->power;
		for (size_t i = 0; i < sizeof shot / sizeof *shot; ++i)
			half_put(data + to + 2 * i, shot[i] | (i == BASE ? s->base : i == EACH ? s->each : 0u));
		memcpy(data + to + sizeof shot, at, 4);
		word_put(data + to + sizeof shot + 4, 0x08012643u);
		word_put(at, BUS + to + 1);
	}
}

/* Enemies of one ROM beside the other's chips: many a Navi strikes with a
 * chip by number, through STRIKE. It asks who calls there (no enemy's code is
 * below 1 MB, the player's is), and an enemy's number is looked up in the
 * records of the ROM `from` it came from */
static void strikes_mix(uint8_t *data, const uint8_t *from, const RomHack *hack) {
	static const uint16_t strike[] = {
		0xB5D0, 0x2401,           /* push {r4,r6,r7,lr}; movs r4,#1 */
		0x4673, 0x0D1B, 0x2B81,   /* the caller's megabyte */
		0xD201, 0x4B0B, 0x4718,   /* the player's: on as it was */
		0x82B8, 0x212C, 0x4341, 0x4E0A, 0x1876,   /* the number to the attack's +0x14, r6 its record */
		0x6931, 0x60F9,           /* +0x10 to +0xC */
		0x8B70, 0x22FA, 0x0092, 0x4290, 0xDB07,   /* its damage, */
		0x1A80, 0x0080, 0x4A05, 0x5812,           /* ... from 1000 on a routine that says it */
		0x8AB8, 0x7DA9, 0x46FE, 0x4710,
		0x4B03, 0x4718 }; /* the rest as it was */
	uint32_t base = room_at(hack), at = base + STRIKES_FROM, records = at + 0x100u;
	static const uint16_t is[] = { 0xB5D0, 0x2401 };
	if (!base || half_at(data + STRIKE) != is[0] || half_at(data + STRIKE + 2) != is[1]) return;
	const uint32_t pool[] = { 0x080126F7u, BUS + records, 0x080109DCu, 0x0801270Bu };
	for (size_t i = 0; i < sizeof strike / sizeof *strike; ++i) half_put(data + at + 2 * i, strike[i]);
	for (size_t i = 0; i < sizeof pool / sizeof *pool; ++i) word_put(data + at + sizeof strike + 4 * i, pool[i]);
	memcpy(data + records, from + CHIPS_AT, CHIP_COUNT * CHIP_SIZE);
	/* ldr r3,=the entry; bx r3 */
	half_put(data + STRIKE, 0x4B02);
	half_put(data + STRIKE + 2, 0x4718);
	word_put(data + STRIKE_POOL, BUS + at + 1);
}

bool rom_hack_mix(uint8_t *data, const uint8_t *cartridge, const RomHack *hack, unsigned parts) {
	const unsigned drawn = 1u << HACK_SPRITES | HACK_CODE;
	bool sprites_on = parts & 1u << HACK_SPRITES, crosses = parts & 1u << HACK_CROSSES;
	uint8_t *own = NULL;
	if ((parts & drawn) != 0 && (parts & drawn) != drawn) {
		if (!(own = malloc(ROM_SIZE))) return false;
		memcpy(own, data, ROM_SIZE);
	}
	uint32_t from = 0;
	for (const RomHackSpan *s = hack->map; s->end; from = s++->end) {
		if (s->parts == HACK_SPAN_SONGS) songs_back(data + from, cartridge + from, hack, parts);
		else if (s->parts != HACK_SPAN_ALWAYS && !(parts & s->parts)) memcpy(data + from, cartridge + from, s->end - from);
	}
	if (own) sprites_mix(data, own, cartridge, hack, parts);
	if (own && sprites_on && !crosses) poses_mix(data, own, hack);
	if (own && crosses && !(parts & 1u << HACK_CHIPS)) attacks_mix(data, own, hack);
	bool enemies = parts & 1u << HACK_ENEMIES;
	if (own && crosses && !enemies) shots_mix(data, hack);
	memset(brought, 0, sizeof brought);
	if (own && enemies != !!(parts & 1u << HACK_CHIPS)) {
		strikes_mix(data, enemies ? own : cartridge, hack);
		chip_navis_mix(data, own, cartridge, hack, parts);
	}
	free(own);
	return true;
}

/* ---- the codes its chips are given in ---- */

/* The hacks gave chips other codes and left the cartridge's in the lists that
 * give them: GiveChips files a code a chip has none of under its first, so the
 * RESULT, a shop or a trader named one code and the Folder another. */
#define CODES 4
#define DROPS_AT 0x0AC718u        /* BN6_DROP_ROWS, 20 rewards an enemy */
#define DROPS (0x191 * 20)
#define SHOPS_AT 0x047D70u        /* BN6_SHOP_INIT, the Chip Order last: 8 bytes an entry, a kind (2 a chip), its chip at +2, its code at +4 */
#define SHOP_ENTRIES (0x90 + 0x140)
#define TRADERS_AT 0x04CDE0u      /* BN6_TRADER_POOLS: five of 12 bytes, a list at +4, 6 bytes a chip: its number, its codes */
#define FOLDERS_AT 0x0213ACu      /* BN6_PRESET_FOLDERS, and BN6_PRESET_FOLDERS2 */
#define FOLDERS2_AT 0x02158Cu
#define FOLDER_CHIPS 30
#define CHIP_MASK 0x1FFu          /* a reward's and a folder's chip, its code over it (chip_entry.h's nine bits) */

static const uint8_t *codes_of(const uint8_t *data, uint32_t id) { return data + CHIPS_AT + id * CHIP_SIZE; }

/* chip `id` in `code` as GiveChips files it */
static uint32_t filed(const uint8_t *data, uint32_t id, uint32_t code) {
	return !id || id >= CHIP_COUNT || memchr(codes_of(data, id), (int)code, CODES) ? code : codes_of(data, id)[0];
}

static int entries_filed(uint8_t *data, uint32_t at, int n) {
	int set = 0;
	for (uint8_t *p = data + at; n-- > 0; p += 2) {
		uint32_t v = half_at(p), id = v & CHIP_MASK, code = v >> 9;
		if (v >> 14 || filed(data, id, code) == code) continue;
		half_put(p, id | filed(data, id, code) << 9);
		++set;
	}
	return set;
}

/* a trader's codes of a chip: each it lacks as its record's in that place,
 * once (the cartridge's lists leave some chips' * out: let be) */
static bool prize_filed(const uint8_t *data, uint32_t id, uint8_t codes[CODES]) {
	uint8_t out[CODES];
	int n = 0;
	memset(out, 0xFF, sizeof out);
	for (int k = 0; k < CODES && codes[k] != 0xFF; ++k) {
		uint8_t c = memchr(codes_of(data, id), codes[k], CODES) ? codes[k] : codes_of(data, id)[k];
		if (c != 0xFF && !memchr(out, c, CODES)) out[n++] = c;
	}
	if (!n || !memcmp(out, codes, CODES)) return false;
	memcpy(codes, out, CODES);
	return true;
}

static int traders_filed(uint8_t *data) {
	int set = 0;
	for (uint32_t pool = TRADERS_AT; pool < TRADERS_AT + 5 * 12; pool += 12) {
		uint32_t at = word_at(data + pool + 4) - BUS;
		for (; at < GBA_ROM_SIZE - 8 && half_at(data + at); at += 6) {
			uint32_t id = half_at(data + at);
			set += id < CHIP_COUNT && prize_filed(data, id, data + at + 2);
		}
	}
	return set;
}

int rom_hack_codes(uint8_t *data) {
	int set = entries_filed(data, DROPS_AT, DROPS) + traders_filed(data);
	set += entries_filed(data, FOLDERS_AT, 2 * FOLDER_CHIPS) + entries_filed(data, FOLDERS2_AT, 4 * FOLDER_CHIPS);
	for (uint8_t *p = data + SHOPS_AT; p < data + SHOPS_AT + 8 * SHOP_ENTRIES; p += 8) {
		if (p[0] != 2) continue;
		uint32_t code = filed(data, half_at(p + 2), p[4]);
		set += code != p[4];
		p[4] = (uint8_t)code;
	}
	return set;
}

/* ---- the folder ---- */

static unsigned bit_of(const RomHack *hack) {
	for (int i = 0; hack && rom_hack_at(i); ++i)
		if (rom_hack_at(i) == hack) return 1u << i;
	return 0;
}

/* `take` on each of the files beside `beside` that may be a ROM, and the
 * patches in the folders there, until it is done */
static void files_beside(const char *beside, bool (*take)(const char *path, void *user), void *user) {
	char dir[1024], path[1300];
	rom_patch_home(beside, dir, sizeof dir);
	DIR *d = opendir(dir);
	struct dirent *e;
	bool done = false;
	while (d && !done && (e = readdir(d))) {
		if (e->d_name[0] == '.' || !rom_file_ours(e->d_name)) continue;
		snprintf(path, sizeof path, "%s%s", dir, e->d_name);
		done = take(path, user);
	}
	if (d) closedir(d);
	if (!done) rom_patch_each(dir, take, user);
}

/* The known hack the file is, NULL for another; its header in `head` where it has one */
static const RomHack *hack_at(const char *path, uint8_t head[HEAD], long *size) {
	*size = rom_file_head(path, head, HEAD);
	return *size < HEAD ? NULL : rom_patch_hack(path, head, *size);
}

static bool looked(const char *path, void *user) {
	HackFound *f = user;
	uint8_t head[HEAD];
	long size;
	const RomHack *hack = hack_at(path, head, &size);
	if (hack) f->hacks |= bit_of(hack);
	else if (size == GBA_ROM_SIZE && !memcmp(rom_code(head), rom_hack_at(0)->code, 4)) f->cartridge = true;
	return false;
}

HackFound rom_hack_look(const char *rom_dir) {
	HackFound f = { R.layout ? bit_of(R.layout->hack) : 0, R.layout && !R.layout->hack && R.version == ROM_BN6_GREGAR_US };
	char in[1024];
	if (!rom_hack_at(0)) return f;
	files_beside(R.path, looked, &f);
	if (!rom_dir[0]) return f;
	snprintf(in, sizeof in, "%s/", rom_dir);
	files_beside(in, looked, &f);
	return f;
}

/* ---- the other version ---- */

/* (from Beast Out's button's picture to its card's letters: rom_hack_parts.h) */
#define TWIN_FIRST 0x6E5900u
#define TWIN_END 0x72B000u
static uint8_t *twin;
static bool unified_wanted, unified;

bool rom_hack_unified_wanted(void) { return unified_wanted; }

void rom_hack_unified_want(bool on) { unified_wanted = on; }

bool rom_hack_unified(void) { return unified && twin; }

static bool twin_took(const char *path, void *user) {
	const RomHack *want = user;
	uint8_t head[HEAD];
	char hex[41];
	long size;
	if (hack_at(path, head, &size) != want) return false;
	uint8_t *whole = malloc(want->size);
	if (whole && rom_file_read(path, whole, want->size)) {
		sha1_hex(whole, want->size, hex);
		if (!strcmp(hex, want->sha1) && (twin = malloc(TWIN_END - TWIN_FIRST))) memcpy(twin, whole + TWIN_FIRST, TWIN_END - TWIN_FIRST);
	}
	free(whole);
	return twin != NULL;
}

void rom_hack_twin_read(const char *path, const RomHack *hack) {
	free(twin);
	twin = NULL;
	unified = unified_wanted;
	const RomHack *other = rom_hack_twin(hack);
	if (!other) return;
	files_beside(path, twin_took, (void *)(uintptr_t)other);
	printf("rom: %s\n", twin ? "the hack's other version is beside it" : "no other version of the hack beside it");
}

bool rom_hack_twin_read_in(void) { return twin != NULL; }

const uint8_t *rom_hack_twin_at(uint32_t at, size_t n) {
	return twin && at >= TWIN_FIRST && at <= TWIN_END && n <= TWIN_END - at ? twin + (at - TWIN_FIRST) : NULL;
}
