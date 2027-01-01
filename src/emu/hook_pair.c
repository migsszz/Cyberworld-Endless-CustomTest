/* hook_pair.h */
#include "hook_pair.h"

#include <stddef.h>

#include "claims.h"

#define PAIRS 4
#define EACH  2

typedef struct {
	HookCore *core;
	uint32_t addr;
	int n;
	struct { EmuHook fn; void *user; } of[EACH];
} Pair;
static Pair pairs[PAIRS];

static HookAct both(HookRegs *r, void *user) {
	const Pair *p = user;
	HookAct act = HOOK_CONTINUE;
	for (int i = 0; i < p->n && act == HOOK_CONTINUE; ++i) act = p->of[i].fn(r, p->of[i].user);
	return act;
}

bool hook_pair(HookCore *core, uint32_t addr, EmuHook fn, void *user) {
	Pair *p = NULL;
	for (int i = 0; i < PAIRS && !p; ++i)
		if (!pairs[i].n || (pairs[i].core == core && pairs[i].addr == addr)) p = &pairs[i];
	if (!p || !fn || p->n == EACH) return false;
	p->of[p->n].fn = fn;
	p->of[p->n].user = user;
	if (!p->n) {
		p->core = core;
		p->addr = addr;
		if (!hook_on(core, addr, both, p)) return false;
		claims_hook(addr);
	}
	++p->n;
	return true;
}
