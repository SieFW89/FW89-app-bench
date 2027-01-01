/* SPDX-License-Identifier: MIT */
#undef NDEBUG
#include "results.h"
#include <fw89/fs.h>
#include <assert.h>
#include <math.h>
#include <string.h>

static unsigned char file[128];
static size_t length;
static bool full;

int fw89_app_get_file_path(const char *id, const char *name, char *path, size_t len) {
	assert(!strcmp(id, "bench") && !strcmp(name, "results") && len > 0);
	*path = 0;
	return 0;
}
int fw89_file_read_all(const char *path, void *buf, size_t cap) {
	(void)path;
	if (!length || length > cap)
		return -1;
	memcpy(buf, file, length);
	return (int)length;
}
int fw89_file_replace(const char *path, const void *buf, size_t size) {
	(void)path;
	if (full)
		return -1;
	assert(size < sizeof(file));
	memcpy(file, buf, size);
	length = size;
	return 0;
}

int main(void) {
	const double good[TESTS] = {496.106, 217.612, 32.1344, 15.4256};
	double rates[TESTS] = {0};
	double best = 0;
	assert(!results_load(rates, &best));
	/* A 1.0 file contains just rates, version and the rate checksum. */
	uint32_t version = 0x37434d01, hash = 2166136261u;
	memcpy(file, good, sizeof(good));
	for (size_t i = 0; i < sizeof(good); i++)
		hash = (hash ^ file[i]) * 16777619u;
	memcpy(file + 32, &version, 4);
	memcpy(file + 36, &hash, 4);
	length = 40;
	assert(results_load(rates, &best) && fabs(best - 3.5) < 1e-9);
	assert(!results_save(good, 3));
	assert(results_save(good, best));
	assert(results_load(rates, &best) && !memcmp(good, rates, sizeof(rates)));
	const double bad[] = {0, -1, NAN, INFINITY, 1e30};
	for (size_t i = 0; i < sizeof(bad) / sizeof(*bad); i++) {
		rates[RULER] = bad[i];
		assert(!results_save(rates, 7));
		assert(results_load(rates, &best) && !memcmp(good, rates, sizeof(rates)));
	}
	full = true;
	rates[RAYS] *= 2;
	assert(!results_save(rates, 7));
	assert(results_load(rates, &best) && !memcmp(good, rates, sizeof(rates)));
	full = false;
	length--;
	assert(!results_load(rates, &best));
	length += 2;
	assert(!results_load(rates, &best));
	length--;
	for (size_t i = 0; i < length; i++) {
		file[i] ^= 1;
		assert(!results_load(rates, &best));
		file[i] ^= 1;
	}
	rates[LIFE] *= 2;
	assert(results_save(rates, 7));
	memset(rates, 0, sizeof(rates));
	assert(results_load(rates, &best) && rates[LIFE] == good[LIFE] * 2 && best == 7);
}
