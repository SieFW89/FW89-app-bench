/* SPDX-License-Identifier: MIT */
#include "results.h"
#include <fw89/fs.h>
#include <string.h>

/* Change the marker when the kernels or reference measurements change. */
#define RESULTS_V1 0x37434d01u
struct record {
	double rate[TESTS];
	uint32_t version, checksum;
};

static uint32_t checksum(const double rates[TESTS]) {
	const unsigned char *bytes = (const unsigned char *)rates;
	uint32_t sum = 2166136261u;
	for (size_t i = 0; i < TESTS * sizeof(double); i++)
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

bool results_load(double rates[TESTS]) {
	char path[96];
	struct record r;
	if (fw89_app_get_file_path(FW89_APP_NAME, "results", path, sizeof(path)) ||
	        fw89_file_read_all(path, &r, sizeof(r)) != (int)sizeof(r) || r.version != RESULTS_V1 ||
	        r.checksum != checksum(r.rate) || !valid(r.rate))
		return false;
	memcpy(rates, r.rate, sizeof(r.rate));
	return true;
}

bool results_save(const double rates[TESTS]) {
	char path[96];
	if (!valid(rates) || fw89_app_get_file_path(FW89_APP_NAME, "results", path, sizeof(path)))
		return false;
	struct record r = {.version = RESULTS_V1, .checksum = checksum(rates)};
	memcpy(r.rate, rates, sizeof(r.rate));
	return fw89_file_replace(path, &r, sizeof(r)) == 0;
}
