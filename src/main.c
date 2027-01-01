/* SPDX-License-Identifier: MIT */
#include "results.h"
#include "view.h"
#include <fw89/fw89.h>
#include <fw89/package.h>
#include <string.h>

static struct view view;
static struct view last;
static uint16_t frame[PIC_W * PIC_H];
static fw89_element image;
static fw89_screen *screen;
static int timer, width, height;
static uint32_t shown_at, elapsed, last_frame;
static bool warmed, started;
static double work;

static void build(fw89_screen *s) {
	fw89_screen_set_layout(s, FW89_SCREEN_LAYOUT_FULL_SCREEN);
	fw89_element panel = fw89_screen_set_panel(s, FW89_GAP_0);
	image = fw89_panel_add_image(s, panel, 0, frame, width, height, width);
}
static void refresh(void) {
	render(&view, frame, width, height);
	fw89_element_redraw_image(screen, image);
}
static void stop(void) {
	if (timer > 0)
		fw89_timer_stop(timer);
	timer = 0;
	cpu_close();
	fw89_app_set_keep_screen_on(fw89_screen_app(screen), false);
}
static void animate(void *context) {
	(void)context;
	view.animation_ms = fw89_uptime_ms() - shown_at;
	if (view.animation_ms >= (cpu_score(view.rate) > 14 ? 2600u : 1900u))
		stop();
	refresh();
}
static void result(void) {
	view.page = RESULT;
	shown_at = fw89_uptime_ms();
	timer = fw89_timer_start_foreground(fw89_screen_app(screen), 50, animate, NULL);
	view.animation_ms = timer > 0 ? 0 : 3000;
}
static void tick(void *context) {
	(void)context;
	unsigned test = view.test;
	if (!started)
		started = cpu_open(test);
	if (started) {
		uint32_t begin = fw89_uptime_ms(), duration = 0;
		do {
			work += cpu_step(test, (elapsed + duration + (warmed ? WARM_MS : 0)) * .001f);
			duration = fw89_uptime_ms() - begin;
		} while (duration < 25);
		elapsed += duration;
		view.progress = elapsed + (warmed ? WARM_MS : 0);
		if (warmed)
			view.rate[test] = work * 1000 / elapsed;
		if (elapsed < (warmed ? TEST_MS : WARM_MS)) {
			if (fw89_uptime_ms() - last_frame >= 80) {
				last_frame = fw89_uptime_ms();
				refresh();
			}
			return;
		}
		if (!warmed) {
			warmed = true;
			elapsed = 0;
			work = 0;
			return;
		}
	}
	cpu_close();
	started = warmed = false;
	view.progress = elapsed = 0;
	work = 0;
	if (++view.test == TESTS) {
		stop();
		double score = cpu_score(view.rate) / 2;
		if (score > 0) {
			if (score > view.best)
				view.best = score;
			last = view;
			if (!results_save(view.rate, view.best))
				view.notice = view.russian ? "НЕ СОХРАНЕНО" : "NOT SAVED";
		} else
			view.notice = view.russian ? "МАЛО ПАМЯТИ" : "NO MEMORY";
		result();
		refresh();
	}
}
static void home(void) {
	stop();
	view = last;
	view.page = HOME;
}
static void start(void) {
	stop();
	view = (struct view){.russian = view.russian, .best = last.best, .page = RUNNING};
	started = warmed = false;
	elapsed = 0;
	last_frame = fw89_uptime_ms();
	work = 0;
	memset(canvas, 0, sizeof(canvas));
	timer = fw89_timer_start_foreground(fw89_screen_app(screen), 10, tick, NULL);
	if (timer <= 0) {
		home();
		view.notice = view.russian ? "ОШИБКА ТАЙМЕРА" : "TIMER ERROR";
	} else
		fw89_app_set_keep_screen_on(fw89_screen_app(screen), true);
}
static void pause_run(fw89_app *app) {
	(void)app;
	if (view.page == RUNNING) {
		home();
		view.notice = view.russian ? "ЗАМЕР ПРЕРВАН" : "INTERRUPTED";
		refresh();
	}
}
static bool key(fw89_screen *s, const struct fw89_key *k) {
	(void)s;
	if (k->type != FW89_KEY_PRESS && !(k->type == FW89_KEY_REPEAT && view.page == DETAILS))
		return false;
	bool back = k->role == FW89_KEY_ROLE_SOFT_RIGHT, ok = k->role == FW89_KEY_ROLE_CENTER;
	bool left = k->role == FW89_KEY_ROLE_SOFT_LEFT;
	switch (view.page) {
		case HOME:
			if (ok || left)
				start();
			else if (k->code == FW89_KEY_CODE_HASH && last.best > 0) {
				view = last;
				result();
			} else
				return false;
			break;
		case RUNNING:
			if (!back && !ok)
				return false;
			home();
			break;
		case RESULT:
			if (back)
				home();
			else if (left)
				start();
			else if (ok) {
				stop();
				view.page = DETAILS;
				view.offset = 0;
			} else
				return false;
			break;
		case DETAILS:
			if (back) {
				view.page = RESULT;
				view.animation_ms = 3000;
			} else if (k->role == FW89_KEY_ROLE_DOWN && view.offset < LAST_OFFSET)
				view.offset++;
			else if (k->role == FW89_KEY_ROLE_UP && view.offset)
				view.offset--;
			else
				return false;
			break;
	}
	refresh();
	return true;
}
static void destroy(fw89_screen *s) {
	(void)s;
	stop();
	screen = NULL;
}
static const struct fw89_screen_definition main_def = {
        .id = "main", .build = build, .key = key, .destroy = destroy};
static int create(fw89_app *app) {
	width = fw89_display_width();
	height = fw89_display_height();
	if (width < 1 || height < 1 || width > PIC_W || height > PIC_H)
		return -1;
	last = (struct view){.russian = !strcmp(fw89_language_current_code(), "ru")};
	results_load(last.rate, &last.best);
	view = last;
	render(&view, frame, width, height);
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
