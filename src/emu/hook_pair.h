/* One address of BN6's for two of the run's own: hook.h has one answer an address, and a battle's list and its keys are asked for
 * by whoever fights beside MegaMan (buddy_field.h) and by whoever fights him (rival_field.h), of whom a run may have both. */
#ifndef HOOK_PAIR_H
#define HOOK_PAIR_H

#include <stdbool.h>
#include <stdint.h>

#include "hook.h"

/* hook_on, on an address that may have one given here already: each called in turn, as they came, until one does not go on. False
 * where another kind of hook is there, or none fits */
bool hook_pair(HookCore *core, uint32_t addr, EmuHook fn, void *user);

#endif
