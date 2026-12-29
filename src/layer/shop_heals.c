/* One heal per Net Dealer and one at AsterLand per act. The purchase
 * itself, zenny and inventory limits stay with BN6. Its shop entries in
 * the checkpoint remember the sale, just as they do for a chip. Their
 * prices follow the player's choice while the shop is open (assist.h). */
#include "shop.h"

#include "assist.h"
#include "bn6.h"
#include "economy.h"
#include "emu.h"
#include "rom.h"
#include "run.h"

const char *shop_heal_name(int id) {
	switch (id) {
	case SUB_MINI_ENERGY: return "Heal25%";
	case SUB_HALF_ENERGY: return "Heal50%";
	/* (a Japanese BN6's SubChip rows hold seven letters, the USA build's eight) */
	case SUB_FULL_ENERGY: return rom_bn6_japanese() ? "HealMAX" : "Heal100%";
	default: return NULL;
	}
}

/* Like HPMemory, a temporarily hidden half keeps its stock in byte 5.
 * Only an empty row without that marker means a sale. */
#define HELD 5

static uint32_t heals(int shop, uint32_t rows[3]) {
	uint32_t data = emu_read32(BN6_TOOLKIT + BN6_TOOLKIT_SHOP_DATA);
	if (data < BN6_EWRAM || data >= BN6_EWRAM_END) return 0;
	uint32_t desc = BN6_SHOP_DESCS + (uint32_t)shop * 16;
	uint32_t at = data + emu_read32(desc + 8), slots = emu_read32(desc + 12), n = 0;
	for (uint32_t i = 0; i < slots && n < 3; ++i, at += BN6_SHOP_ENTRY)
		if (emu_read8(at) == BN6_SHOP_KIND_ITEM && shop_heal_name(emu_read16(at + 2))) rows[n++] = at;
	return n;
}

bool shop_dealer_has_heal(void) {
	uint32_t rows[3], n = heals(SHOP_DEALER, rows);
	for (uint32_t i = 0; i < n; ++i)
		if (emu_read8(rows[i] + 1)) return true;
	return false;
}

void shop_home_new_act(void) {
	uint32_t rows[3], n = heals(SHOP_SUBS_HOME, rows);
	for (uint32_t i = 0; i < n; ++i) {
		emu_write8(rows[i] + 1, 1);
		emu_write8(rows[i] + HELD, 0);
	}
}

/* A heal's price as the shop's stock has it: threat 3's half again is the
 * dealers' alone (shop_dealer_stock, shop_home_subs) */
static int price(int shop, int id, bool flat) {
	int p = shop_heal_price(id, run.depth, flat);
	return shop == SHOP_DEALER ? econ_retail(p, run.threat) : p;
}

/* The price of the entry at `e` turned to the player's choice, where the
 * stock was made by the other one */
static void price_in_step(int shop, uint32_t e) {
	int id = emu_read16(e + 2), has = emu_read16(e + 6);
	bool flat = assist_now(ASSIST_PRICES) == ASSIST_PRICES_FLAT;
	int p = price(shop, id, flat);
	if (has == p || has != price(shop, id, !flat)) return;
	uint8_t b[2] = { (uint8_t)p, (uint8_t)(p >> 8) };
	emu_write(e + 6, b, sizeof b);
	emu_write8(BN6_SHOP_REDRAW, 1);
}

void shop_heal_frame(void) {
	uint32_t desc = emu_read32(BN6_SHOP_DESC);
	if (desc != BN6_SHOP_DESCS + SHOP_DEALER * 16 && desc != BN6_SHOP_DESCS + SHOP_SUBS_HOME * 16) return;
	int shop = (int)((desc - BN6_SHOP_DESCS) / 16);
	uint32_t rows[3], n = heals(shop, rows);
	for (uint32_t i = 0; i < n; ++i) price_in_step(shop, rows[i]);
	bool sold = false, small = emu_read16(BN6_NAVI_MAX_HP) <= 100;
	for (uint32_t i = 0; i < n; ++i)
		if (!emu_read8(rows[i] + 1) && !emu_read8(rows[i] + HELD)) sold = true;
	for (uint32_t i = 0; i < n; ++i) {
		uint32_t e = rows[i];
		bool hide = small && emu_read16(e + 2) == SUB_HALF_ENERGY;
		uint8_t stock = !sold && !hide, held = !sold && hide;
		if (emu_read8(e + 1) == stock && emu_read8(e + HELD) == held) continue;
		emu_write8(e + 1, stock);
		emu_write8(e + HELD, held);
		emu_write8(BN6_SHOP_REDRAW, 1);
	}
}
