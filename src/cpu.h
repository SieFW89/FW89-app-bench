/* SPDX-License-Identifier: MIT */
#pragma once
#include <stdbool.h>
#include <stdint.h>

enum {
	LIFE,
	JULIA,
	RULER,
	RAYS,
	TESTS
};
enum {
	PIC_W = 240,
	PIC_H = 320,
	WARM_MS = 700,
	TEST_MS = 5000
};

extern uint16_t canvas[PIC_H * PIC_W];
bool cpu_open(int test);
double cpu_step(int test, float t);
void cpu_close(void);
double test_score(int test, double rate);
double cpu_score(const double *rate);
