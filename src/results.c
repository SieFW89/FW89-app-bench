/* SPDX-License-Identifier: MIT */
#include "results.h"
#include <fw89/fs.h>
#include <string.h>
#include <stddef.h>

/* Change the marker when the kernels or reference measurements change. */
#define RESULTS_V1 0x37434d01u
#define RESULTS_V2 0x37434d02u
struct record {
	double rate[TESTS];
	uint32_t version, checksum;
	double best;
};

static uint32_t checksum(const void *data, size_t length) {
	const unsigned char *bytes = data;
	uint32_t sum = 2166136261u;
	for (size_t i = 0; i < length; i++)
		sum = (sum ^ bytes[i]) * 16777619u;
	return sum;
}

static bool valid(const double rates[TESTS]) {
	for (int i = 0; i < TESTS; i++) {
		double cm = test_score(i, rates[i]);
		if (!(cm > 0 && cm < UINT32_MAX / 1000))
			return false;
	}
	return cpu_score(rates) > 0;
}

static uint32_t record_checksum(const struct record *r) {
	return checksum(r->rate, sizeof(r->rate)) ^ checksum(&r->best, sizeof(r->best));
}
bool results_load(double rates[TESTS], double *best) {
	char path[96];
	struct record r = {0};
	if (fw89_app_get_file_path(FW89_APP_NAME, "results", path, sizeof(path)))
		return false;
	int size = fw89_file_read_all(path, &r, sizeof(r));
	if (!valid(r.rate))
		return false;
	if (size == (int)offsetof(struct record, best) && r.version == RESULTS_V1 &&
	        r.checksum == checksum(r.rate, sizeof(r.rate)))
		r.best = cpu_score(r.rate) / 2;
	else if (size != sizeof(r) || r.version != RESULTS_V2 || r.checksum != record_checksum(&r) ||
	         !(r.best >= cpu_score(r.rate) / 2 && r.best < UINT32_MAX / 1000))
		return false;
	memcpy(rates, r.rate, sizeof(r.rate));
	*best = r.best;
	return true;
}
bool results_save(const double rates[TESTS], double best) {
	char path[96];
	if (!valid(rates) || !(best >= cpu_score(rates) / 2 && best < UINT32_MAX / 1000) ||
	        fw89_app_get_file_path(FW89_APP_NAME, "results", path, sizeof(path)))
		return false;
	struct record r = {.version = RESULTS_V2, .best = best};
	memcpy(r.rate, rates, sizeof(r.rate));
	r.checksum = record_checksum(&r);
	return fw89_file_replace(path, &r, sizeof(r)) == 0;
}
