/* SPDX-License-Identifier: MIT */
/* CPU kernels adapted from 7cmOS/native/bench/cpu.c for a single ARM core. */
#include "cpu.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#define TEX 1024
uint16_t canvas[PIC_W * PIC_H];
static int turn, row;
static uint16_t rgb(float r, float g, float b) {
	r = r < 0 ? 0 : r > 1 ? 1 : r;
	g = g < 0 ? 0 : g > 1 ? 1 : g;
	b = b < 0 ? 0 : b > 1 ? 1 : b;
	return (uint16_t)((unsigned)(r * 31) << 11 | (unsigned)(g * 63) << 5 | (unsigned)(b * 31));
}

/* --- Life ----------------------------------------------------------------------------------- */

static uint8_t (*cells)[PIC_W + 2]; /* two boards; 0x80 is alive, the rest the age or the glow left
                                       behind */
static uint16_t ages[256];
static uint32_t dice;

static uint32_t roll(void) {
	dice ^= dice << 13;
	dice ^= dice >> 17;
	return dice ^= dice << 5;
}

static bool life_open(void) {
	cells = malloc(2 * (PIC_H + 2) * sizeof(*cells));
	if (!cells)
		return false;
	dice = 0x7c3a51;
	for (int i = 0; i < 256; i++) {
		float a = (float)(i & 127) / 127;
		ages[i] = i & 128 ? rgb(1, 1 - a * .75f, .35f + a * .3f)
		                  : rgb(.03f + a * .75f, .03f + a * a * .25f, .09f + a * .7f);
	}
	for (int y = 0; y < PIC_H + 2; y++)
		for (int x = 0; x < PIC_W + 2; x++)
			cells[y][x] = roll() % 3 ? 0 : 0x80;
	return true;
}

static double life(double t) {
	(void)t;
	uint8_t (*a)[PIC_W + 2] = cells + (turn ? PIC_H + 2 : 0),
	                     (*b)[PIC_W + 2] = cells + (turn ? 0 : PIC_H + 2);
	turn = !turn;
	/* A few new cells keep the board from settling down. */
	int left = 4 + (int)(roll() % (PIC_W - 20)), top = 4 + (int)(roll() % (PIC_H - 20));
	for (int i = 0; i < 60; i++) {
		unsigned y = top + roll() % 14;
		a[y][left + roll() % 14] = 0x80;
	}
	memcpy(a[0], a[PIC_H], sizeof(*a));
	memcpy(a[PIC_H + 1], a[1], sizeof(*a));
	for (int y = 0; y < PIC_H + 2; y++) {
		a[y][0] = a[y][PIC_W];
		a[y][PIC_W + 1] = a[y][1];
	}
	uint16_t *out = canvas;
	for (int y = 1; y <= PIC_H; y++)
		for (int x = 1; x <= PIC_W; x++) {
			unsigned n = (a[y - 1][x - 1] >> 7) + (a[y - 1][x] >> 7) + (a[y - 1][x + 1] >> 7) +
			             (a[y][x - 1] >> 7) + (a[y][x + 1] >> 7) + (a[y + 1][x - 1] >> 7) +
			             (a[y + 1][x] >> 7) + (a[y + 1][x + 1] >> 7);
			unsigned age = a[y][x];
			if (n == 3 || (n == 2 && age & 0x80))
				age = age & 0x80 ? age + (age < 255) : 0x80;
			else
				age = age & 0x80 ? 110 : age - (age + 15) / 16;
			b[y][x] = (uint8_t)age;
			*out++ = ages[age];
		}
	return 1;
}

/* --- Julia ---------------------------------------------------------------------------------- */

#define DEPTH 64
static uint16_t rainbow[DEPTH + 1];

static bool julia_open(void) {
	for (int i = 0; i <= DEPTH; i++) {
		float a = (float)i / 9;
		rainbow[i] = i == DEPTH ? 0
		                        : rgb(.5f - .5f * cosf(a), .5f - .5f * cosf(a * 1.3f + .4f),
		                                  .5f - .5f * cosf(a * .7f - 1.2f));
	}
	return true;
}

static float julia_r, julia_i;
static unsigned long steps;

static void julia_row(int y) {
	const float cr = julia_r, ci = julia_i;
	uint16_t *out = canvas + y * PIC_W;
	unsigned long count = 0;
	for (int x = 0; x < PIC_W; x++) {
		float a = (float)(x - PIC_W / 2) * .0105f, b = (float)(y - PIC_H / 2) * .0105f;
		int i = 0;
		for (; i < DEPTH; i++) {
			float aa = a * a, bb = b * b;
			if (aa + bb > 4)
				break;
			b = 2 * a * b + ci;
			a = aa - bb + cr;
		}
		count += (unsigned long)i + 1;
		*out++ = rainbow[i];
	}
	steps += count;
}

/* --- Memory --------------------------------------------------------------------------------- */

static uint16_t *texture;

/* "7cm", 5 x 7 dots a letter. */
static const uint8_t letters[3][7] = {{0x1f, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08},
        {0, 0, 0x0e, 0x10, 0x10, 0x11, 0x0e}, {0, 0, 0x1a, 0x15, 0x15, 0x15, 0x15}};

static bool ruler_open(void) {
	texture = malloc(TEX * TEX * sizeof(*texture));
	if (!texture)
		return false;
	for (int y = 0; y < TEX; y++) {
		static const float paint[4][3] = {
		        {1, .8f, .2f}, {.2f, .75f, .85f}, {.95f, .35f, .45f}, {.55f, .4f, .95f}};
		int v = y & 255;
		float light = .8f + .2f * (float)v / 255;
		const float *c = paint[y >> 8];
		uint16_t fill = rgb(c[0] * light, c[1] * light, c[2] * light);
		uint16_t *line = texture + y * TEX;
		for (int u = 0; u < 256; u++) {
			bool ink = v < 3;
			int mark = u % 128 < 3 ? 70 : u % 64 < 3 ? 48 : u % 13 < 2 ? 28 : 0;
			ink |= v < mark;
			int lx = (u - 40) / 10, ly = (v - 120) / 12;
			if (u >= 40 && v >= 120 && lx < 18 && ly < 7 && lx % 6 < 5)
				ink |= letters[lx / 6][ly] >> (4 - lx % 6) & 1;
			line[u] = ink ? rgb(.1f, .08f, .12f) : fill;
		}
		for (int x = 256; x < TEX; x += 256)
			memcpy(line + x, line, 256 * sizeof(*line));
	}
	return true;
}

static double ruler(double t) {
	float zoom = 2.6f + 1.7f * sinf((float)t * .9f), turn = (float)t * .5f;
	int32_t du = (int32_t)(cosf(turn) * zoom * 65536), dv = (int32_t)(sinf(turn) * zoom * 65536);
	uint32_t u0 = (uint32_t)(int32_t)(t * 90) << 16, v0 = (uint32_t)(int32_t)(t * 60) << 16;
	uint16_t *out = canvas;
	for (int y = 0; y < PIC_H; y++) {
		uint32_t u = u0 - (uint32_t)(dv * (y - PIC_H / 2)) - (uint32_t)(du * (PIC_W / 2));
		uint32_t v = v0 + (uint32_t)(du * (y - PIC_H / 2)) - (uint32_t)(dv * (PIC_W / 2));
		for (int x = 0; x < PIC_W; x++, u += (uint32_t)du, v += (uint32_t)dv)
			*out++ = texture[(v >> 16 & (TEX - 1)) * TEX + (u >> 16 & (TEX - 1))];
	}
	return PIC_W * PIC_H / 1e6;
}

/* --- Rays ----------------------------------------------------------------------------------- */

struct vec {
	float x, y, z;
};
static struct vec add(struct vec a, struct vec b, float k) {
	return (struct vec){a.x + b.x * k, a.y + b.y * k, a.z + b.z * k};
}
static float dot(struct vec a, struct vec b) {
	return a.x * b.x + a.y * b.y + a.z * b.z;
}
static struct vec unit(struct vec a) {
	return add((struct vec){0, 0, 0}, a, 1 / sqrtf(dot(a, a)));
}

#define BALLS 5
static struct {
	struct vec at, color;
	float r;
} ball[BALLS];
static const struct vec sun = {.48f, .72f, -.5f};
static int hit(struct vec from, struct vec dir, float *at) {
	int found = -1;
	for (int i = 0; i < BALLS; i++) {
		struct vec v = add(from, ball[i].at, -1);
		float b = dot(v, dir), d = b * b - dot(v, v) + ball[i].r * ball[i].r;
		if (d <= 0)
			continue;
		float far = -b - sqrtf(d);
		if (far > .001f && far < *at) {
			*at = far;
			found = i;
		}
	}
	return found;
}

static struct vec trace(struct vec from, struct vec dir) {
	struct vec sum = {0, 0, 0};
	float share = 1;
	for (int bounce = 0; bounce < 4; bounce++) {
		float at = 1e9f;
		int i = hit(from, dir, &at);
		float floor = dir.y < -.001f ? -from.y / dir.y : 1e9f;
		struct vec color, normal;
		float mirror;
		if (i < 0 && floor > 60) {
			float up = dir.y < 0 ? 0 : dir.y;
			struct vec sky = {.95f - up * .85f, .45f - up * .3f, .45f + up * .1f};
			float glare = dot(dir, sun);
			glare = glare > .97f ? (glare - .97f) * 30 : 0;
			return add(sum, add(sky, (struct vec){1, .9f, .6f}, glare), share);
		}
		if (floor < at) {
			at = floor;
			from = add(from, dir, at);
			normal = (struct vec){0, 1, 0};
			int tile = (int)floorf(from.x) + (int)floorf(from.z);
			color = tile & 1 ? (struct vec){.9f, .75f, .2f} : (struct vec){.12f, .1f, .16f};
			mirror = .25f;
		} else {
			from = add(from, dir, at);
			normal = add((struct vec){0, 0, 0}, add(from, ball[i].at, -1), 1 / ball[i].r);
			color = ball[i].color;
			mirror = .5f;
		}
		float light = dot(normal, sun), shade = 1e9f;
		if (light < 0 || hit(from, sun, &shade) >= 0)
			light = 0;
		sum = add(sum, color, share * (1 - mirror) * (.25f + .9f * light));
		if (light > 0) {
			struct vec half = unit(add(sun, dir, -1));
			float s = dot(normal, half);
			s *= s;
			s *= s;
			s *= s;
			s *= s;
			sum = add(sum, (struct vec){1, 1, 1}, share * s * .6f);
		}
		share *= mirror;
		dir = add(dir, normal, -2 * dot(dir, normal));
	}
	return sum;
}

static void rays_row(int y) {
	uint16_t *out = canvas + y * PIC_W;
	for (int x = 0; x < PIC_W; x++) {
		struct vec c = {0, 0, 0};
		for (int i = 0; i < 4; i++) { /* four rays a pixel make the edges smooth */
			float sx = (float)(x - PIC_W / 2) + (float)(i & 1) * .5f,
			      sy = (float)(PIC_H * 2 / 5 - y) + (float)(i >> 1) * .5f;
			c = add(c,
			        trace((struct vec){0, 1.5f, -4.4f},
			                unit((struct vec){sx / PIC_W, sy / PIC_W, 1})),
			        .25f);
		}
		*out++ = rgb(c.x, c.y, c.z);
	}
}

static void setup_rays(float t) {
	static const struct vec colors[BALLS] = {{1, .85f, .35f}, {.95f, .25f, .35f}, {.25f, .7f, .95f},
	        {.4f, .9f, .45f}, {.75f, .45f, 1}};
	float a = (float)t * .9f;
	for (int i = 0; i < BALLS; i++) {
		float b = a + (float)i * 1.5708f;
		ball[i].color = colors[i];
		ball[i].r = i ? .45f : 1;
		ball[i].at = i ? (struct vec){cosf(b) * 1.75f,
		                         .45f + .5f * fabsf(sinf((float)t * 2.2f + (float)i)),
		                         sinf(b) * 1.75f + .4f}
		               : (struct vec){0, 1, .4f};
	}
}
bool cpu_open(int test) {
	turn = row = 0;
	memset(canvas, 0, sizeof(canvas));
	switch (test) {
		case LIFE:
			return life_open();
		case JULIA:
			return julia_open();
		case RULER:
			return ruler_open();
		case RAYS:
			return true;
		default:
			return false;
	}
}

void cpu_close(void) {
	free(cells);
	cells = NULL;
	free(texture);
	texture = NULL;
}

double cpu_step(int test, float t) {
	if (test == LIFE)
		return life(t);
	if (test == RULER)
		return ruler(t);
	/* Interleave scanlines so a partial frame samples both sky and floor. */
	int y = row % 20 * 16 + row / 20;
	if (!row) {
		if (test == JULIA) {
			julia_r = .7885f * cosf(t * .45f + 2.2f);
			julia_i = .7885f * sinf(t * .45f + 2.2f);
		} else
			setup_rays(t);
	}
	row = (row + 1) % PIC_H;
	if (test == JULIA) {
		steps = 0;
		julia_row(y);
		return steps / 1e6;
	}
	rays_row(y);
	return 1.0 / PIC_H;
}

/* CPU medians from 7cmOS/native/bench/reference.h, Nokia 2780 Flip. */
double test_score(int test, double rate) {
	static const double ref[TESTS] = {496.106, 217.612, 32.1344, 15.4256};
	return rate > 0 && isfinite(rate) ? 7 * rate / ref[test] : 0;
}

double cpu_score(const double *rate) {
	double product = 1;
	for (int i = 0; i < TESTS; i++)
		product *= test_score(i, rate[i]);
	return sqrt(sqrt(product));
}
