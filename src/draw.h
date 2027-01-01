/* SPDX-License-Identifier: MIT */
/* Drawing into an RGB565 picture, in the program's own colours and letters: they do not follow the
 * system's theme. */
#pragma once
#include <stdint.h>

struct canvas {
	uint16_t *pixels;
	int w, h;
};
struct sprite {
	int w, h;
	const uint16_t *color;
	const uint8_t *alpha;
};

#define RGB(r, g, b) ((uint16_t)((r) >> 3 << 11 | (g) >> 2 << 5 | (b) >> 3))
enum {
	NIGHT = RGB(0x20, 0x05, 0x2f),
	DIM = RGB(0x4a, 0x23, 0x5e),
	WHITE = RGB(0xff, 0xfa, 0xff),
	YELLOW = RGB(0xff, 0xe5, 0x3e),
	AMBER = RGB(0xee, 0xa2, 0x1c),
	PINK = RGB(0xff, 0x59, 0xc9),
	CYAN = RGB(0x38, 0xef, 0xef),
	LILAC = RGB(0xbc, 0x92, 0xe7)
};

void draw_box(struct canvas *c, int x, int y, int w, int h, uint16_t color);
/* Letters of 5 x 7 dots, each size x size pixels, in cells of 6; capitals, digits, "c" and "m",
 * Latin and Cyrillic. */
void draw_text(struct canvas *c, int x, int y, int size, uint16_t color, const char *text);
int text_width(int size, const char *text);
void draw_right(struct canvas *c, int right, int y, int size, uint16_t color, const char *text);
void draw_middle(struct canvas *c, int x, int y, int size, uint16_t color, const char *text);
/* width columns of the picture from column from on, stretched to size. */
void draw_piece(
        struct canvas *c, int x, int y, const struct sprite *s, int from, int width, int size);
void draw_sprite(struct canvas *c, int x, int y, const struct sprite *s);
