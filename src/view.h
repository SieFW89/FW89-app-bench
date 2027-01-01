/* SPDX-License-Identifier: MIT */
#pragma once
#include "cpu.h"

enum page {
	HOME,
	RUNNING,
	RESULT,
	DETAILS
};
enum {
	ROWS = 8,
	VISIBLE = 7,
	LAST_OFFSET = ROWS + 1 - VISIBLE
};
struct view {
	enum page page;
	bool russian;
	unsigned offset, test, progress, animation_ms;
	double best, rate[TESTS];
	const char *notice;
};
void render(const struct view *v, uint16_t *out, int w, int h);
