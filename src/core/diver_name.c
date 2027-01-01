/* diver_name.h */
#include "diver_name.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define OWN "MegaMan"
#define OWN_LETTERS (sizeof OWN - 1)
#define LINE_MOST 1024
#define LINES 4

static char called[24], shouted[sizeof called];

static const char *named(const char *s, const char *p);

void diver_name_set(const char *name) {
	snprintf(called, sizeof called, "%s", name ? name : "");
	/* (one with MegaMan for a word of it would be put in for its own: he keeps MegaMan's) */
	for (const char *p = called; *p; ++p)
		if (named(called, p)) { called[0] = 0; break; }
	for (size_t i = 0; i < sizeof called; ++i) shouted[i] = (char)toupper((unsigned char)called[i]);
}

const char *diver_name(void) { return called[0] ? called : OWN; }

/* whether his name, or his name shouted, starts at `p` of `s`, a word of its own: which to put there */
static const char *named(const char *s, const char *p) {
	if (p > s && isalpha((unsigned char)p[-1])) return NULL;
	return !strncmp(p, OWN, OWN_LETTERS) ? called : !strncmp(p, "MEGAMAN", OWN_LETTERS) ? shouted : NULL;
}

const char *diver_words(const char *s) {
	static char lines[LINES][LINE_MOST];
	static int next;
	if (!called[0] || !s) return s;
	const char *p = s;
	while (*p && !named(s, p)) ++p;
	if (!*p) return s;
	char *out = lines[next];
	size_t n = 0;
	for (p = s; *p;) {
		const char *as = named(s, p);
		size_t k = as ? strlen(as) : 1;
		if (n + k >= LINE_MOST) return s;
		memcpy(out + n, as ? as : p, k);
		n += k;
		p += as ? OWN_LETTERS : 1;
	}
	out[n] = 0;
	next = (next + 1) % LINES;
	return out;
}
