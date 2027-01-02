/* cross_choice.h */
#include "cross_choice.h"

#include <stdio.h>
#include <string.h>

#include "compat.h"
#include "game.h"
#include "platform.h"

static CrossChoice C;

static void path_of(char *path, size_t n) { snprintf(path, n, "%s/crosses.txt", data_home()); }

const CrossChoice *cross_choice(void) {
	static bool read;
	char path[600], line[1100];
	int n = 0, foes = 0, buddies = 0;
	bool asked = false, beside = false;
	if (read) return &C;
	read = true;
	path_of(path, sizeof path);
	FILE *f = fopen(path, "r");
	while (f && fgets(line, sizeof line, f)) {
		line[strcspn(line, "\r\n")] = 0;
		if (!strncmp(line, "folder ", 7)) snprintf(C.dir, sizeof C.dir, "%.1023s", line + 7);
		else if (line[0] >= '1' && line[0] < '1' + CROSS_CHOICES && line[1] == ' ') snprintf(C.file[line[0] - '1'], sizeof C.file[0], "%.255s", line + 2);
		else if (!strncmp(line, "play ", 5) && n < CHARACTER_CHOICES) snprintf(C.character[n++], sizeof C.character[0], "%.255s", line + 5);
		else if (!strncmp(line, "foe ", 4) && foes < CHARACTER_CHOICES) snprintf(C.enemy[foes++], sizeof C.enemy[0], "%.255s", line + 4);
		else if (!strncmp(line, "buddy ", 6) && buddies < CHARACTER_CHOICES) snprintf(C.buddy[buddies++], sizeof C.buddy[0], "%.255s", line + 6);
		else if (!strcmp(line, "foes")) asked = true;
		else if (!strcmp(line, "buddies")) beside = true;
		else if (!strncmp(line, "last ", 5)) snprintf(C.last, sizeof C.last, "%.255s", line + 5);
	}
	if (f) fclose(f);
	/* (a file from before these were apart: who could be played was met too, and came along) */
	if (!asked) memcpy(C.enemy, C.character, sizeof C.enemy);
	if (!beside) memcpy(C.buddy, C.character, sizeof C.buddy);
	return &C;
}

static void keep(void) {
	char path[600], tmp[620];
	path_of(path, sizeof path);
	snprintf(tmp, sizeof tmp, "%s.tmp", path);
	FILE *f = fopen(tmp, "w");
	if (!f) return;
	fprintf(f, "# Your own characters (Options, Mods): their folder, those that are Crosses, those to play, those met as foes, and those who come along\n");
	if (C.dir[0]) fprintf(f, "folder %s\n", C.dir);
	for (int i = 0; i < CROSS_CHOICES; ++i)
		if (C.file[i][0]) fprintf(f, "%d %s\n", i + 1, C.file[i]);
	for (int i = 0; i < CHARACTER_CHOICES; ++i)
		if (C.character[i][0]) fprintf(f, "play %s\n", C.character[i]);
	fprintf(f, "foes\n");
	for (int i = 0; i < CHARACTER_CHOICES; ++i)
		if (C.enemy[i][0]) fprintf(f, "foe %s\n", C.enemy[i]);
	fprintf(f, "buddies\n");
	for (int i = 0; i < CHARACTER_CHOICES; ++i)
		if (C.buddy[i][0]) fprintf(f, "buddy %s\n", C.buddy[i]);
	if (C.last[0]) fprintf(f, "last %s\n", C.last);
	if (!fclose(f)) cw_rename(tmp, path);
	platform_persist();
}

void cross_choice_folder(const char *dir) {
	(void)cross_choice();
	snprintf(C.dir, sizeof C.dir, "%s", dir);
	keep();
}

static int at_in(char (*list)[256], int n, const char *file) {
	(void)cross_choice();
	for (int i = 0; i < n; ++i)
		if (!strcmp(list[i], file)) return i;
	return -1;
}

int cross_choice_at(const char *file) { return file[0] ? at_in(C.file, CROSS_CHOICES, file) : -1; }

/* a role's places, and how many */
static char (*places(CrossRole role, int *n))[256] {
	*n = role == CROSS_ROLE_CROSS ? CROSS_CHOICES : CHARACTER_CHOICES;
	return role == CROSS_ROLE_CROSS ? C.file : role == CROSS_ROLE_CHARACTER ? C.character : role == CROSS_ROLE_ENEMY ? C.enemy : C.buddy;
}

bool cross_choice_is(const char *file, CrossRole role) {
	int n;
	char (*list)[256] = places(role, &n);
	return file[0] && at_in(list, n, file) >= 0;
}

bool cross_choice_make(const char *file, CrossRole role, bool on) {
	int n;
	char (*list)[256] = places(role, &n);
	if (!file[0] || cross_choice_is(file, role) == on) return true;
	const int at = at_in(list, n, on ? "" : file);
	if (at < 0) return false;
	snprintf(list[at], sizeof list[at], "%s", on ? file : "");
	keep();
	return true;
}

void cross_choice_dived(const char *file) {
	(void)cross_choice();
	if (!strcmp(C.last, file)) return;
	snprintf(C.last, sizeof C.last, "%s", file);
	keep();
}
