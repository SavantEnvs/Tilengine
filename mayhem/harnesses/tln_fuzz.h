/*
 * Shared setup for the Tilengine fuzz harnesses (mayhem/harnesses/fuzz_*.c).
 *
 * Every Tilengine loader takes a FILE NAME resolved against the load path
 * (TLN_SetLoadPath), there is no in-memory API. So each harness:
 *   - once: TLN_Init(), creates a private scratch dir under $TMPDIR, symlinks the
 *     upstream sample assets (samples/assets/<set>/<file>, read-only) into it so
 *     the companion .tsx/.png files a .tmx/.tsx references resolve, and makes it
 *     the load path.
 *   - per input: writes the input under a NEW file name (f<N>.<ext>) and calls
 *     the public TLN_Load* API on it, then removes the file.
 *
 * State kept across inputs, and why it is safe:
 *   - LoadTMX.c caches the last parsed .tmx by file name and LoadTileset.c keeps a
 *     file-name keyed tileset cache. A fresh name per input means an input is never
 *     served from a previous input's cache entry; the only names that can be cached
 *     are the read-only sample assets, whose content never changes.
 *   - The engine context (framebuffer, layers, sprites) is created once; every
 *     harness detaches what it attached (TLN_DisableLayer / TLN_DisableSprite)
 *     before deleting the loaded object.
 */
#ifndef TLN_FUZZ_H
#define TLN_FUZZ_H

#include <dirent.h>
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "Tilengine.h"

#define TLN_FUZZ_W 320
#define TLN_FUZZ_H_RES 240

static uint8_t* tln_fuzz_fb;
static char tln_fuzz_dir[256];
static unsigned long tln_fuzz_counter;

/* Locate samples/assets next to the binary (/mayhem/<fuzzer> -> /mayhem/samples/assets). */
static int tln_fuzz_assets_dir(char* out, size_t len)
{
	char exe[PATH_MAX];
	ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
	const char* env = getenv("TLN_FUZZ_ASSETS");
	struct stat st;
	if (env && stat(env, &st) == 0) {
		snprintf(out, len, "%s", env);
		return 0;
	}
	if (n <= 0)
		return -1;
	exe[n] = 0;
	for (int up = 0; up < 3; up++) {
		char* slash = strrchr(exe, '/');
		if (!slash)
			break;
		*slash = 0;
		snprintf(out, len, "%s/samples/assets", exe);
		if (stat(out, &st) == 0 && S_ISDIR(st.st_mode))
			return 0;
	}
	return -1;
}

static void tln_fuzz_link_assets(void)
{
	char assets[PATH_MAX];
	DIR* top;
	struct dirent* set;
	if (tln_fuzz_assets_dir(assets, sizeof(assets)) != 0) {
		fprintf(stderr, "tln_fuzz: samples/assets not found\n");
		return;
	}
	top = opendir(assets);
	if (!top)
		return;
	while ((set = readdir(top)) != NULL) {
		char setdir[PATH_MAX];
		DIR* d;
		struct dirent* f;
		if (set->d_name[0] == '.')
			continue;
		snprintf(setdir, sizeof(setdir), "%s/%s", assets, set->d_name);
		d = opendir(setdir);
		if (!d)
			continue;
		while ((f = readdir(d)) != NULL) {
			char src[PATH_MAX + 256];
			if (f->d_name[0] == '.')
				continue;
			char dst[PATH_MAX + 256];
			snprintf(src, sizeof(src), "%s/%s", setdir, f->d_name);
			snprintf(dst, sizeof(dst), "%s/%s", tln_fuzz_dir, f->d_name);
			(void)symlink(src, dst);
		}
		closedir(d);
	}
	closedir(top);
}

static void tln_fuzz_init(void)
{
	const char* tmp = getenv("TMPDIR");
	int fd;
	if (!tmp || !*tmp)
		tmp = "/tmp";
	snprintf(tln_fuzz_dir, sizeof(tln_fuzz_dir), "%s/tlnfuzz.XXXXXX", tmp);
	if (mkdtemp(tln_fuzz_dir) == NULL) {
		perror("tln_fuzz: scratch dir");
		abort();
	}
	/* The loaders printf() parse errors; keep the fuzzer's stdout quiet. */
	fd = open("/dev/null", O_WRONLY);
	if (fd >= 0) {
		dup2(fd, 1);
		close(fd);
	}
	TLN_Init(TLN_FUZZ_W, TLN_FUZZ_H_RES, 4, 8, 8);
	TLN_SetLogLevel(TLN_LOG_NONE);
	tln_fuzz_fb = (uint8_t*)calloc(TLN_FUZZ_W * TLN_FUZZ_H_RES, 4);
	TLN_SetRenderTarget(tln_fuzz_fb, TLN_FUZZ_W * 4);
	tln_fuzz_link_assets();
	TLN_SetLoadPath(tln_fuzz_dir);
}

/* Fresh per-input file name "f<N>" (no extension) into name. */
static void tln_fuzz_name(char* name, size_t len)
{
	snprintf(name, len, "f%lu", tln_fuzz_counter++);
}

/* Full path of a scratch-dir file. */
static void tln_fuzz_path(char* out, size_t len, const char* name)
{
	snprintf(out, len, "%s/%s", tln_fuzz_dir, name);
}

/* Write data to the scratch-dir file <name>. */
static int tln_fuzz_write(const char* name, const uint8_t* data, size_t size)
{
	char path[512];
	FILE* pf;
	tln_fuzz_path(path, sizeof(path), name);
	pf = fopen(path, "wb");
	if (!pf)
		return -1;
	if (size && fwrite(data, 1, size, pf) != size) {
		fclose(pf);
		return -1;
	}
	fclose(pf);
	return 0;
}

/* Remove the scratch-dir file <name>. */
static void tln_fuzz_remove(const char* name)
{
	char path[512];
	tln_fuzz_path(path, sizeof(path), name);
	remove(path);
}

#endif
