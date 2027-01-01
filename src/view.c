/* SPDX-License-Identifier: MIT */
/* Adapted from 7cmOS/native/bench/main.c. Layout coordinates are 240 by 320. */
#include "view.h"
#include "draw.h"
#include <stdio.h>
#include <string.h>

static bool russian;
static const char *tr(const char *ru, const char *en) {
	return russian ? ru : en;
}
static int rounded(double n) {
	return (int)(n + .5);
}
static const struct {
	const char *ru, *en, *what_ru, *what_en, *unit_ru, *unit_en;
} names[ROWS] = {{"ЖИЗНЬ", "LIFE", "ЦЕЛЫЕ ЧИСЛА, ОДНО ЯДРО", "WHOLE NUMBERS, ONE CORE",
                         "ПОКОЛЕНИЙ/С", "GENERATIONS/S"},
        {"ФРАКТАЛ", "FRACTAL", "ДРОБНЫЕ ЧИСЛА, ВСЕ ЯДРА", "FRACTIONS, ALL CORES", "МЛН ШАГОВ/С",
                "M STEPS/S"},
        {"ЛИНЕЙКА", "RULER", "ПАМЯТЬ, ОДНО ЯДРО", "MEMORY, ONE CORE", "МПИКС/С", "MPIX/S"},
        {"ЛУЧИ", "RAYS", "ТРАССИРОВКА, ВСЕ ЯДРА", "RAY TRACING, ALL CORES", "КАДРОВ/С", "FPS"},
        {"КАЛЕЙДОСКОП", "MIRRORS", "ШЕЙДЕРЫ", "SHADERS", "КАДРОВ/С", "FPS"},
        {"УЗЛЫ", "KNOTS", "307 ТЫСЯЧ ТРЕУГОЛЬНИКОВ", "307 THOUSAND TRIANGLES", "КАДРОВ/С", "FPS"},
        {"ГАЛАКТИКА", "GALAXY", "15 ТЫСЯЧ ПРОЗРАЧНЫХ ТОЧЕК", "15 THOUSAND BLENDED DOTS", "КАДРОВ/С",
                "FPS"},
        {"ГОРОД", "CITY", "704 ДОМА ПО ОДНОМУ", "704 HOUSES ONE BY ONE", "КАДРОВ/С", "FPS"}};

#include "art.h"

#define CM_PX   24 /* pixels of a centimetre */
#define ORIGIN  16 /* where the ruler begins */
#define SHUT    3.5
#define OPEN    5.0
#define SHUT_PX 84 /* the same in pixels: how wide the two pictures are */
#define OPEN_PX 120

static const char *length_text(char out[24], double cm) {
	unsigned n = rounded(cm * 100);
	snprintf(out, 24, "%u.%02u", n / 100, n % 100);
	return out;
}
/* As long as the reference or shorter; what is longer is marked red. */
static bool past(double cm) {
	return rounded(cm * 100) > 700;
}

static void draw_top(struct canvas *c, const char *title) {
	draw_box(c, 0, 0, c->w, c->h, NIGHT);
	draw_middle(c, 120, 10, 2, WHITE, title);
	for (int i = 0; i < 6; i++) {
		int n = i % 3, h = 5 + 4 * n;
		draw_box(c, (i < 3 ? 14 : 206) + n * 8, 24 - h, 5, h, n == 2 ? PINK : LILAC);
	}
}

static void draw_keys(struct canvas *c, const char *left, const char *middle, const char *right) {
	draw_box(c, 12, 284, 216, 2, DIM);
	draw_text(c, 13, 296, 2, WHITE, left);
	draw_right(c, 227, 296, 2, WHITE, right);
	int free_from = 13 + text_width(2, left), free_to = 227 - text_width(2, right);
	draw_middle(c, (free_from + free_to) / 2, 300, 1, LILAC, middle);
}

static void draw_ruler(struct canvas *c) {
	draw_box(c, 10, 99, 181, 21, YELLOW);
	draw_box(c, 10, 120, 181, 2, AMBER);
	for (int i = 0; i <= 28; i++) /* quarters, as there is no room for millimetres */
		draw_box(c, ORIGIN + i * CM_PX / 4, 99, i % 4 ? 1 : 2,
		        i % 4 == 0 ? 9
		        : i % 2    ? 4
		                   : 6,
		        NIGHT);
	for (int i = 0; i <= 7; i++) {
		char digit[2] = {(char)('0' + i), 0};
		draw_text(c, ORIGIN + i * CM_PX - 2, 110, 1, NIGHT, digit);
	}
	draw_text(c, 201, 102, 2, YELLOW, tr("см", "cm"));
}

/* The phone is as long as the result: shut up to 3.5 cm, open at 5, and then the antenna comes out,
 * of which the part past 7 cm is red. */
static void draw_phone(struct canvas *c, double cm) {
	const int x = ORIGIN, y = 33, px = cm > 10 ? 240 : rounded(cm * CM_PX), end = x + px;
	int shift = px - SHUT_PX, out = px - OPEN_PX;
	shift = shift < 0 ? 0 : shift > OPEN_PX - SHUT_PX ? OPEN_PX - SHUT_PX : shift;
	if (out > 0) { /* a collar under the case, a thick piece, a thin one, the red one, all of them
		              stretched, and the tip */
		int tip = out < 7 ? out : 7, body = out - tip, silver = body < 48 ? body : 48,
		    thick = silver < 28 ? silver : 28;
		draw_piece(c, x + OPEN_PX - 4, y + 15, &antenna, 0, 1, 4);
		draw_piece(c, x + OPEN_PX, y + 15, &antenna, 0, 28, thick);
		draw_piece(c, x + OPEN_PX + 28, y + 15, &antenna, 28, 20, silver - thick);
		draw_piece(c, x + OPEN_PX + 48, y + 15, &antenna, 48, 25, body - silver);
		draw_piece(c, x + OPEN_PX + body, y + 15, &antenna, 73, 7, tip);
	}
	if (shift)
		draw_sprite(c, x, y, &slider_bottom);
	draw_sprite(c, x + shift, y, &slider_top);
	if (end < c->w) /* from its end down to the ruler */
		for (int i = cm > OPEN ? 61 : 91; i < 99; i += 4)
			draw_box(c, end, i, 1, 2, past(cm) ? PINK : YELLOW);
	else /* it goes on outside the screen */
		draw_text(c, c->w - 7, 64, 1, PINK, "+");
}

/* Fourteen pieces of half a centimetre. */
static void draw_pieces(
        struct canvas *c, int x, int y, int wide, int high, double cm, uint16_t color) {
	double full = cm * 2;
	for (int i = 0; i < 14; i++) {
		double here = full - i;
		int on = here >= 1 ? wide : here <= 0 ? 0 : (int)rounded(here * wide);
		draw_box(c, x + i * (wide + 2), y, wide, high, DIM);
		draw_box(c, x + i * (wide + 2), y, on, high, color);
	}
}

static void draw_number(struct canvas *c, double cm) {
	char text[24];
	int size = strlen(length_text(text, cm)) > 5 ? 4 : 5;
	draw_text(c, 152 - text_width(size, text), 167 - 7 * size, size, YELLOW, text);
	draw_text(c, 160, 146, 3, YELLOW, tr("см", "cm"));
}

static void draw_part(struct canvas *c, int y, const char *name, double cm, uint16_t color) {
	char text[40], number[24];
	draw_text(c, 13, y, 2, color, name);
	snprintf(text, sizeof(text), "%s %s", length_text(number, cm), tr("см", "cm"));
	if (cm <= 0)
		draw_right(c, 227, y, 2, LILAC, tr("НЕТ ОТВЕТА", "NO ANSWER"));
	else
		draw_right(c, 228, y, 2, past(cm) ? PINK : WHITE, text);
	draw_pieces(c, 13, y + 19, 13, 8, cm, color);
}

static void draw_home(struct canvas c, const struct view *v) {
	double best = v->best;
	bool measured = best > 0;
	const char *notice = v->notice;
	draw_top(&c, "7cm BENCH");
	draw_phone(&c, measured ? best : SHUT);
	draw_ruler(&c);
	if (measured) {
		draw_number(&c, best);
		draw_middle(&c, 120, 190, 2, LILAC, tr("РЕКОРД", "BEST SO FAR"));
	} else {
		draw_middle(&c, 120, 140, 2, YELLOW, tr("КАКОЙ ДЛИНЫ", "HOW LONG IS"));
		draw_middle(&c, 120, 160, 2, YELLOW, tr("ТВОЙ ТЕЛЕФОН?", "YOUR PHONE?"));
		draw_middle(&c, 120, 188, 2, LILAC, "NOKIA 2780");
		draw_middle(&c, 120, 206, 2, LILAC, tr("ПРИМЕРНО 7 см", "IS ABOUT 7 cm"));
	}
	draw_middle(&c, 120, 236, 2, WHITE, tr("4 ТЕСТА CPU", "4 CPU TESTS"));
	draw_middle(&c, 120, 262, notice ? 2 : 1, notice ? PINK : LILAC,
	        notice ? notice : tr("БЕЗ ВИДЕОЧИПА", "NO VIDEO CHIP"));
	draw_keys(&c, tr("СТАРТ", "START"), measured ? tr("# ПОСЛЕДНИЙ", "# LAST") : "",
	        tr("ВЫХОД", "EXIT"));
}

static void speed(char *out, size_t len, double value) {
	if (value < 100) {
		unsigned n = rounded(value * 10);
		snprintf(out, len, "%u.%u", n / 10, n % 10);
	} else
		snprintf(out, len, "%u", (unsigned)rounded(value));
}
static void draw_running(struct canvas c, const struct view *v) {
	const int top = PIC_H - 52;
	int test = v->test;
	memcpy(c.pixels, canvas + 26 * PIC_W, top * PIC_W * sizeof(*canvas));
	draw_box(&c, 0, top, c.w, 52, NIGHT);
	draw_box(&c, 0, top, c.w, 2, CYAN);
	draw_text(&c, 8, top + 9, 2, WHITE, tr(names[test].ru, names[test].en));
	draw_text(&c, 8, top + 28, 1, LILAC, tr(names[test].what_ru, names[test].what_en));
	if (v->rate[test] > 0) {
		char text[24];
		speed(text, sizeof(text), v->rate[test]);
		draw_right(&c, 232, top + 9, 2, YELLOW, text);
		draw_right(&c, 232, top + 28, 1, LILAC, tr(names[test].unit_ru, names[test].unit_en));
	}
	for (int i = 0; i < TESTS; i++) {
		int on = i < test ? 54 : i > test ? 0 : (int)(v->progress * 54 / (WARM_MS + TEST_MS));
		draw_box(&c, 8 + i * 56, top + 40, 54, 6, DIM);
		draw_box(&c, 8 + i * 56, top + 40, on, 6, CYAN);
	}
}
static void draw_result(struct canvas c, const struct view *v) {
	double cpu = cpu_score(v->rate);
	double cm = cpu / 2, t = (double)v->animation_ms / (cm > 7 ? 2600 : 1900);
	bool moving = t < 1;
	t = moving ? 1 - (1 - t) * (1 - t) * (1 - t) : 1;
	double length = cm * t;
	draw_top(&c, "7cm BENCH");
	draw_phone(&c, length);
	draw_ruler(&c);
	draw_number(&c, length);
	if (v->notice)
		draw_middle(&c, 120, 176, 2, PINK, v->notice);
	else if (past(length))
		draw_middle(&c, 120, 176, 2, PINK, tr("БОЛЬШЕ СЕМИ!", "OVER SEVEN!"));
	else
		draw_middle(&c, 120, 176, 2, LILAC,
		        rounded(length * 100) == 700 && !moving ? tr("РОВНО СЕМЬ!", "SPOT ON!")
		        : length <= SHUT                        ? tr("ЗАКРЫТ", "CLOSED")
		        : length < OPEN - .005                  ? tr("ПРИОТКРЫТ", "SLIDING")
		        : length < OPEN + .05                   ? tr("ОТКРЫТ", "OPEN")
		                                                : tr("С АНТЕННОЙ", "ANTENNA OUT"));
	draw_part(&c, 202, "CPU", cpu * t, CYAN);
	draw_part(&c, 242, "GPU", 0, PINK);
	draw_keys(&c, tr("ЕЩЁ РАЗ", "RETRY"), moving ? "" : tr("OK: ТЕСТЫ", "OK: TESTS"),
	        tr("НАЗАД", "BACK"));
}

static void draw_details(struct canvas c, const struct view *v) {
	bool small = c.w < PIC_W;
	int right = small ? c.w - 5 : 227;
	int left = small ? 5 : 13;
	unsigned detail_at = v->offset;
	double rate[ROWS] = {0}, scores[ROWS] = {0};
	memcpy(rate, v->rate, sizeof(v->rate));
	for (int i = 0; i < TESTS; i++)
		scores[i] = test_score(i, rate[i]);
	char text[96], number[24];
	const int row = small ? 19 : 34, room = VISIBLE, rows = ROWS + 1;
	if (detail_at > (unsigned)(rows - room))
		detail_at = (unsigned)(rows - room);
	if (small) {
		draw_box(&c, 0, 0, c.w, c.h, NIGHT);
		draw_middle(&c, c.w / 2, 4, 1, WHITE, tr("ТЕСТЫ", "TESTS"));
		draw_box(&c, 5, c.h - 16, c.w - 10, 1, DIM);
		draw_right(&c, right, c.h - 11, 1, WHITE, tr("НАЗАД", "BACK"));
	} else
		draw_top(&c, tr("ТЕСТЫ", "TESTS"));
	for (int k = 0; k < room; k++) {
		int i = k + (int)detail_at, y = (small ? 16 : 38) + k * row;
		if (i == ROWS) {
			snprintf(text, sizeof(text), tr("ЯДЕР: %u", "CORES: %u"), 1u);
			draw_text(&c, left, y, 1, LILAC, text);
			draw_text(&c, left, y + (small ? 9 : 13), 1, LILAC,
			        small ? tr("НЕТ ВИДЕОЧИПА", "NO VIDEO CHIP")
			              : tr("ВИДЕОЧИП НЕ ОТВЕТИЛ", "NO ANSWER FROM THE VIDEO CHIP"));
			continue;
		}
		uint16_t color = i < TESTS ? CYAN : PINK;
		draw_text(&c, left, y, small ? 1 : 2, WHITE, tr(names[i].ru, names[i].en));
		draw_pieces(
		        &c, left, y + (small ? 10 : 18), small ? 2 : 6, small ? 4 : 6, scores[i], color);
		if (rate[i] <= 0) {
			draw_right(&c, right, y + (small ? 9 : 17), 1, LILAC, tr("НЕТ ОТВЕТА", "NO ANSWER"));
			continue;
		}
		char value[24];
		speed(value, sizeof(value), rate[i]);
		snprintf(text, sizeof(text), "%s %s", value, tr(names[i].unit_ru, names[i].unit_en));
		if (small && text_width(1, text) + text_width(1, tr(names[i].ru, names[i].en)) >
		                     right - left - 2) {
			static const char *const compact_en[TESTS] = {"GEN/S", "MSTEP/S", "MP/S", "FPS"};
			static const char *const compact_ru[TESTS] = {"ПОК/С", "МШАГ/С", "МП/С", "К/С"};
			snprintf(text, sizeof(text), "%s %s", value, tr(compact_ru[i], compact_en[i]));
		}
		draw_right(&c, right, y, 1, LILAC, text);
		draw_right(&c, right, y + (small ? 9 : 14), small ? 1 : 2, past(scores[i]) ? PINK : YELLOW,
		        length_text(number, scores[i]));
	}
	if (small) {
		if (detail_at < LAST_OFFSET)
			draw_text(&c, left, c.h - 11, 1, LILAC, tr("ВНИЗ: ЕЩЁ", "DOWN: MORE"));
		return;
	}
	if (detail_at < (unsigned)(rows - room))
		draw_middle(&c, 120, 276, 1, LILAC, tr("ВНИЗ: ЕЩЁ", "DOWN: MORE"));
	draw_keys(&c, "", "", tr("НАЗАД", "BACK"));
}

/* Keep the original single-pixel type readable after shrinking the artwork. */
static void compact_labels(struct canvas c, const struct view *v) {
	int w = c.w, h = c.h;
	if (v->page == RUNNING) {
		int y = h - 32;
		draw_box(&c, 0, y, w, 32, NIGHT);
		draw_box(&c, 0, y, w, 1, CYAN);
		int i = v->test;
		draw_text(&c, 4, y + 4, 1, WHITE, tr(names[i].ru, names[i].en));
		if (v->rate[i] > 0) {
			char rate[24];
			speed(rate, sizeof(rate), v->rate[i]);
			draw_right(&c, w - 4, y + 4, 1, YELLOW, rate);
		}
		draw_right(&c, w - 4, y + 14, 1, LILAC, tr(names[i].unit_ru, names[i].unit_en));
		int segment = (w - 8) / TESTS;
		for (int j = 0; j < TESTS; j++) {
			int wide = segment - 2;
			int on = j < i ? wide : j > i ? 0 : (int)(v->progress * wide / (WARM_MS + TEST_MS));
			draw_box(&c, 4 + j * segment, y + 25, wide, 4, DIM);
			draw_box(&c, 4 + j * segment, y + 25, on, 4, CYAN);
		}
		return;
	}
	int y = 99 * h / PIC_H;
	draw_box(&c, 0, y, w, 14, NIGHT);
	draw_box(&c, 5, y, w - 32, 13, YELLOW);
	draw_box(&c, 5, y + 13, w - 32, 1, AMBER);
	for (int i = 0; i <= 28; i++) {
		int x = (ORIGIN + i * CM_PX / 4) * w / PIC_W;
		draw_box(&c, x, y, 1, i % 4 == 0 ? 4 : i % 2 ? 1 : 2, NIGHT);
		if (i % 4 == 0) {
			char d[] = {(char)('0' + i / 4), 0};
			draw_text(&c, x - 2, y + 5, 1, NIGHT, d);
		}
	}
	draw_right(&c, w - 6, y + 3, 1, YELLOW, tr("см", "cm"));
	bool home = v->page == HOME;
	if (home && !v->notice) {
		draw_box(&c, 0, 256 * h / PIC_H, w, 10, NIGHT);
		draw_middle(&c, w / 2, 256 * h / PIC_H, 1, LILAC, tr("БЕЗ ВИДЕОЧИПА", "NO VIDEO CHIP"));
	}
	draw_box(&c, 0, h - 16, w, 16, NIGHT);
	draw_text(&c, 5, h - 12, 1, WHITE, home ? tr("СТАРТ", "START") : tr("ЕЩЁ РАЗ", "RETRY"));
	draw_right(&c, w - 5, h - 12, 1, WHITE, home ? tr("ВЫХОД", "EXIT") : tr("НАЗАД", "BACK"));
	if (home && v->best > 0)
		draw_middle(&c, w / 2, h - 12, 1, LILAC, tr("# ПОСЛ.", "# LAST"));
	if (!home && v->animation_ms >= (cpu_score(v->rate) > 14 ? 2600u : 1900u))
		draw_middle(&c, w / 2 + (russian ? 6 : 0), h - 12, 1, LILAC, tr("OK:ТЕСТЫ", "OK:TESTS"));
}
void render(const struct view *v, uint16_t *out, int w, int h) {
	static uint16_t pixels[PIC_W * PIC_H];
	bool full = w == PIC_W && h == PIC_H;
	struct canvas c = {full ? out : pixels, PIC_W, PIC_H};
	russian = v->russian;
	switch (v->page) {
		case HOME:
			draw_home(c, v);
			break;
		case RUNNING:
			draw_running(c, v);
			break;
		case RESULT:
			draw_result(c, v);
			break;
		case DETAILS:
			draw_details((struct canvas){out, w, h}, v);
			return;
	}
	if (full)
		return;
	for (int y = 0; y < h; y++)
		for (int x = 0; x < w; x++)
			out[y * w + x] =
			        pixels[((2 * y + 1) * PIC_H / (2 * h)) * PIC_W + (2 * x + 1) * PIC_W / (2 * w)];
	compact_labels((struct canvas){out, w, h}, v);
}
