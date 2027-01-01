/* SPDX-License-Identifier: MIT */
#pragma once
#include "cpu.h"

bool results_load(double rates[TESTS], double *best);
bool results_save(const double rates[TESTS], double best);
