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
	if (read) return &C;
	read = true;
	path_of(path, sizeof path);
	FILE *f = fopen(path, "r");
	while (f && fgets(line, sizeof line, f)) {
		line[strcspn(line, "\r\n")] = 0;
		if (!strncmp(line, "folder ", 7)) snprintf(C.dir, sizeof C.dir, "%.1023s", line + 7);
		else if (line[0] >= '1' && line[0] < '1' + CROSS_CHOICES && line[1] == ' ') snprintf(C.file[line[0] - '1'], sizeof C.file[0], "%.255s", line + 2);
	}
	if (f) fclose(f);
	return &C;
}

static void keep(void) {
	char path[600], tmp[620];
	path_of(path, sizeof path);
	snprintf(tmp, sizeof tmp, "%s.tmp", path);
	FILE *f = fopen(tmp, "w");
	if (!f) return;
	fprintf(f, "# Your own Crosses (Options, Add-ons): the folder they are in, and those that are on\n");
	if (C.dir[0]) fprintf(f, "folder %s\n", C.dir);
	for (int i = 0; i < CROSS_CHOICES; ++i)
		if (C.file[i][0]) fprintf(f, "%d %s\n", i + 1, C.file[i]);
	if (!fclose(f)) cw_rename(tmp, path);
	platform_persist();
}

void cross_choice_folder(const char *dir) {
	(void)cross_choice();
	snprintf(C.dir, sizeof C.dir, "%s", dir);
	keep();
}

int cross_choice_at(const char *file) {
	(void)cross_choice();
	for (int i = 0; i < CROSS_CHOICES; ++i)
		if (file[0] && !strcmp(C.file[i], file)) return i;
	return -1;
}

bool cross_choice_turn(const char *file, bool on) {
	int at = cross_choice_at(file);
	if (on == (at >= 0)) return true;
	for (int i = 0; on && at < 0 && i < CROSS_CHOICES; ++i)
		if (!C.file[i][0]) at = i;
	if (at < 0) return false;
	snprintf(C.file[at], sizeof C.file[at], "%s", on ? file : "");
	keep();
	return true;
}
