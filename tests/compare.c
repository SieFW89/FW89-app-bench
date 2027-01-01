/* SPDX-License-Identifier: MIT */
#include "cpu.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
void original_open(int index);
double original_step(int index, double t, const uint16_t *pixels);
void original_close(int index);
double original_score(const double *cpu);
int main(void) {
	const float times[] = {0, .7f, 1, 2.75f, 5.6875f};
	for (int i = 0; i < TESTS; i++) {
		original_open(i);
		assert(cpu_open(i));
		for (unsigned j = 0; j < sizeof(times) / sizeof(*times); j++) {
			double work = 0;
			int n = i == JULIA || i == RAYS ? PIC_H : 1;
			while (n--)
				work += cpu_step(i, times[j]);
			assert(fabs(work - original_step(i, times[j], canvas)) < 1e-9);
		}
		original_close(i);
		cpu_close();
	}
	double rates[TESTS] = {496.106, 217.612, 32.1344, 15.4256};
	for (int i = 0; i <= TESTS; i++) {
		assert(fabs(original_score(rates) - cpu_score(rates) / 2) < 1e-9);
		if (i < TESTS)
			rates[i] /= 18 + i;
	}
	puts("Matched 20 original frames, work counts and CPU-only scoring.");
}
