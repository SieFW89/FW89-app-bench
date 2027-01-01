/* SPDX-License-Identifier: MIT */
#undef NDEBUG
#include "cpu.h"
#include <assert.h>
#include <math.h>

static void frames(void) {
	for (int i = 0; i < TESTS; i++) {
		assert(cpu_open(i));
		int batches = (i == JULIA || i == RAYS) ? PIC_H : 1;
		double work = 0;
		for (int n = 0; n < batches; n++)
			work += cpu_step(i, 1);
		unsigned hash = 0;
		for (int x = 0; x < PIC_H * PIC_W; x++)
			hash = hash * 31 + canvas[x];
		/* Original 7cmOS host kernels at t=1, compiled without FP contraction. */
		static const unsigned pixels[] = {0xa67f5aa, 0x56406162, 0xf21d6eaa, 0x12d51dd3};
		static const double expected[] = {1, .735465, .0768, 1};
		assert(hash == pixels[i]);
		assert(fabs(work - expected[i]) < 1e-9);
		cpu_close();
	}
}
int main(void) {
	double rate[] = {496.106, 217.612, 32.1344, 15.4256};
	assert(fabs(cpu_score(rate) - 7) < 1e-9);
	rate[1] *= 16;
	assert(fabs(cpu_score(rate) - 14) < 1e-9);
	rate[0] = 0;
	assert(cpu_score(rate) == 0);
	assert(test_score(RULER, NAN) == 0);
	assert(test_score(RAYS, INFINITY) == 0);
	frames();
	frames();
}
