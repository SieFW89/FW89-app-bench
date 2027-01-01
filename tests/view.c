/* SPDX-License-Identifier: MIT */
#include "view.h"
#include <assert.h>
#include <stdio.h>

static unsigned picture(struct view *v, int w, int h) {
	static uint16_t pixels[PIC_H * PIC_W + 1];
	pixels[w * h] = 0xabcd;
	render(v, pixels, w, h);
	assert(pixels[w * h] == 0xabcd);
	unsigned hash = 0;
	for (int i = 0; i < w * h; i++)
		hash = hash * 31 + pixels[i];
	return hash;
}

int main(void) {
	/* 7cmOS 673780f draw_result and draw_details at rest with a missing GPU. */
	static const unsigned reference[2][4] = {{0x797debdc, 0xad7e54b9, 0xf1f6df0, 0x98a4f056},
	        {0xb6319b1, 0xb65a795d, 0x2a99b03d, 0xa40404ee}};
	for (int lang = 0; lang < 2; lang++) {
		struct view v = {.russian = lang, .animation_ms = 3000, .rate = {54.8, .4, 14.8, .02}};
		for (int j = 0; j < 4; j++) {
			v.page = j ? DETAILS : RESULT;
			v.offset = j ? j - 1 : 0;
			assert(picture(&v, 240, 320) == reference[lang][j]);
			assert(picture(&v, 132, 176));
		}
		v.page = RESULT;
		for (int i = 0; i < TESTS; i++)
			v.rate[i] *= 120;
		for (int ms = 0; ms <= 2600; ms += 100) {
			v.animation_ms = ms;
			assert(picture(&v, 240, 320));
			assert(picture(&v, 132, 176));
		}
	}
	puts("Matched original English and Russian result screens and all detail pages.");
}
