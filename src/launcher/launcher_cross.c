/* launcher_cross.h */
#include "launcher_cross.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "backup.h"
#include "compat.h"
#include "crossmod.h"
#include "platform.h"

#define NUMBERS 100   /* files of one name */

static const char *base_name(const char *path) {
	const char *s = strrchr(path, '/'), *b = strrchr(path, '\\');
	return s > b ? s + 1 : b ? b + 1 : path;
}

static bool same(const char *path, const uint8_t *data, size_t size) {
	size_t n = 0;
	uint8_t *there = backup_read_file(path, &n);
	bool ok = there && n == size && !memcmp(there, data, size);
	free(there);
	return ok;
}

bool cross_file_keep(const char *path, const char *rom_dir, char *name, size_t n) {
	char dir[1100], to[1400];
	struct stat st;
	size_t size = 0;
	if (!rom_dir[0] || (!crossmod_there(path) && !crossmod_foe_there(path))) return false;
	uint8_t *data = backup_read_file(path, &size);
	bool ok = false;
	snprintf(dir, sizeof dir, "%s/Crosses", rom_dir);
	cw_mkdir(dir);
	for (int i = 0; data && !ok && i < NUMBERS; ++i) {
		if (i) snprintf(name, n, "%d-%s", i, base_name(path));
		else snprintf(name, n, "%s", base_name(path));
		snprintf(to, sizeof to, "%s/%s", dir, name);
		if (!stat(to, &st)) ok = same(to, data, size);
		else {
			ok = backup_write_file(to, data, size);
			break;
		}
	}
	free(data);
	if (ok) platform_persist();
	return ok;
}
