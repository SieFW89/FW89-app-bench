/* SPDX-License-Identifier: MIT */
#include <fw89/fw89.h>
#include <fw89/package.h>
#include <stdio.h>
#include <string.h>
#include "cpu.h"
#include "results.h"

static const char *const names[] = {"Life", "Julia", "Ruler", "Rays"};
static int timer, test, page;
static bool warmed, started, finished;
static uint32_t elapsed;
static double work, rate[TESTS];
static uint16_t preview[160 * 210];
static int width, height;
static fw89_element image;
static fw89_screen *screen;
static const char *notice;

static void text_line(fw89_screen *s, const char *text, bool bold) {
	fw89_panel_add_text(s, FW89_ELEMENT_ROOT, FW89_ELEMENT_ALIGN_CENTER,
	        bold ? FW89_TEXT_TITLE : FW89_TEXT_CAPTION, bold ? FW89_COLOR_ACCENT : FW89_COLOR_TEXT,
	        text);
}

static void draw_preview(void) {
	for (int y = 0; y < height; y++)
		for (int x = 0; x < width; x++)
			preview[y * width + x] = canvas[(y * PIC_H / height) * PIC_W + x * PIC_W / width];
}

static void build(fw89_screen *s) {
	char buf[64];
	fw89_screen_set_title(s, FW89_APP_TITLE);
	fw89_screen_set_softkeys(s,
	        timer      ? NULL
	        : finished ? "Again"
	                   : "Run",
	        timer ? FW89_ICON_X : FW89_ICON_PLAY, timer ? "Cancel" : "Back");
	fw89_screen_set_panel(s, FW89_GAP_XS);
	int w, h;
	fw89_panel_get_inner_size(s, &w, &h);
	if (timer) {
		snprintf(buf, sizeof(buf), "%d/4  %s", test + 1, names[test]);
		fw89_screen_set_title(s, buf);
		fw89_screen_set_title_progress(s, 0);
		height = h > 210 ? 210 : h;
		width = height * 3 / 4;
		if (width > w) {
			width = w;
			height = w * 4 / 3;
		}
		draw_preview();
		image = fw89_panel_add_image(
		        s, FW89_ELEMENT_ROOT, FW89_ELEMENT_ALIGN_CENTER, preview, width, height, width);
	} else if (finished) {
		double cm = page ? test_score(page - 1, rate[page - 1]) : cpu_score(rate);
		text_line(s, page ? names[page - 1] : notice ? notice : "CPU score", false);
		if (cm > 0) {
			unsigned n = (unsigned)(cm * 1000 + .5);
			snprintf(buf, sizeof(buf), "%u.%03u cm", n / 1000, n % 1000);
			text_line(s, n ? buf : "<0.001 cm", true);
		} else
			text_line(s, page ? "No memory" : "Incomplete", true);
		text_line(s, "<  Results  >", false);
	} else {
		int n = w > 200 ? 200 : w;
		int rows = h > 135 ? 38 : 14;
		for (int y = 0; y < rows; y++)
			for (int x = 0; x < n; x++) {
				int u = x * 70 / (n - 1);
				int tick = u % 10 == 0 ? 3 : u % 5 == 0 ? 2 : 1;
				preview[y * n + x] =
				        x == (u * (n - 1) + 69) / 70 && y * 4 < rows * tick ? 0x1824 : 0xfe45;
			}
		fw89_panel_add_image(s, FW89_ELEMENT_ROOT, FW89_ELEMENT_ALIGN_CENTER, preview, n, rows, n);
		text_line(s, notice ? notice : "4 CPU tests", true);
		text_line(s, "Nokia 2780 = 7 cm", false);
	}
}

static void stop(void) {
	fw89_timer_stop(timer);
	timer = 0;
	cpu_close();
	fw89_app_set_keep_screen_on(fw89_screen_app(screen), false);
}

static void tick(void *context) {
	(void)context;
	if (!started)
		started = cpu_open(test);
	if (started) {
		uint32_t begin = fw89_uptime_ms(), duration = 0;
		do {
			work += cpu_step(test, (elapsed + duration + (warmed ? WARM_MS : 0)) * .001f);
			duration = fw89_uptime_ms() - begin;
		} while (duration < 25);
		elapsed += duration;
		unsigned ms = elapsed + (warmed ? WARM_MS : 0);
		fw89_screen_set_title_progress(
		        screen, ms >= WARM_MS + TEST_MS ? 1000 : ms * 1000 / (WARM_MS + TEST_MS));
		draw_preview();
		fw89_element_redraw_image(screen, image);
		if (elapsed < (warmed ? TEST_MS : WARM_MS))
			return;
		if (!warmed) {
			warmed = true;
			elapsed = 0;
			work = 0;
			return;
		}
		rate[test] = work * 1000 / elapsed;
	}
	cpu_close();
	started = warmed = false;
	elapsed = 0;
	work = 0;
	if (++test == TESTS) {
		stop();
		finished = true;
		notice = cpu_score(rate) > 0 && !results_save(rate) ? "Not saved" : NULL;
		page = 0;
	} else
		memset(canvas, 0, sizeof(canvas));
	fw89_screen_rebuild(screen);
}

static void pause_run(fw89_app *app) {
	(void)app;
	if (timer) {
		stop();
		page = 0;
		finished = results_load(rate);
		notice = finished ? "Last CPU score" : "Cancelled";
		fw89_screen_rebuild(screen);
	}
}

static bool key(fw89_screen *s, const struct fw89_key *k) {
	if (k->type != FW89_KEY_PRESS)
		return false;
	if (timer) {
		if (k->role != FW89_KEY_ROLE_SOFT_RIGHT && k->role != FW89_KEY_ROLE_CENTER)
			return false;
		pause_run(fw89_screen_app(s));
	} else if (k->role == FW89_KEY_ROLE_CENTER || k->role == FW89_KEY_ROLE_SOFT_LEFT) {
		test = 0;
		finished = started = warmed = false;
		elapsed = 0;
		work = 0;
		memset(rate, 0, sizeof(rate));
		memset(canvas, 0, sizeof(canvas));
		timer = fw89_timer_start_foreground(fw89_screen_app(s), 10, tick, NULL);
		if (timer <= 0) {
			timer = 0;
			notice = "Timer error";
		} else
			fw89_app_set_keep_screen_on(fw89_screen_app(s), true);
		fw89_screen_rebuild(s);
	} else if (finished && (k->role == FW89_KEY_ROLE_LEFT || k->role == FW89_KEY_ROLE_RIGHT)) {
		page = (page + (k->role == FW89_KEY_ROLE_LEFT ? TESTS : 1)) % (TESTS + 1);
		fw89_screen_rebuild(s);
	} else
		return false;
	return true;
}

static void destroy(fw89_screen *s) {
	(void)s;
	if (timer)
		stop();
	screen = NULL;
}

static const struct fw89_screen_definition main_def = {
        .id = "main", .build = build, .key = key, .destroy = destroy};
static int create(fw89_app *app) {
	page = 0;
	finished = results_load(rate);
	notice = finished ? "Last CPU score" : NULL;
	screen = fw89_screen_push(app, &main_def, NULL);
	return screen ? 0 : -1;
}
const struct fw89_app_definition bench_app = {.id = FW89_APP_NAME,
        .name = FW89_APP_TITLE,
        .icon = FW89_ICON_TIMER,
        .create = create,
        .pause = pause_run};
FW89_APP(FW89_APP_NAME, FW89_APP_VERSION, bench_app);
FW89_TITLE(FW89_APP_TITLE);
