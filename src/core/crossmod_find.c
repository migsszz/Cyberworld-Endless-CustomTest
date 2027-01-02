/* crossmod.h's files: a player's custom characters, each a .zip or a folder
 * with its package in it, in the ROMs' folder or one folder down
 * ("Crosses", or any other). */
#include "crossmod.h"

#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

#include "rom_file.h"

static const char *base_of(const char *path) {
	const char *s = strrchr(path, '/'), *b = strrchr(path, '\\');
	return s > b ? s + 1 : b ? b + 1 : path;
}

/* (a folder is asked for its package alone; one with none may hold others) */
static bool each_in(const char *dir, bool deeper, bool (*there)(const char *path), bool (*take)(const char *path, void *user), void *user) {
	DIR *d = opendir(dir);
	struct dirent *e;
	bool done = false;
	while (d && !done && (e = readdir(d))) {
		char path[1300], file[1400];
		struct stat st;
		if (e->d_name[0] == '.' || snprintf(path, sizeof path, "%s/%s", dir, e->d_name) >= (int)sizeof path) continue;
		if (rom_file_zipped(e->d_name)) {
			done = there(path) && take(path, user);
			continue;
		}
		if (strchr(e->d_name, '.') && rom_file_ours(e->d_name)) continue;
		snprintf(file, sizeof file, "%s/package.toml", path);
		if (stat(file, &st)) snprintf(file, sizeof file, "%s/entry.lua", path);
		if (!stat(file, &st)) done = there(path) && take(path, user);
		else if (deeper && !stat(path, &st) && S_ISDIR(st.st_mode)) done = each_in(path, false, there, take, user);
	}
	if (d) closedir(d);
	return done;
}

static bool each(const char *dir, bool (*there)(const char *path), bool (*take)(const char *path, void *user), void *user) {
	if (!dir || !dir[0]) return false;
	/* (the folder may be one itself) */
	return (there(dir) && take(dir, user)) || each_in(dir, true, there, take, user);
}

bool crossmod_each(const char *dir, bool (*take)(const char *path, void *user), void *user) { return each(dir, crossmod_there, take, user); }
bool crossmod_foe_each(const char *dir, bool (*take)(const char *path, void *user), void *user) { return each(dir, crossmod_foe_there, take, user); }

typedef struct { const char *file; char *path; size_t n; } Wanted;

static bool named(const char *path, void *user) {
	const Wanted *w = user;
	if (strcasecmp(base_of(path), w->file)) return false;
	snprintf(w->path, w->n, "%s", path);
	return true;
}

bool crossmod_find(const char *dir, const char *file, char *path, size_t n) {
	Wanted w = { file, path, n };
	return file[0] && crossmod_each(dir, named, &w);
}
