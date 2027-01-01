#!/bin/sh
# SPDX-License-Identifier: MIT
# Build the pinned 7cmOS sources in a separate translation unit to avoid name collisions.
set -eu
cd "$(dirname "$0")/.."
ref=${BENCH_SOURCE:-../../7cmOS/native/bench}
mkdir -p build
cc -std=gnu17 -O2 -ffp-contract=off -I"$ref" -x c -c -o build/reference.o - <<'C'
#include "cpu.c"
#include "score.c"
#include <assert.h>
void original_open(int index) {
    canvas = picture[0];
    assert(tests[index].open());
}
double original_step(int index, double t, const uint16_t *pixels) {
    double work = tests[index].step(t);
    assert(!memcmp(canvas, pixels, sizeof(picture[0])));
    return work;
}
void original_close(int index) { tests[index].close(); }
double original_score(const double *cpu) {
    double rates[TESTS] = {0};
    memcpy(rates, cpu, CHIP * sizeof(double));
    struct score score;
    score_count(&score, rates);
    return score.all;
}
C
cc -std=c17 -O2 -ffp-contract=off -Isrc src/cpu.c tests/compare.c build/reference.o -lm -pthread -o build/compare
build/compare
