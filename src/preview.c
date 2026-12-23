#include "compat.h"
#include "i18n.h"
#include "fonts.h"
#include "desk.h"
#include "lock.h"
#include "agenda.h"
#include "apps.h"
#include "panel.h"
#include "post.h"
#include "sound.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

/* Every sound, every variant, as WAVs in dir; and all of them one after
 * another in all.wav, with what is when in all.txt -- to listen through. */
static int write_sounds(const char *dir)
{
	mkdir(dir, 0755);
	char path[1024];
	snprintf(path, sizeof path, "%s/all.wav", dir);
	FILE *all = fopen(path, "wbe");
	snprintf(path, sizeof path, "%s/all.txt", dir);
	FILE *idx = fopen(path, "we");
	if (!all || !idx) {
		fprintf(stderr, "cannot write into %s\n", dir);
		if (all) {
			fclose(all);
		}
		if (idx) {
			fclose(idx);
		}
		return 1;
	}
	const int rate = DESK_SFX_RATE;
	fseek(all, 44, SEEK_SET);
	long frames = 0;
	int files = 0;
	for (int s = 0; s < DESK_SND_COUNT; s++) {
		for (int v = 0; v < desk_sound_variants(s); v++) {
			snprintf(path, sizeof path, "%s/%s-%d.wav", dir, desk_sound_name(s), v + 1);
			if (desk_sound_write_wav(s, v, path)) {
				files++;
			}
			/* the first of each into the reel, with half a second after */
			if (v > 0) {
				continue;
			}
			int n = 0;
			float *x = desk_sfx_make(s, v, &n);
			fprintf(idx, "%7.2f s  %s\n", (double)frames / rate, desk_sound_name(s));
			for (int i = 0; i < n + rate / 2; i++) {
				double val = i < n ? x[i] * 32767.0 : 0.0;
				int16_t q = (int16_t)(val > 32767.0 ? 32767 : (val < -32768.0 ? -32768 : val));
				fwrite(&q, 2, 1, all);
			}
			frames += n + rate / 2;
			free(x);
		}
	}
	/* the reel's header, now its length is known */
	uint32_t data = (uint32_t)(frames * 2), riff = 36 + data, sixteen = 16, r = (uint32_t)rate;
	uint32_t bps = (uint32_t)rate * 2;
	uint16_t fmt = 1, ch = 1, align = 2, bits = 16;
	fseek(all, 0, SEEK_SET);
	fwrite("RIFF", 1, 4, all);
	fwrite(&riff, 4, 1, all);
	fwrite("WAVEfmt ", 1, 8, all);
	fwrite(&sixteen, 4, 1, all);
	fwrite(&fmt, 2, 1, all);
	fwrite(&ch, 2, 1, all);
	fwrite(&r, 4, 1, all);
	fwrite(&bps, 4, 1, all);
	fwrite(&align, 2, 1, all);
	fwrite(&bits, 2, 1, all);
	fwrite("data", 1, 4, all);
	fwrite(&data, 4, 1, all);
	fclose(all);
	fclose(idx);
	printf("wrote %d sounds into %s (and all.wav, %.1f s, with all.txt)\n", files, dir,
		(double)frames / rate);
	return 0;
}

static struct desk_cal_look cal_look(int view, int to, double st, int turn, double tt,
	int lift, double lt, int hover)
{
	struct desk_cal_look l = { 0 };
	l.view = view;
	l.to_view = to;
	l.switch_t = st;
	l.turn = turn;
	l.turn_t = tt;
	l.lift = lift;
	l.lift_t = lt;
	l.hover_tab = hover;
	return l;
}

/* The desk calendar close up, as a contact sheet: each section's page,
 * the pointer on a tab, bundles going over each way, a page turning, the
 * edges lifted -- without the room behind it, so nothing waits on the
 * tracer. */
static int write_calendar(const char *path, int w, int h)
{
	struct desk_cal_look looks[] = {
		cal_look(DESK_CAL_MONTH, DESK_CAL_MONTH, 0.0, 0, 0.0, 0, 0.0, -1),
		cal_look(DESK_CAL_YEAR, DESK_CAL_YEAR, 0.0, 0, 0.0, 0, 0.0, -1),
		cal_look(DESK_CAL_WEEK, DESK_CAL_WEEK, 0.0, 0, 0.0, 0, 0.0, -1),
		cal_look(DESK_CAL_DAY, DESK_CAL_DAY, 0.0, 0, 0.0, 0, 0.0, -1),
		cal_look(DESK_CAL_MONTH, DESK_CAL_MONTH, 0.0, 0, 0.0, 0, 0.0, DESK_CAL_WEEK),
		cal_look(DESK_CAL_MONTH, DESK_CAL_WEEK, 0.30, 0, 0.0, 0, 0.0, -1),
		cal_look(DESK_CAL_MONTH, DESK_CAL_WEEK, 0.55, 0, 0.0, 0, 0.0, -1),
		cal_look(DESK_CAL_DAY, DESK_CAL_YEAR, 0.50, 0, 0.0, 0, 0.0, -1),
		cal_look(DESK_CAL_WEEK, DESK_CAL_WEEK, 0.0, 1, 0.45, 0, 0.0, -1),
		cal_look(DESK_CAL_DAY, DESK_CAL_DAY, 0.0, 0, 0.0, 1, 1.0, -1),
		cal_look(DESK_CAL_YEAR, DESK_CAL_YEAR, 0.0, 0, 0.0, -1, 1.0, -1),
		cal_look(DESK_CAL_MONTH, DESK_CAL_DAY, 0.22, 0, 0.0, 0, 0.0, -1),
	};
	const char *what[] = { "month", "year", "week", "day", "pointer on WEEK",
		"month to week 30%", "month to week 55%", "day back to year 50%", "week on 45%",
		"day, foot lifted", "year, last drawn up", "month to day 22%" };
	time_t now = time(NULL);
	struct tm tmv;
	localtime_r(&now, &tmv);
	int cols = 4, n = (int)(sizeof looks / sizeof looks[0]), rows = (n + cols - 1) / cols;
	cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w * cols, h * rows);
	cairo_t *cr = cairo_create(surf);
	for (int i = 0; i < n; i++) {
		looks[i].year = tmv.tm_year + 1900;
		looks[i].month = tmv.tm_mon;
		looks[i].day = tmv.tm_mday;
		/* held up, as the compositor holds it on its own */
		looks[i].yaw = 0.30;
		looks[i].pitch = 0.12;
		cairo_save(cr);
		cairo_translate(cr, (i % cols) * w, (i / cols) * h);
		cairo_rectangle(cr, 0, 0, w, h);
		cairo_clip(cr);
		cairo_set_source_rgb(cr, 0.16, 0.11, 0.08);
		cairo_paint(cr);
		desk_draw_calendar(cr, w, h, &looks[i], now);
		cairo_set_source_rgb(cr, 0.9, 0.85, 0.7);
		cairo_select_font_face(cr, "sans-serif", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
		cairo_set_font_size(cr, 18);
		cairo_move_to(cr, 12, h - 14);
		desk_text_show(cr, what[i]);
		cairo_restore(cr);
	}
	cairo_destroy(cr);
	cairo_surface_write_to_png(surf, path);
	cairo_surface_destroy(surf);
	printf("wrote %s\n", path);
	return 0;
}

/* The calendar with its binder of notes beside it, as a whole screen, and
 * the binder alone being written in -- a note on its way from the pad, and
 * one with the input method's candidates up. Notes for the pictures are
 * stuck on this month first, in whatever $XDG_DATA_HOME says: point it
 * somewhere to throw away. */
static int write_agenda(const char *path, int w, int h)
{
	time_t now = time(NULL);
	struct tm tmv;
	localtime_r(&now, &tmv);
	int y = tmv.tm_year + 1900, m = tmv.tm_mon, d = tmv.tm_mday;
	static const struct { int dd, kind, colour, minute, span; const char *text; } demo[] = {
		{ 0, DESK_STICK_PLAN, 0, 600, 60, "Dentist" },
		{ 0, DESK_STICK_PLAN, 2, 870, 90, "\xe6\x89\x93\xe3\x81\xa1\xe5\x90\x88\xe3\x82\x8f\xe3\x81\x9b (Room 2)" },
		{ 0, DESK_STICK_PLAN, 3, -1, 0, "Mum's birthday \xe2\x80\x94 call her in the evening" },
		{ 0, DESK_STICK_TODO, 1, -1, 0, "Buy milk" },
		{ 0, DESK_STICK_TODO, 4, -1, 0, "\xe8\xab\x8b\xe6\xb1\x82\xe6\x9b\xb8\xe3\x82\x92\xe9\x80\x81\xe3\x82\x8b" },
		{ 0, DESK_STICK_PLAN, 5, 900, 60, "Call with the bank" },
		{ 2, DESK_STICK_PLAN, 5, 1140, 120, "Concert" },
		{ 5, DESK_STICK_PLAN, 2, -1, 0, "Holiday" },
		{ 5, DESK_STICK_PLAN, 0, 540, 0, "Train 9:12" },
		{ 5, DESK_STICK_PLAN, 1, 720, 0, "Lunch with Ken" },
		{ -3, DESK_STICK_PLAN, 3, 990, 0, "Haircut" },
	};
	struct desk_stick probe[1];
	if (desk_agenda_day(y, m, d, DESK_STICK_PLAN, probe, 1) == 0) {
		for (unsigned i = 0; i < sizeof demo / sizeof demo[0]; i++) {
			int dd = d + demo[i].dd;
			if (dd < 1 || dd > 28) {
				continue;
			}
			struct desk_stick s = { 0 };
			s.y = y;
			s.m = m;
			s.d = dd;
			s.kind = demo[i].kind;
			s.colour = demo[i].colour;
			s.minute = demo[i].minute;
			s.span = demo[i].span;
			s.done = i == 3;
			snprintf(s.text, sizeof s.text, "%s", demo[i].text);
			desk_agenda_add(&s);
		}
	}
	cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w * 2, h * 2);
	cairo_t *cr = cairo_create(surf);
	cairo_set_source_rgb(cr, 0.16, 0.11, 0.08);
	cairo_paint(cr);
	/* the whole screen: the calendar gone aside, the binder in */
	double bd[4], cal[3];
	desk_agenda_layout(w, h, bd, cal);
	struct desk_cal_look look = { 0 };
	look.view = look.to_view = DESK_CAL_MONTH;
	look.year = y;
	look.month = m;
	look.day = d;
	look.hover_tab = -1;
	/* held as the compositor holds them: the calendar turned a little
	 * towards the binder, the binder towards it, seen from over the middle
	 * of the screen */
	look.yaw = 0.10;
	look.pitch = 0.12;
	look.eye_x = (w * 0.5 - cal[1]) / cal[0];
	look.eye_y = (h * 0.5 - cal[2]) / cal[0];
	look.eye_f = h * 1.6 / cal[0];
	cairo_save(cr);
	cairo_translate(cr, cal[1], cal[2]);
	cairo_scale(cr, cal[0], cal[0]);
	desk_draw_calendar(cr, w, h, &look, now);
	cairo_restore(cr);
	struct desk_agenda_look al = { 0 };
	al.year = y;
	al.month = m;
	al.day = d;
	al.colour = 2;
	al.text = "";
	al.preedit = "";
	al.hover = DESK_AGENDA_HIT_SLOT_PLAN;
	al.peel_t = 1.0;
	al.when = -1;
	al.ruler_mark = -1;
	al.yaw = -0.22;
	al.pitch = 0.08;
	al.eye_x = w * 0.5 - bd[0];
	al.eye_y = h * 0.5 - bd[1];
	al.eye_f = h * 1.6;
	cairo_save(cr);
	cairo_translate(cr, bd[0], bd[1]);
	desk_draw_agenda(cr, bd[2], bd[3], &al);
	cairo_restore(cr);
	/* and a note half way over from the binder to its day */
	struct desk_stick fl[1];
	if (desk_agenda_day(y, m, d, DESK_STICK_PLAN, fl, 1) > 0) {
		struct desk_note_pose to, from = { bd[0] + bd[2] * 0.46, bd[1] + bd[3] * 0.30,
			bd[2] * 0.47, bd[3] * 0.085, 0.0, bd[3] * 0.027, DESK_NOTE_BINDER };
		if (desk_calendar_note_pose(w, h, &look, &fl[0], &to)) {
			double tx = to.x + to.w * 0.5, ty = to.y + to.h * 0.5;
			desk_calendar_turn_point(w, h, &look, &tx, &ty);
			to.x = tx - to.w * 0.5;
			to.y = ty - to.h * 0.5;
			to.x = to.x * cal[0] + cal[1];
			to.y = to.y * cal[0] + cal[2];
			to.w *= cal[0];
			to.h *= cal[0];
			to.font *= cal[0];
			double q = 0.5;
			struct desk_note_pose at = to;
			at.w = (from.w + (to.w - from.w) * q) * 1.10;
			at.h = (from.h + (to.h - from.h) * q) * 1.10;
			at.x = (from.x + from.w * 0.5 + to.x + to.w * 0.5) * 0.5 - at.w * 0.5;
			at.y = fmin(from.y, to.y) - at.h * 1.5;
			at.rot = 0.10;
			desk_draw_note_between(cr, &fl[0], &at, &from, &to, 0.5, 1.0, 1.0);
		}
	}
	/* the week and the day, with what is stuck on them, held on their own */
	look.yaw = 0.30;
	look.eye_f = 0.0;
	look.view = look.to_view = DESK_CAL_WEEK;
	cairo_save(cr);
	cairo_translate(cr, w, 0);
	desk_draw_calendar(cr, w, h, &look, now);
	cairo_restore(cr);
	look.view = look.to_view = DESK_CAL_DAY;
	cairo_save(cr);
	cairo_translate(cr, w, h);
	desk_draw_calendar(cr, w, h, &look, now);
	cairo_restore(cr);
	/* the binder being written in: a new plan with the input method's
	 * part and its candidates */
	static const char *const cands[] = { "\xe4\xbc\x9a\xe8\xad\xb0", "\xe9\x96\x8b\xe8\xad\xb0", "\xe5\xbf\xab\xe7\x96\x91", "\xe6\x80\xaa\xe7\x96\x91", "\xe3\x81\x8b\xe3\x81\x84\xe3\x81\x8e" };
	al.edit = DESK_AGENDA_NEW_PLAN;
	al.edit_colour = 4;
	al.colour = 4;
	al.text = "";
	al.caret = 0;
	al.preedit = "\xe4\xbc\x9a\xe8\xad\xb0";
	al.preedit_caret = 6;
	/* at a time set on the ruler, the pointer on it */
	al.when = 660;
	al.span = 90;
	al.ruler_t = 1.0;
	al.ruler_mark = 780;
	al.cands = cands;
	al.ncand = 5;
	al.cand_cursor = 0;
	al.cand_page = 9;
	al.hover = 0;
	al.eye_x = w * 0.5 - (w - bd[2]) * 0.5;
	al.eye_y = h * 0.5 - (h - bd[3]) * 0.5;
	al.yaw = 0.0;
	al.pitch = 0.10;
	cairo_save(cr);
	cairo_translate(cr, (w - bd[2]) * 0.5, h + (h - bd[3]) * 0.5);
	desk_draw_agenda(cr, bd[2], bd[3], &al);
	cairo_restore(cr);
	cairo_destroy(cr);
	cairo_surface_write_to_png(surf, path);
	cairo_surface_destroy(surf);
	printf("wrote %s\n", path);
	return 0;
}

/* The book of every program, open: at its first spread with a line under
 * the hand, at a leaf going over, with something written on its line and
 * the first of what answers chosen, and at a thumb tab under the hand. */
static int write_book(const char *path, int w, int h)
{
	desk_apps_init(false);
	cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w * 2, h * 2);
	cairo_t *cr = cairo_create(surf);
	cairo_set_source_rgb(cr, 0.16, 0.11, 0.08);
	cairo_paint(cr);
	const char *q[4] = { "", "", "term", "" };
	double page[4] = { 0.0, 0.45, 0.0, 1.0 };
	int hover[4] = { 3, -1, -1, -1 };
	for (int i = 0; i < 4; i++) {
		struct desk_book_look lk = { 0 };
		lk.query = q[i];
		lk.caret = (int)strlen(q[i]);
		lk.preedit = "";
		lk.page = page[i];
		lk.hover = hover[i];
		lk.sel = i == 2 ? 0 : -1;
		lk.hover_tab = i == 3 ? 6 : -1;
		lk.open_t = 1.0;
		cairo_save(cr);
		cairo_translate(cr, (i % 2) * w, (i / 2) * h);
		cairo_rectangle(cr, 0, 0, w, h);
		cairo_clip(cr);
		desk_draw_book(cr, w, h, &lk);
		cairo_restore(cr);
	}
	cairo_destroy(cr);
	cairo_surface_write_to_png(surf, path);
	cairo_surface_destroy(surf);
	desk_apps_shutdown();
	printf("wrote %s\n", path);
	return 0;
}

/* The book (shelf -1) or binder shelf taken off the shelf and opened:
 * frames of it, three by three, at the times given (0 on the shelf, 1
 * open) or nine along the way. */
static int write_book_anim(const char *path, int w, int h, int shelf, const char *times)
{
	desk_apps_init(false);
	cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w * 3, h * 3);
	cairo_t *cr = cairo_create(surf);
	cairo_set_source_rgb(cr, 0.16, 0.11, 0.08);
	cairo_paint(cr);
	double u[9] = { 0.02, 0.15, 0.28, 0.40, 0.52, 0.64, 0.76, 0.88, 1.0 };
	int nu = 9;
	if (times && *times) {
		nu = 0;
		for (const char *p = times; *p && nu < 9;) {
			char *end;
			double v = strtod(p, &end);
			if (end == p) {
				break;
			}
			u[nu++] = v;
			p = *end == ',' ? end + 1 : end;
		}
	}
	for (int i = 0; i < nu; i++) {
		struct desk_book_look lk = { 0 };
		lk.query = "";
		lk.preedit = "";
		lk.hover = -1;
		lk.sel = -1;
		lk.hover_tab = -1;
		lk.open_t = u[i];
		cairo_save(cr);
		cairo_translate(cr, (i % 3) * w, (i / 3) * h);
		cairo_rectangle(cr, 0, 0, w, h);
		cairo_clip(cr);
		cairo_surface_t *one = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
		cairo_t *c1 = cairo_create(one);
		struct timespec t0, t1;
		clock_gettime(CLOCK_MONOTONIC, &t0);
		if (shelf < 0) {
			desk_draw_book(c1, w, h, &lk);
		} else {
			desk_draw_binder(c1, w, h, shelf, 0.0, -1, u[i], NULL, -1);
		}
		clock_gettime(CLOCK_MONOTONIC, &t1);
		printf("u %.3f: %.1f ms\n", u[i],
			(t1.tv_sec - t0.tv_sec) * 1e3 + (t1.tv_nsec - t0.tv_nsec) / 1e6);
		if (getenv("DESK_PREVIEW_EXTENT")) {
			/* what was drawn, against the box it is given while it moves */
			double bx[4];
			if (shelf < 0) {
				desk_book_box(w, h, &lk, bx);
			} else {
				desk_binder_box(w, h, shelf, 0.0, u[i], bx);
			}
			cairo_surface_flush(one);
			const unsigned char *px = cairo_image_surface_get_data(one);
			int st = cairo_image_surface_get_stride(one);
			int ax0 = w, ay0 = h, ax1 = -1, ay1 = -1;
			for (int y = 0; y < h; y++) {
				const uint32_t *row = (const uint32_t *)(const void *)(px + (size_t)y * st);
				for (int x = 0; x < w; x++) {
					if (row[x] >> 24) {
						ax0 = x < ax0 ? x : ax0;
						ax1 = x > ax1 ? x : ax1;
						ay0 = y < ay0 ? y : ay0;
						ay1 = y;
					}
				}
			}
			bool inside = ax1 < 0 || (ax0 >= bx[0] && ay0 >= bx[1] && ax1 < bx[0] + bx[2]
				&& ay1 < bx[1] + bx[3]);
			printf("  drawn %d,%d..%d,%d  box %.0f,%.0f..%.0f,%.0f  %s  (box %.0f%% of the screen)\n",
				ax0, ay0, ax1, ay1, bx[0], bx[1], bx[0] + bx[2] - 1, bx[1] + bx[3] - 1,
				inside ? "inside" : "OUTSIDE", 100.0 * bx[2] * bx[3] / ((double)w * h));
		}
		cairo_destroy(c1);
		cairo_set_source_surface(cr, one, 0, 0);
		cairo_paint(cr);
		cairo_surface_destroy(one);
		cairo_restore(cr);
	}
	cairo_destroy(cr);
	cairo_surface_write_to_png(surf, path);
	cairo_surface_destroy(surf);
	desk_apps_shutdown();
	printf("wrote %s\n", path);
	return 0;
}
/* The memo pad close up, as a contact sheet: a blank sheet, one written
 * on (in English and in Japanese, a long line wrapped), the input method
 * part way through a word with its candidates, a sheet going over the
 * wire and one coming back -- held as the compositor holds it. */
static int write_memo(const char *path, int w, int h)
{
	static const char *const cands[] = { "\xe4\xbc\x9a\xe8\xad\xb0",
		"\xe4\xbc\x9a\xe7\xbe\xa9", "\xe5\xbf\xab\xe6\x93\x8d",
		"\xe6\x87\x90\xe7\x96\x91" };
	const char *en = "Call the printer about the proofs\nBuy stamps (10)\n\n"
		"Ask Sam whether the meeting on Thursday can move to the afternoon, "
		"after the post has gone";
	const char *ja = "\xe7\x89\x9b\xe4\xb9\xb3\xe3\x80\x81\xe3\x83\x91\xe3\x83\xb3\n"
		"\xe9\x83\xb5\xe4\xbe\xbf\xe5\xb1\x80\xe3\x81\xab\xe5\xaf\x84\xe3\x82\x8b\n"
		"\xe6\x9c\xa8\xe6\x9b\x9c\xe3\x81\xae";
	struct desk_memo_look looks[6];
	memset(looks, 0, sizeof looks);
	const char *what[] = { "blank", "written on", "Japanese, IME", "going over 40%",
		"coming back 65%", "flat (yaw 0)" };
	for (int i = 0; i < 6; i++) {
		looks[i].sheets = 3;
		looks[i].sheet = 1;
		looks[i].yaw = 0.18;
		looks[i].pitch = 0.10;
		looks[i].caret = 0;
		looks[i].text = "";
	}
	looks[1].text = en;
	looks[1].caret = (int)strlen(en);
	looks[2].text = ja;
	looks[2].caret = (int)strlen(ja);
	looks[2].preedit = "\xe3\x81\x8b\xe3\x81\x84\xe3\x81\x8e";
	looks[2].preedit_caret = 9;
	looks[2].cands = cands;
	looks[2].ncand = 4;
	looks[2].cand_cursor = 0;
	looks[3].text = en;
	looks[3].turn = 1;
	looks[3].turn_t = 0.40;
	looks[3].other = "";
	looks[3].other_sheet = 2;
	looks[4].text = ja;
	looks[4].turn = -1;
	looks[4].turn_t = 0.65;
	looks[4].other = en;
	looks[4].other_sheet = 0;
	looks[5].text = en;
	looks[5].caret = 12;
	looks[5].yaw = looks[5].pitch = 0.0;
	int cols = 3, n = 6, rows = 2;
	cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w * cols, h * rows);
	cairo_t *cr = cairo_create(surf);
	for (int i = 0; i < n; i++) {
		cairo_save(cr);
		cairo_translate(cr, (i % cols) * w, (i / cols) * h);
		cairo_rectangle(cr, 0, 0, w, h);
		cairo_clip(cr);
		cairo_set_source_rgb(cr, 0.16, 0.11, 0.08);
		cairo_paint(cr);
		desk_draw_memo(cr, w, h, &looks[i]);
		cairo_set_source_rgb(cr, 0.9, 0.85, 0.7);
		cairo_select_font_face(cr, "sans-serif", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
		cairo_set_font_size(cr, 18);
		cairo_move_to(cr, 12, h - 14);
		desk_text_show(cr, what[i]);
		cairo_restore(cr);
	}
	cairo_destroy(cr);
	cairo_surface_write_to_png(surf, path);
	cairo_surface_destroy(surf);
	printf("wrote %s\n", path);
	return 0;
}

/* The computer's start (2026-12-21): the pictures data/plymouth/desk is put together from, scale pixels to
 * the case's unit, into dir -- the clock unlit (clock.png), the words it says (word-*.png), the figures
 * (digit-0..9.png), a block (block.png), the sign for per cent (percent.png) and its glow (glow.png) -- and
 * layout.txt: where each goes on clock.png, in its pixels, for desk.script. Made with nothing of anyone's
 * shell.conf (run it with an empty XDG_CONFIG_HOME): the clock as it was made, its keys in English. */
static int boot_part_png(const char *dir, const char *name, int part, const char *word, int digit, double scale,
	double out[4])
{
	double box[4];
	desk_boot_part_box(part, 0, box);
	int w = (int)ceil(box[2] * scale), h = (int)ceil(box[3] * scale);
	cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
	cairo_t *cr = cairo_create(s);
	cairo_scale(cr, scale, scale);
	cairo_translate(cr, -box[0], -box[1]);
	desk_draw_boot_part(cr, part, word, digit);
	cairo_destroy(cr);
	char path[1024];
	snprintf(path, sizeof path, "%s/%s", dir, name);
	cairo_status_t st = cairo_surface_write_to_png(s, path);
	cairo_surface_destroy(s);
	if (st != CAIRO_STATUS_SUCCESS) {
		fprintf(stderr, "desk-preview: %s: %s\n", path, cairo_status_to_string(st));
		return -1;
	}
	if (out) {
		memcpy(out, box, sizeof box);
	}
	return 0;
}

static int write_plymouth(const char *dir, double scale)
{
	static const char *const WORDS[][2] = { { "start", "START" }, { "update", "UPDATE" }, { "off", "OFF" },
		{ "restart", "RESTART" }, { "locked", "LOCKED" } };
	double body[4] = { 0 }, b[4] = { 0 };   /* (body is the clock's box once clock.png is made; nothing is written if it is not) */
	int bad = boot_part_png(dir, "clock.png", DESK_BOOT_BODY, NULL, 0, scale, body);
	bad |= boot_part_png(dir, "glow.png", DESK_BOOT_GLOW, NULL, 0, scale, NULL);
	for (size_t i = 0; i < sizeof WORDS / sizeof WORDS[0]; i++) {
		char name[64];
		snprintf(name, sizeof name, "word-%s.png", WORDS[i][0]);
		bad |= boot_part_png(dir, name, DESK_BOOT_WORD, WORDS[i][1], 0, scale, NULL);
	}
	for (int d = 0; d < 10; d++) {
		char name[32];
		snprintf(name, sizeof name, "digit-%d.png", d);
		bad |= boot_part_png(dir, name, DESK_BOOT_DIGIT, NULL, d, scale, NULL);
	}
	bad |= boot_part_png(dir, "block.png", DESK_BOOT_BLOCK, NULL, 0, scale, NULL);
	bad |= boot_part_png(dir, "percent.png", DESK_BOOT_PERCENT, NULL, 0, scale, NULL);
	if (bad) {
		return 1;
	}
	/* where each goes, on clock.png, in its pixels: the left and top of each picture's own box */
	char path[1024];
	snprintf(path, sizeof path, "%s/layout.txt", dir);
	FILE *f = fopen(path, "w");
	if (!f) {
		perror(path);
		return 1;
	}
#define AT(name, part, i) do { desk_boot_part_box(part, i, b); \
	fprintf(f, "%s %.2f %.2f\n", name, (b[0] - body[0]) * scale, (b[1] - body[1]) * scale); } while (0)
	fprintf(f, "# desk-preview --plymouth %.2f: where each picture goes on clock.png, in its pixels\n", scale);
	AT("glow", DESK_BOOT_GLOW, 0);
	AT("word", DESK_BOOT_WORD, 0);
	for (int i = 0; i < 3; i++) {
		char n[16];
		snprintf(n, sizeof n, "digit%d", i);
		AT(n, DESK_BOOT_DIGIT, i);
	}
	AT("percent", DESK_BOOT_PERCENT, 0);
	AT("block0", DESK_BOOT_BLOCK, 0);
	AT("block1", DESK_BOOT_BLOCK, 1);
	AT("block23", DESK_BOOT_BLOCK, DESK_BOOT_BLOCKS - 1);
#undef AT
	fclose(f);
	printf("wrote %s: the boot screen's pictures and layout.txt\n", dir);
	return 0;
}

/* The lamp coming up at login, as a contact sheet: the desk at each of the
 * given points through the room being made (0..1), dark as the lamp is for
 * it, the clock counting in the dark. */
static int write_boot(const char *path, int w, int h, const char *list)
{
	double u[16];
	int n = 0;
	const char *p = list && *list ? list : "0,0.15,0.3,0.45,0.6,0.75,0.9,1";
	while (*p && n < 16) {
		char *e;
		u[n++] = strtod(p, &e);
		p = *e == ',' ? e + 1 : e;
		if (e == p && *p) {
			break;
		}
	}
	desk_scene_warm(w, h, false);
	int cols = n > 4 ? 4 : n, rows = (n + cols - 1) / cols;
	int tw = w / 2, th = h / 2;
	cairo_surface_t *sheet = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, tw * cols, th * rows);
	cairo_t *sc = cairo_create(sheet);
	for (int i = 0; i < n; i++) {
		struct desk_clock_state st;
		memset(&st, 0, sizeof st);
		st.boot = u[i];
		st.boot_stage = u[i] < 0.45 ? 0 : u[i] < 0.583 ? 1 : u[i] < 0.717 ? 2 : u[i] < 0.85
			? 3 : u[i] < 0.999 ? 4 : 5;
		desk_clock_set(&st);
		cairo_surface_t *f = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
		cairo_t *cr = cairo_create(f);
		desk_draw_desktop(cr, w, h, time(NULL), false, 0.0);
		desk_draw_overlay(cr, DESK_OVL_CLOCK, w, h, time(NULL), 0);
		double light = desk_boot_light(u[i]);
		desk_draw_night(cr, w, h, light);
		double box[4];
		if (desk_clock_glow_box(w, h, box)) {
			double a = desk_night_alpha_at(w, h, light, box[0] + box[2] * 0.5,
				box[1] + box[3] * 0.5);
			cairo_push_group(cr);
			desk_draw_clock_glow(cr, w, h);
			cairo_pop_group_to_source(cr);
			cairo_paint_with_alpha(cr, a);
		}
		cairo_destroy(cr);
		cairo_save(sc);
		cairo_translate(sc, (i % cols) * tw, (i / cols) * th);
		cairo_scale(sc, 0.5, 0.5);
		cairo_set_source_surface(sc, f, 0, 0);
		cairo_paint(sc);
		cairo_restore(sc);
		cairo_set_source_rgb(sc, 0.9, 0.85, 0.7);
		cairo_select_font_face(sc, "sans-serif", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
		cairo_set_font_size(sc, 16);
		char lab[64];
		snprintf(lab, sizeof lab, "%.0f%%  light %.2f", u[i] * 100.0, light);
		cairo_move_to(sc, (i % cols) * tw + 10, (i / cols) * th + th - 12);
		desk_text_show(sc, lab);
		cairo_surface_destroy(f);
	}
	cairo_destroy(sc);
	cairo_surface_write_to_png(sheet, path);
	cairo_surface_destroy(sheet);
	printf("wrote %s\n", path);
	return 0;
}

/* "door,colour,wall" (any of them left out: as made) as DESK_DOOR_LOOK has it */
static unsigned preview_door(const char *s)
{
	char buf[128];
	snprintf(buf, sizeof buf, "%s", s);
	int v[3] = { 0, 0, 0 };
	char *t = buf;
	for (int k = 0; k < 3 && t; k++) {
		/* (an empty part keeps its place: ",green," is the door as made, green, in brick) */
		char *comma = strchr(t, ',');
		if (comma) {
			*comma = '\0';
		}
		if (*t && !desk_door_parse(k, t, &v[k])) {
			fprintf(stderr, "desk-preview: no door's %s is \"%s\"\n",
				k == 0 ? "shape" : k == 1 ? "colour" : "wall", t);
		}
		t = comma ? comma + 1 : NULL;
	}
	return DESK_DOOR_LOOK(v[0], v[1], v[2]);
}

/* The screen lock, as a contact sheet: walking up to it, waiting, letters
 * in, leaning in to the key while it is checked, told no, the key turned,
 * the door going in on the room, and through it -- the last frame the view
 * of the bookcase the compositor sits you down from. */
static int write_lock(const char *path, int w, int h)
{
	desk_scene_warm(w, h, false);
	desk_apps_init(false);
	cairo_surface_t *inside = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
	cairo_t *ic = cairo_create(inside);
	desk_draw_shelf(ic, w, h, -1, 0.0, -1);
	desk_draw_shelf_gadgets(ic, w, h, time(NULL));
	cairo_destroy(ic);
	char login[64], name[128];
	desk_lock_user(login, sizeof login, name, sizeof name);
	cairo_surface_t *pic = desk_lock_picture();
	/* DESK_PREVIEW_GFX=ultra (or medium, high): the door as that level draws it */
	if (getenv("DESK_PREVIEW_GFX")) {
		const char *gfx = getenv("DESK_PREVIEW_GFX");
		desk_set_gfx(!strcmp(gfx, "ultra") ? DESK_GFX_ULTRA : !strcmp(gfx, "medium")
			? DESK_GFX_MEDIUM : DESK_GFX_HIGH);
	}
	/* DESK_LOCK_NAME (empty is fine) and DESK_LOCK_NOPIC=1: the board with another name or none,
	 * and no picture -- the doors for a login screen that writes the name over the board
	 * itself */
	if (getenv("DESK_LOCK_NAME")) {
		snprintf(name, sizeof name, "%s", getenv("DESK_LOCK_NAME"));
	}
	if (getenv("DESK_LOCK_NOPIC") && pic) {
		cairo_surface_destroy(pic);
		pic = NULL;
	}
	enum { N = 12 };
	struct desk_lock_look looks[N];
	memset(looks, 0, sizeof looks);
	const char *what[N];
	const char *what0[N] = { "walking up (back 0.6)", "waiting", "7 letters in", "leaning in 0.5",
		"checking, key tried", "told no", "caps lock", "key turned", "door half open",
		"door open", "through it 50%", "through it 85%" };
	memcpy(what, what0, sizeof what);
	for (int i = 0; i < N; i++) {
		looks[i].name = name;
		looks[i].picture = pic;
		looks[i].inside = inside;
		looks[i].now_s = 3.3;
	}
	looks[0].back = 0.6;
	looks[1].caret = true;
	looks[2].typed = 7;
	looks[2].caret = true;
	looks[3].typed = 7;
	looks[3].checking = true;
	looks[3].lean = 0.5;
	looks[4].typed = 7;
	looks[4].checking = true;
	looks[4].lean = 1.0;
	looks[4].turn = 0.12;
	looks[5].fail = 0.25;
	looks[5].lean = 0.6;
	looks[6].caps = true;
	looks[6].typed = 3;
	looks[7].lean = 1.0;
	looks[7].turn = 1.0;
	looks[8].lean = 0.3;
	looks[8].turn = 1.0;
	looks[8].open = 0.5;
	looks[9].turn = 1.0;
	looks[9].open = 1.0;
	looks[10].turn = 1.0;
	looks[10].open = 1.0;
	looks[10].push = 0.5;
	looks[11].turn = 1.0;
	looks[11].open = 1.0;
	looks[11].push = 0.85;
	if (getenv("DESK_LOCK_WALK")) {
		/* the walk in alone, push 0.15 to 1 (DESK_LOCK_WALK=console: into
		 * the Control Panel instead -- with the shelf's picture, for the room) */
		bool cc = !strcmp(getenv("DESK_LOCK_WALK"), "console");
		for (int i = 0; i < N; i++) {
			memset(&looks[i], 0, sizeof looks[i]);
			looks[i].name = name;
			looks[i].picture = pic;
			looks[i].inside = inside;
			looks[i].inside_view = cc ? DESK_VIEW_CONSOLE : DESK_VIEW_SHELF;
			looks[i].now_s = 3.3;
			looks[i].turn = 1.0;
			looks[i].open = 1.0;
			looks[i].push = 0.15 + 0.85 * i / (N - 1);
			static char lbl[N][32];
			snprintf(lbl[i], sizeof lbl[i], "push %.2f", looks[i].push);
			what[i] = lbl[i];
		}
		if (cc) {
			cairo_t *c2 = cairo_create(inside);
			struct desk_console_state cs = { .wifi_on = true, .volume = 0.5,
				.brightness = 0.80, .screen = 1.0, .warm = 1.0, .clock = 12.0, .pressed = -1,
				.antenna = 1.0, .choose_down = -1, .choose_open = -1 };
			desk_draw_console(c2, w, h, &cs, -1);
			cairo_destroy(c2);
		}
	}
	if (getenv("DESK_LOCK_DECOR") && !getenv("DESK_LOCK_MOODS")) {
		/* the usual sheet, at night, dressed for a day */
		const char *dc = getenv("DESK_LOCK_DECOR");
		for (int i = 0; i < N; i++) {
			looks[i].mood.set = true;
			looks[i].mood.sun_el = -30.0;
			looks[i].mood.moon = 0.8;
			looks[i].mood.decor = !strcmp(dc, "xmas") ? DESK_DECOR_XMAS
				: !strncmp(dc, "newyear", 7) ? DESK_DECOR_NEWYEAR
				: !strcmp(dc, "birthday") ? DESK_DECOR_BIRTHDAY
				: !strcmp(dc, "halloween") ? DESK_DECOR_HALLOWEEN : 0;
			looks[i].mood.year = 2027;
		}
	}
	if (getenv("DESK_LOCK_MOODS")) {
		/* the door waiting, at twelve hours and weathers (DESK_LOCK_DECOR=
		 * xmas, newyear, birthday or halloween dresses it for all of them) */
		static const struct { const char *what; double el, az; int wx; double heavy; } M[N] = {
			{ "night, clear", -30, 0, DESK_WX_CLEAR, 0 },
			{ "dawn", 1.5, 95, DESK_WX_CLEAR, 0 },
			{ "morning", 22, 115, DESK_WX_CLEAR, 0 },
			{ "summer noon", 72, 180, DESK_WX_CLEAR, 0 },
			{ "winter noon", 31, 180, DESK_WX_CLEAR, 0 },
			{ "evening, low sun", 6, 245, DESK_WX_CLEAR, 0 },
			{ "dusk", -5, 275, DESK_WX_CLEAR, 0 },
			{ "cloudy afternoon", 35, 215, DESK_WX_CLOUDS, 0 },
			{ "rain, day", 30, 160, DESK_WX_RAIN, 0.6 },
			{ "rain, night", -30, 0, DESK_WX_RAIN, 0.7 },
			{ "snow, day", 20, 170, DESK_WX_SNOW, 0.7 },
			{ "fog, morning", 9, 120, DESK_WX_FOG, 0 },
		};
		const char *dc = getenv("DESK_LOCK_DECOR");
		unsigned decor = !dc ? 0 : !strcmp(dc, "xmas") ? DESK_DECOR_XMAS
			: !strncmp(dc, "newyear", 7) ? DESK_DECOR_NEWYEAR
			: !strcmp(dc, "birthday") ? DESK_DECOR_BIRTHDAY
			: !strcmp(dc, "halloween") ? DESK_DECOR_HALLOWEEN : 0;
		for (int i = 0; i < N; i++) {
			memset(&looks[i], 0, sizeof looks[i]);
			looks[i].name = name;
			looks[i].picture = pic;
			looks[i].inside = inside;
			looks[i].now_s = 3.3 + i * 0.37;
			looks[i].caret = true;
			looks[i].mood.set = true;
			looks[i].mood.sun_el = M[i].el;
			looks[i].mood.sun_az = M[i].az;
			looks[i].mood.weather = M[i].wx;
			looks[i].mood.heavy = M[i].heavy;
			looks[i].mood.moon = 0.8;
			looks[i].mood.decor = decor;
			looks[i].mood.year = 2027;
			what[i] = M[i].what;
		}
	}
	if (getenv("DESK_DOOR")) {
		/* every frame at the front door as chosen: DESK_DOOR=door,colour,wall in shell.conf's
		 * words (desk_door_parse) */
		unsigned d = preview_door(getenv("DESK_DOOR"));
		for (int i = 0; i < N; i++) {
			looks[i].mood.door = d;
		}
	}
	if (getenv("DESK_LOCK_NOCARET")) {
		/* no caret in the slot either: the login screen draws its own */
		for (int i = 0; i < N; i++) {
			looks[i].caret = false;
		}
	}
	if (getenv("DESK_LOCK_SUN")) {
		/* DESK_LOCK_SUN=elevation[,azimuth]: every frame in that light, clear */
		double el = atof(getenv("DESK_LOCK_SUN")), az = 150.0;
		const char *c = strchr(getenv("DESK_LOCK_SUN"), ',');
		if (c) {
			az = atof(c + 1);
		}
		for (int i = 0; i < N; i++) {
			looks[i].mood.set = true;
			looks[i].mood.sun_el = el;
			looks[i].mood.sun_az = az;
			looks[i].mood.weather = DESK_WX_CLEAR;
			looks[i].mood.moon = 0.8;
			looks[i].mood.year = 2027;
		}
	}
	if (getenv("DESK_LOCK_TYPED")) {
		for (int i = 0; i < N; i++) {
			looks[i].typed = atoi(getenv("DESK_LOCK_TYPED"));
		}
	}
	static char door_lbl[N][64];
	if (getenv("DESK_LOCK_DOORS")) {
		/* the door waiting, as twelve doors as chosen: DESK_LOCK_DOORS=door,colour,wall;... */
		char list[1024];
		snprintf(list, sizeof list, "%s", getenv("DESK_LOCK_DOORS"));
		char *save = NULL, *one = strtok_r(list, ";", &save);
		for (int i = 0; i < N; i++) {
			memset(&looks[i], 0, sizeof looks[i]);
			looks[i].name = name;
			looks[i].picture = pic;
			looks[i].inside = inside;
			looks[i].now_s = 3.3;
			looks[i].caret = !getenv("DESK_LOCK_NOCARET");
			looks[i].typed = getenv("DESK_LOCK_TYPED") ? atoi(getenv("DESK_LOCK_TYPED")) : 0;
			looks[i].back = 0.6;
			looks[i].mood.set = true;
			looks[i].mood.sun_el = -30.0;
			looks[i].mood.moon = 0.8;
			looks[i].mood.year = 2027;
			if (getenv("DESK_LOCK_DAY")) {
				looks[i].mood.sun_el = 38.0;
				looks[i].mood.sun_az = 150.0;
			}
			looks[i].mood.door = one ? preview_door(one) : 0;
			snprintf(door_lbl[i], sizeof door_lbl[i], "%s", one ? one : "as made");
			what[i] = door_lbl[i];
			one = one ? strtok_r(NULL, ";", &save) : NULL;
		}
	}
	if (getenv("DESK_LOCK_SEQ")) {
		/* DESK_LOCK_SEQ=<file>: one picture a line, "OUT.png key=value ...", the door waiting
		 * (as the rest of the environment has it) but for back, away, lean, turn, open, push,
		 * glow, typed and inside=1 (the room behind the door; without it, nothing, or glow's
		 * light); each traced finely, as the door is once the eye has stopped -- the frames
		 * a login screen walks away from the door and opens it with */
		FILE *in = fopen(getenv("DESK_LOCK_SEQ"), "r");
		if (!in) {
			perror(getenv("DESK_LOCK_SEQ"));
			return 1;
		}
		char line[1024];
		int made = 0;
		while (fgets(line, sizeof line, in)) {
			char *save = NULL, *out = strtok_r(line, " \t\r\n", &save);
			if (!out || *out == '#') {
				continue;
			}
			struct desk_lock_look lk = looks[1];
			lk.inside = NULL;
			lk.steady = 1.0;
			for (char *kv = strtok_r(NULL, " \t\r\n", &save); kv; kv = strtok_r(NULL, " \t\r\n", &save)) {
				char *eq = strchr(kv, '=');
				if (!eq) {
					continue;
				}
				*eq = '\0';
				double v = atof(eq + 1);
				if (!strcmp(kv, "back")) lk.back = v;
				else if (!strcmp(kv, "away")) lk.away = v;
				else if (!strcmp(kv, "lean")) lk.lean = v;
				else if (!strcmp(kv, "turn")) lk.turn = v;
				else if (!strcmp(kv, "open")) lk.open = v;
				else if (!strcmp(kv, "push")) lk.push = v;
				else if (!strcmp(kv, "glow")) lk.glow = v;
				else if (!strcmp(kv, "typed")) lk.typed = (int)v;
				else if (!strcmp(kv, "inside")) lk.inside = v > 0.0 ? inside : NULL;
				else fprintf(stderr, "desk-preview: DESK_LOCK_SEQ: no \"%s\"\n", kv);
			}
			cairo_surface_t *f = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
			cairo_t *cr = cairo_create(f);
			/* drawn three times the same, a fine one is begun on the side; waited for */
			for (int k = 0; k < 3; k++) {
				desk_draw_lock(cr, w, h, &lk);
			}
			desk_lock_settle();
			desk_draw_lock(cr, w, h, &lk);
			desk_draw_lock_fx(cr, w, h, &lk);
			cairo_destroy(cr);
			cairo_surface_write_to_png(f, out);
			cairo_surface_destroy(f);
			made++;
		}
		fclose(in);
		printf("wrote %d pictures\n", made);
		cairo_surface_destroy(inside);
		if (pic) {
			cairo_surface_destroy(pic);
		}
		return 0;
	}
	const char *only = getenv("DESK_LOCK_FRAME");
	int cols = 4, rows = 3, tw = w / 2, th = h / 2;
	cairo_surface_t *sheet = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, tw * cols, th * rows);
	cairo_t *sc = cairo_create(sheet);
	for (int i = 0; i < N; i++) {
		cairo_surface_t *f = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
		cairo_t *cr = cairo_create(f);
		struct timespec t0, t1;
		clock_gettime(CLOCK_MONOTONIC, &t0);
		desk_draw_lock(cr, w, h, &looks[i]);
		clock_gettime(CLOCK_MONOTONIC, &t1);
		double fine = 0.0;
		if (desk_lock_settling()) {
			/* as it will be once it has stood still a moment */
			struct timespec f0, f1;
			clock_gettime(CLOCK_MONOTONIC, &f0);
			desk_lock_settle();
			clock_gettime(CLOCK_MONOTONIC, &f1);
			fine = (f1.tv_sec - f0.tv_sec) * 1e3 + (f1.tv_nsec - f0.tv_nsec) * 1e-6;
			desk_draw_lock(cr, w, h, &looks[i]);
		}
		desk_draw_lock_fx(cr, w, h, &looks[i]);
		printf("%-24s %.1f ms (fine %.0f ms)\n", what[i],
			(t1.tv_sec - t0.tv_sec) * 1e3 + (t1.tv_nsec - t0.tv_nsec) * 1e-6, fine);
		cairo_destroy(cr);
		if (only && atoi(only) == i) {
			cairo_surface_write_to_png(f, path);
			cairo_surface_destroy(f);
			printf("wrote %s (frame %d)\n", path, i);
			cairo_destroy(sc);
			cairo_surface_destroy(sheet);
			return 0;
		}
		cairo_save(sc);
		cairo_translate(sc, (i % cols) * tw, (i / cols) * th);
		cairo_scale(sc, 0.5, 0.5);
		cairo_set_source_surface(sc, f, 0, 0);
		cairo_paint(sc);
		cairo_restore(sc);
		cairo_set_source_rgb(sc, 0.95, 0.9, 0.75);
		cairo_select_font_face(sc, "sans-serif", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
		cairo_set_font_size(sc, 15);
		cairo_move_to(sc, (i % cols) * tw + 10, (i / cols) * th + th - 12);
		desk_text_show(sc, what[i]);
		cairo_surface_destroy(f);
	}
	cairo_destroy(sc);
	cairo_surface_write_to_png(sheet, path);
	cairo_surface_destroy(sheet);
	cairo_surface_destroy(inside);
	if (pic) {
		cairo_surface_destroy(pic);
	}
	printf("wrote %s\n", path);
	return 0;
}

/* --lock-film: the door's moves as they are filmed ahead (desk_lock_films)
 * against the same moments traced as they go now (coarse) and traced
 * finely: for each move, a sheet of frames through it -- traced as it goes,
 * from the film, and fine -- and the name on the board of each at the
 * screen's size; how long the films took, how long a frame from one takes
 * to lay, and how far it is from the fine one (both made smaller by four,
 * so that what counts is where things are, not how sharp).
 * DESK_PREVIEW_GFX=ultra (or medium) for that level; DESK_LOCK_BOB to let
 * the head bob; DESK_LOCK_FILM_FRAMES=<dir> for each of the three frames
 * at the door's own size; DESK_LOCK_FILM_MOODS=1 to change the hour and
 * the weather after, and say what was made again. Sheets go to
 * PATH-walk.png and so on. */
static double lf_now(void)
{
	struct timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	return t.tv_sec + t.tv_nsec * 1e-9;
}

/* a cairo onto the door's own picture, in the screen's units */
static cairo_t *lf_cr(cairo_surface_t *s, int w, int h)
{
	cairo_t *c = cairo_create(s);
	cairo_scale(c, (double)cairo_image_surface_get_width(s) / w,
		(double)cairo_image_surface_get_height(s) / h);
	return c;
}

static void lf_pose(int move, double t, struct desk_lock_look *lk)
{
	struct desk_lock_times tm;
	memset(&tm, 0, sizeof tm);
	tm.inside = move == DESK_LOCK_MOVE_OPEN || move == DESK_LOCK_MOVE_OUT;
	switch (move) {
	case DESK_LOCK_MOVE_WALK:
		tm.walking = true;
		tm.walk_t = t;
		break;
	case DESK_LOCK_MOVE_LEAN:
		tm.checking = true;
		tm.check_t = t;
		break;
	case DESK_LOCK_MOVE_FAIL:
		tm.checking = tm.failing = true;
		tm.check_t = t + 10.0;
		tm.fail_t = t;
		break;
	case DESK_LOCK_MOVE_OPEN:
		tm.checking = tm.opening = true;
		tm.check_t = t + 10.0;
		tm.open_t = t;
		break;
	default:
		tm.leaving = true;
		tm.leave_t = t;
		break;
	}
	desk_lock_pose(&tm, lk);
}

/* mean of |a - b| over the colours, both made four times smaller */
static double lf_apart(cairo_surface_t *a, cairo_surface_t *b, int w, int h)
{
	int sw = w / 4, sh = h / 4;
	cairo_surface_t *s[2];
	for (int i = 0; i < 2; i++) {
		s[i] = cairo_image_surface_create(CAIRO_FORMAT_RGB24, sw, sh);
		cairo_t *c = cairo_create(s[i]);
		cairo_scale(c, 0.25, 0.25);
		cairo_set_source_surface(c, i ? b : a, 0, 0);
		cairo_pattern_set_filter(cairo_get_source(c), CAIRO_FILTER_GOOD);
		cairo_paint(c);
		cairo_destroy(c);
		cairo_surface_flush(s[i]);
	}
	double sum = 0.0;
	for (int y = 0; y < sh; y++) {
		const uint32_t *ra = (const uint32_t *)(const void *)(cairo_image_surface_get_data(s[0])
			+ (size_t)y * cairo_image_surface_get_stride(s[0]));
		const uint32_t *rb = (const uint32_t *)(const void *)(cairo_image_surface_get_data(s[1])
			+ (size_t)y * cairo_image_surface_get_stride(s[1]));
		for (int x = 0; x < sw; x++) {
			for (int c = 0; c < 3; c++) {
				sum += abs((int)((ra[x] >> (8 * c)) & 0xff) - (int)((rb[x] >> (8 * c)) & 0xff));
			}
		}
	}
	cairo_surface_destroy(s[0]);
	cairo_surface_destroy(s[1]);
	return sum / (3.0 * sw * sh);
}

static int write_lock_film(const char *path, int w, int h)
{
	const char *gfx = getenv("DESK_PREVIEW_GFX");
	if (gfx) {
		desk_set_gfx(!strcmp(gfx, "ultra") ? DESK_GFX_ULTRA : !strcmp(gfx, "medium")
			? DESK_GFX_MEDIUM : DESK_GFX_HIGH);
	}
	desk_scene_warm(w, h, false);
	desk_apps_init(false);
	cairo_surface_t *inside = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
	cairo_t *ic = cairo_create(inside);
	desk_draw_shelf(ic, w, h, -1, 0.0, -1);
	desk_draw_shelf_gadgets(ic, w, h, time(NULL));
	cairo_destroy(ic);
	char login[64], name[128];
	desk_lock_user(login, sizeof login, name, sizeof name);
	cairo_surface_t *pic = desk_lock_picture();
	struct desk_lock_look base;
	memset(&base, 0, sizeof base);
	base.name = name;
	base.picture = pic;
	base.steady = getenv("DESK_LOCK_BOB") ? 0.0 : 1.0;
	base.inside_view = DESK_VIEW_SHELF;
	base.inside = inside;
	base.now_s = 3.3;
	const char *dc = getenv("DESK_LOCK_DECOR");
	if (dc) {
		base.mood.set = true;
		base.mood.sun_el = -30.0;
		base.mood.moon = 0.8;
		base.mood.decor = !strcmp(dc, "xmas") ? DESK_DECOR_XMAS
			: !strncmp(dc, "newyear", 7) ? DESK_DECOR_NEWYEAR
			: !strcmp(dc, "birthday") ? DESK_DECOR_BIRTHDAY
			: !strcmp(dc, "halloween") ? DESK_DECOR_HALLOWEEN : 0;
		base.mood.year = 2027;
	}
	unsigned all = 0;
	for (int m = 1; m < DESK_LOCK_MOVES; m++) {
		all |= 1u << m;
	}
	double t0 = lf_now();
	desk_lock_films(w, h, &base, all, false);
	desk_lock_films_settle();
	printf("filmed ahead in %.2f s\n", lf_now() - t0);
	static const struct { int move; const char *name; double len; } MV[] = {
		{ DESK_LOCK_MOVE_WALK, "walk", DESK_LOCK_WALK_S },
		{ DESK_LOCK_MOVE_LEAN, "lean", DESK_LOCK_TRY_AT + DESK_LOCK_TRY_S },
		{ DESK_LOCK_MOVE_FAIL, "fail", 0.72 },
		{ DESK_LOCK_MOVE_OPEN, "open", DESK_LOCK_PUSH1 },
		{ DESK_LOCK_MOVE_OUT, "out", DESK_LOCK_OUT_END },
	};
	enum { K = 6 };
	/* the door at its own size, as the compositor has it (paint_lock) */
	int ow, oh;
	desk_ambient_size(w, h, &ow, &oh);
	printf("the door at %dx%d for a %dx%d screen\n", ow, oh, w, h);
	int cw = w / 3, ch = h / 3;
	/* the name on the board, at the screen's size: where it is at the door */
	int nx = (int)(w * 0.36), ny = (int)(h * 0.10), nw = (int)(w * 0.28), nh = (int)(h * 0.22);
	char out[1024];
	for (size_t mi = 0; mi < sizeof MV / sizeof MV[0]; mi++) {
		cairo_surface_t *sheet = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, cw * K, ch * 3);
		cairo_t *sc = cairo_create(sheet);
		cairo_surface_t *crop = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, nw * 3, nh * K);
		cairo_t *cc = cairo_create(crop);
		double lay_ms = 0.0, apart = 0.0;
		for (int q = 0; q < K; q++) {
			double t = MV[mi].len * (q + 0.5) / K;
			struct desk_lock_look lk = base;
			lf_pose(MV[mi].move, t, &lk);
			if (MV[mi].move != DESK_LOCK_MOVE_OPEN && MV[mi].move != DESK_LOCK_MOVE_OUT) {
				lk.inside = NULL;
			}
			cairo_surface_t *f[3];
			for (int r = 0; r < 3; r++) {
				f[r] = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, ow, oh);
			}
			/* traced as it goes now: the frame rate found first, on the
			 * moments before this one */
			struct desk_lock_look live = lk;
			for (int i = 8; i >= 1; i--) {
				struct desk_lock_look warm = base;
				lf_pose(MV[mi].move, t * (1.0 - i / 40.0), &warm);
				warm.inside = lk.inside;
				warm.move = DESK_LOCK_MOVE_NONE;
				cairo_t *c = lf_cr(f[0], w, h);
				desk_draw_lock(c, w, h, &warm);
				cairo_destroy(c);
			}
			desk_lock_settle();   /* nothing of those moments still being traced */
			live.move = DESK_LOCK_MOVE_NONE;
			cairo_t *c = lf_cr(f[0], w, h);
			desk_draw_lock(c, w, h, &live);
			cairo_destroy(c);
			/* from the film: laid no bigger than the compositor lays it
			 * (paint_lock), and scaled up as its GPU would */
			int rw = ow, rh = oh;
			if (desk_lock_filmed(w, h, &lk) && (double)ow * oh > 2.1e6) {
				double fr = sqrt(2.1e6 / ((double)ow * oh));
				rw = (int)(ow * fr);
				rh = (int)(oh * fr);
			}
			cairo_surface_t *laid = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, rw, rh);
			c = lf_cr(laid, w, h);
			double a = lf_now();
			desk_draw_lock(c, w, h, &lk);
			lay_ms += (lf_now() - a) * 1e3;
			cairo_destroy(c);
			c = cairo_create(f[1]);
			cairo_scale(c, (double)ow / rw, (double)oh / rh);
			cairo_set_source_surface(c, laid, 0, 0);
			cairo_pattern_set_filter(cairo_get_source(c), CAIRO_FILTER_BILINEAR);
			cairo_paint(c);
			cairo_destroy(c);
			cairo_surface_destroy(laid);
			/* fine: stood still there, and let the fine trace come */
			for (int i = 0; i < 3; i++) {
				c = lf_cr(f[2], w, h);
				desk_draw_lock(c, w, h, &live);
				cairo_destroy(c);
			}
			desk_lock_settle();
			c = lf_cr(f[2], w, h);
			desk_draw_lock(c, w, h, &live);
			cairo_destroy(c);
			apart += lf_apart(f[1], f[2], ow, oh);
			const char *frames = getenv("DESK_LOCK_FILM_FRAMES");
			for (int r = 0; frames && r < 3; r++) {
				/* each at the screen's size, to look at closely */
				char fp[1024];
				snprintf(fp, sizeof fp, "%s/%s-%d-%s.png", frames, MV[mi].name, q,
					r == 0 ? "live" : r == 1 ? "film" : "fine");
				cairo_surface_write_to_png(f[r], fp);
			}
			for (int r = 0; r < 3; r++) {
				cairo_save(sc);
				cairo_translate(sc, q * cw, r * ch);
				cairo_scale(sc, (double)cw / ow, (double)ch / oh);
				cairo_set_source_surface(sc, f[r], 0, 0);
				cairo_pattern_set_filter(cairo_get_source(sc), CAIRO_FILTER_GOOD);
				cairo_paint(sc);
				cairo_restore(sc);
				cairo_set_source_surface(cc, f[r], r * nw - nx * ow / w, q * nh - ny * oh / h);
				cairo_rectangle(cc, r * nw, q * nh, nw, nh);
				cairo_fill(cc);
				cairo_surface_destroy(f[r]);
			}
		}
		printf("%-5s a frame from the film laid in %.1f ms; %.2f apart from the fine trace\n",
			MV[mi].name, lay_ms / K, apart / K);
		cairo_destroy(sc);
		cairo_destroy(cc);
		snprintf(out, sizeof out, "%s-%s.png", path, MV[mi].name);
		cairo_surface_write_to_png(sheet, out);
		snprintf(out, sizeof out, "%s-%s-name.png", path, MV[mi].name);
		cairo_surface_write_to_png(crop, out);
		cairo_surface_destroy(sheet);
		cairo_surface_destroy(crop);
	}
	if (getenv("DESK_LOCK_FILM_MOODS")) {
		/* the door as the hour and the weather change: made again only
		 * where what it looks like does (a quick settle: nothing was made) */
		static const struct { const char *what; double el, az; int wx; } MO[] = {
			{ "night, 20 below", -20.0, 10.0, DESK_WX_CLEAR },
			{ "night, 30 below, the sun round", -30.0, 80.0, DESK_WX_CLEAR },
			{ "day, 30 up", 30.0, 160.0, DESK_WX_CLEAR },
			{ "day, 30.4 up", 30.4, 161.0, DESK_WX_CLEAR },
			{ "day, 32 up", 32.0, 161.0, DESK_WX_CLEAR },
			{ "day, 32 up, rain", 32.0, 161.0, DESK_WX_RAIN },
		};
		for (size_t i = 0; i < sizeof MO / sizeof MO[0]; i++) {
			base.mood.set = true;
			base.mood.sun_el = MO[i].el;
			base.mood.sun_az = MO[i].az;
			base.mood.moon = 0.8;
			base.mood.weather = MO[i].wx;
			base.mood.heavy = 0.5;
			double a = lf_now();
			desk_lock_films(w, h, &base, all, false);
			desk_lock_films_settle();
			double made = lf_now() - a;
			/* and a frame of the walk up, as the door is now */
			struct desk_lock_look lk = base;
			lk.inside = NULL;
			lf_pose(DESK_LOCK_MOVE_WALK, 0.5, &lk);
			int ow, oh;
			desk_ambient_size(w, h, &ow, &oh);
			cairo_surface_t *f = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, ow, oh);
			cairo_t *c = lf_cr(f, w, h);
			a = lf_now();
			desk_draw_lock(c, w, h, &lk);
			double drawn = lf_now() - a;
			cairo_destroy(c);
			cairo_surface_destroy(f);
			printf("%-32s films made in %6.2f s; a frame of the walk up drawn in %5.1f ms\n",
				MO[i].what, made, drawn * 1e3);
		}
	}
	desk_lock_films(w, h, NULL, 0, false);
	cairo_surface_destroy(inside);
	if (pic) {
		cairo_surface_destroy(pic);
	}
	printf("wrote %s-*.png\n", path);
	return 0;
}

/* --camera: Print's camera, as it is set at first and in each of its
 * other ways (the dial turned, the self-timer on and its lamp lit, the
 * power off, the shutter down and the lever out; a tape brought up to it,
 * going in, and in), s pixels to its unit, one under another on the
 * desk's dark. */
static int write_camera(const char *path, double s)
{
	if (s <= 0.0) {
		s = 1.5;
	}
	const struct desk_finder_camera ways[] = {
		{ .dial = 0.0, .power = 1.0, .count = 1 },
		{ .dial = 1.0, .timer = 1.0, .lamp = true, .power = 1.0, .count = 12 },
		{ .dial = 2.0, .timer = 2.0, .power = 0.0, .press = 1.0, .wind = 1.0, .count = 36 },
		{ .dial = 0.0, .power = 1.0, .count = 1, .tape = 0.36 },
		{ .dial = 0.0, .power = 1.0, .count = 1, .tape = 0.70 },
		{ .dial = 0.0, .power = 1.0, .count = 1, .tape = 1.0 },
	};
	const int n = (int)(sizeof ways / sizeof ways[0]);
	int w = (int)ceil(DESK_FINDER_CAMERA_W * s), h = (int)ceil(DESK_FINDER_CAMERA_H * s);
	cairo_surface_t *img = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h * n);
	cairo_t *cr = cairo_create(img);
	cairo_set_source_rgb(cr, 0.23, 0.17, 0.12);
	cairo_paint(cr);
	for (int i = 0; i < n; i++) {
		cairo_save(cr);
		cairo_translate(cr, 0.0, h * i);
		desk_draw_finder_camera(cr, s, &ways[i]);
		cairo_restore(cr);
	}
	cairo_destroy(cr);
	bool ok = cairo_surface_write_to_png(img, path) == CAIRO_STATUS_SUCCESS;
	cairo_surface_destroy(img);
	if (!ok) {
		fprintf(stderr, "cannot write %s\n", path);
		return 1;
	}
	printf("wrote %s\n", path);
	return 0;
}

#define PREVIEW_USAGE "usage: desk-preview [-o file.png] [-s 1600x1000] [--no-window] " \
	"[--closed] [--apps] [--shelf] [--console] [--post] [--sounds DIR] [--calendar] " \
	"[--memo] [--lock] [--lock-film] [--boot[=u,u,...]] [--plymouth DIR [--plymouth-scale S]] [--agenda] [--book] [--book-anim[=u,u,...]] " \
	"[--lang en|ja|zh|ko|es|fr|de] [--binder-anim=N[:u,u,...]] [--camera[=SCALE]]\n"

/* DESK_MAT (a preset, #rrggbb, photo or clear), DESK_MAT_PHOTO, DESK_MAT_SIZE
 * (small, medium, large) and DESK_MAT_UNDER (whole, free: the papers in
 * $XDG_CONFIG_HOME/desk/desk-mat), as shell.conf says them, for a picture of
 * a mat. */
static void preview_mat(void)
{
	const char *name = getenv("DESK_MAT");
	if (!name) {
		return;
	}
	struct desk_mat m = { .size = DESK_MAT_MEDIUM };
	if (getenv("DESK_MAT_SIZE")) {
		desk_mat_size_parse(getenv("DESK_MAT_SIZE"), &m.size);
	}
	const char *under = getenv("DESK_MAT_UNDER");
	if (!strcmp(name, "clear")) {
		m.kind = DESK_MAT_CLEAR;
		m.under = under && !strcmp(under, "whole") ? DESK_MAT_UNDER_WHOLE : DESK_MAT_UNDER_FREE;
		snprintf(m.photo, sizeof m.photo, "%s", getenv("DESK_MAT_PHOTO") ? getenv("DESK_MAT_PHOTO") : "");
		desk_mat_papers_poll();
	} else if (!strcmp(name, "photo") && getenv("DESK_MAT_PHOTO")) {
		desk_mat_preset("charcoal", &m);
		m.kind = DESK_MAT_PHOTO;
		snprintf(m.photo, sizeof m.photo, "%s", getenv("DESK_MAT_PHOTO"));
	} else if (!desk_mat_preset(name, &m)) {
		return;
	}
	desk_set_mat(&m);
	/* a photo is read on a thread, and the key changes when it is there
	 * (or when it could not be read): wait for that */
	bool photo = m.kind == DESK_MAT_PHOTO || (m.kind == DESK_MAT_CLEAR && m.photo[0]
		&& m.under == DESK_MAT_UNDER_WHOLE);
	uint64_t was = desk_overlay_key(DESK_OVL_MAT, 0, 0);
	for (int i = 0; i < 400 && photo
		&& desk_overlay_key(DESK_OVL_MAT, 0, 0) == was; i++) {
		nanosleep(&(struct timespec){ 0, 50000000 }, NULL);
	}
}

/* DESK_WOOD and DESK_STAIN, as shell.conf says them (desk_wood, desk_stain):
 * what the desk in the picture is made of. */
static void preview_wood(void)
{
	int wood = DESK_WOOD_WALNUT, stain = DESK_STAIN_NATURAL;
	if (getenv("DESK_WOOD") && !desk_wood_parse(getenv("DESK_WOOD"), &wood)) {
		fprintf(stderr, "desk-preview: no wood called %s\n", getenv("DESK_WOOD"));
	}
	if (getenv("DESK_STAIN") && !desk_stain_parse(getenv("DESK_STAIN"), &stain)) {
		fprintf(stderr, "desk-preview: no stain called %s\n", getenv("DESK_STAIN"));
	}
	desk_set_wood(wood, stain);
}

int main(int argc, char **argv)
{
	desk_compat();
	preview_wood();
	preview_mat();
	/* DESK_CONSOLE_STYLE=classic: the Control Panel as v0.1 had it (shell.conf console_style) */
	if (getenv("DESK_CONSOLE_STYLE") && !strcmp(getenv("DESK_CONSOLE_STYLE"), "classic")) {
		struct desk_console_layout l;
		desk_console_layout_made(&l);
		l.classic = 1;
		desk_set_console(&l);
	}
	/* DESK_LOCK_DECOR=halloween: the bookcase dressed too (--shelf, and
	 * the room through the door) */
	if (getenv("DESK_LOCK_DECOR") && !strcmp(getenv("DESK_LOCK_DECOR"), "halloween")) {
		desk_shelf_dress(DESK_DECOR_HALLOWEEN);
	}
	const char *path = "desk-preview.png";
	int w = 1600, h = 1000;
	bool demo = true;
	bool shelf = false;
	bool console = false;
	bool post = false;
	bool calendar = false, memo = false;
	const char *boot = NULL;
	const char *plymouth = NULL;
	double plymouth_scale = 2.5;
	bool lock = false, lock_film = false;
	bool agenda = false;
	bool book = false, book_anim = false;
	const char *anim_times = NULL;
	int anim_shelf = -1;
	double drawer = 1.0;
	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
			path = argv[++i];
		} else if (strcmp(argv[i], "-s") == 0 && i + 1 < argc) {
			if (sscanf(argv[++i], "%dx%d", &w, &h) != 2) {
				fprintf(stderr, "size must be WIDTHxHEIGHT\n");
				return 1;
			}
		} else if (strcmp(argv[i], "--no-window") == 0) {
			demo = false;
		} else if (strcmp(argv[i], "--closed") == 0) {
			drawer = 0.0;
		} else if (strcmp(argv[i], "--shelf") == 0) {
			shelf = true;
		} else if (strcmp(argv[i], "--console") == 0) {
			console = true;
		} else if (strcmp(argv[i], "--post") == 0) {
			post = true;
		} else if (strcmp(argv[i], "--sounds") == 0 && i + 1 < argc) {
			return write_sounds(argv[i + 1]);
		} else if (strncmp(argv[i], "--camera", 8) == 0
			&& (argv[i][8] == '\0' || argv[i][8] == '=')) {
			return write_camera(path, argv[i][8] == '=' ? atof(argv[i] + 9) : 1.5);
		} else if (strcmp(argv[i], "--calendar") == 0) {
			calendar = true;
		} else if (strcmp(argv[i], "--memo") == 0) {
			memo = true;
		} else if (strcmp(argv[i], "--lock") == 0) {
			lock = true;
		} else if (strcmp(argv[i], "--lock-film") == 0) {
			lock_film = true;
		} else if (strncmp(argv[i], "--boot", 6) == 0
			&& (argv[i][6] == '\0' || argv[i][6] == '=')) {
			boot = argv[i][6] == '=' ? argv[i] + 7 : "";
		} else if (strcmp(argv[i], "--plymouth") == 0 && i + 1 < argc) {
			plymouth = argv[++i];
		} else if (strcmp(argv[i], "--plymouth-scale") == 0 && i + 1 < argc) {
			plymouth_scale = strtod(argv[++i], NULL);
		} else if (strcmp(argv[i], "--agenda") == 0) {
			agenda = true;
		} else if (strcmp(argv[i], "--lang") == 0 && i + 1 < argc) {
			/* the desk's words in en, ja, zh, ko, es, fr or de (as shell.conf's language) */
			enum desk_lang lang = desk_lang_parse(argv[++i]);
			desk_lang_set(lang);
			desk_apps_set_language(desk_lang_code(lang));
		} else if (strcmp(argv[i], "--book") == 0) {
			book = true;
		} else if (strncmp(argv[i], "--book-anim", 11) == 0
			&& (argv[i][11] == '\0' || argv[i][11] == '=')) {
			book_anim = true;
			anim_times = argv[i][11] == '=' ? argv[i] + 12 : NULL;
		} else if (strncmp(argv[i], "--binder-anim=", 14) == 0) {
			/* --binder-anim=N or N:u,u,... */
			book_anim = true;
			anim_shelf = atoi(argv[i] + 14);
			const char *c = strchr(argv[i] + 14, ':');
			anim_times = c ? c + 1 : NULL;
		} else if (strcmp(argv[i], "--apps") == 0) {
			/* What went on which binder, and why. Look at this before
			 * believing any picture of a bookshelf. */
			desk_apps_init(false);
			const struct desk_app_list *l = desk_apps_acquire();
			printf("%d applications on the shelf, from %d files (%d not for a menu)\n\n",
				l->n, l->n_files, l->n_hidden);
			for (int sh = 0; sh < DESK_SHELF_COUNT; sh++) {
				const struct desk_shelf_info *si = &l->shelf[sh];
				printf("== %-12s %-16s %3d\n", si->label_en, si->label_ja, si->count);
				for (int k = 0; k < si->count; k++) {
					const struct desk_app *a = &l->apps[si->first + k];
					printf("   %-34s %-28s %s%s\n", a->name, a->id,
						a->icon_file[0] ? "icon" : "initial ",
						a->icon_file[0] ? "" : a->initial);
				}
			}
			desk_apps_release(l);
			desk_apps_shutdown();
			return 0;
		} else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
			printf(PREVIEW_USAGE);
			return 0;
		} else {
			fprintf(stderr, PREVIEW_USAGE);
			return 1;
		}
	}
	if (calendar) {
		return write_calendar(path, w, h);
	}
	if (memo) {
		return write_memo(path, w, h);
	}
	if (plymouth) {
		return write_plymouth(plymouth, plymouth_scale > 0.5 ? plymouth_scale : 2.5);
	}
	if (boot) {
		return write_boot(path, w, h, boot);
	}
	if (lock) {
		return write_lock(path, w, h);
	}
	if (lock_film) {
		return write_lock_film(path, w, h);
	}
	if (agenda) {
		return write_agenda(path, w, h);
	}
	if (book) {
		return write_book(path, w, h);
	}
	if (book_anim) {
		return write_book_anim(path, w, h, anim_shelf, anim_times);
	}
	/* a file has to be complete, so wait for the ray tracer */
	desk_scene_warm(w, h, false);
	cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
	cairo_t *cr = cairo_create(surf);
	if (post) {
		/* A post box with nothing in it says nothing about what a letter
		 * looks like, so the still gets some. */
		desk_apps_init(false);
		static struct desk_note notes[5] = {
			{ 1, "Kate", "Unsaved changes",
			  "draw.c has been modified since you last saved it.",
			  "", "org.kde.kate", 0, 1, false, false, 0, { "" }, { "" }, false },
			{ 2, "Firefox", "Download finished", "wlroots-0.18.2.tar.gz",
			  "", "firefox", 0, 2, false, false, 0, { "" }, { "" }, false },
			{ 3, "Calendar", "Standup in 10 minutes", "Room 2, as always.",
			  "", "org.gnome.Calendar", 0, 1, false, false, 0, { "" }, { "" }, false },
			{ 4, "Files", "Copy complete", "1,204 items to /backup",
			  "", "org.gnome.Nautilus", 0, 1, true, false, 0, { "" }, { "" }, false },
			{ 5, "Power", "Battery low", "12% remaining",
			  "", "", 0, 2, true, false, 0, { "" }, { "" }, false },
		};
		desk_draw_post(cr, w, h, notes, 5, 1, 1.0, 0.0, NULL);
	} else if (console) {
		struct desk_console_state st = { .wifi_on = true, .volume = 0.62,
			.brightness = 0.80, .screen = 1.0, .warm = 1.0, .clock = 12.0, .pressed = -1,
			.antenna = getenv("DESK_AERIAL") ? atof(getenv("DESK_AERIAL")) : 1.0,
			.choose_down = -1, .choose_open = -1 };
		/* the guarded set has four states worth photographing, and no way
		 * to click one up from here */
		const char *e;
		if ((e = getenv("DESK_KEY")) != NULL) {
			st.key = atof(e);
		}
		if ((e = getenv("DESK_GUARD")) != NULL) {
			st.guard = atof(e);
		}
		if ((e = getenv("DESK_PRESSED")) != NULL) {
			st.pressed = atoi(e);
		}
		if ((e = getenv("DESK_DYING")) != NULL) {
			st.dying = atof(e);
		}
		/* a laptop's screen, its light turned to this */
		if ((e = getenv("DESK_BACKLIGHT")) != NULL) {
			st.screen = atof(e);
			st.screen_ok = true;
		}
		/* The tube draws a history, and a history nobody has watched yet is
		 * a flat line -- which is not what the instrument looks like. Run
		 * the beam across it a few times before taking the picture. */
		cairo_surface_t *warm = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
		cairo_t *wc = cairo_create(warm);
		for (int i = 0; i < 56; i++) {
			st.clock = 12.0 + i * 0.11;
			desk_draw_console(wc, w, h, &st, -1);
		}
		cairo_destroy(wc);
		cairo_surface_destroy(warm);
		st.clock = 12.0 + 56 * 0.11;
		desk_draw_console(cr, w, h, &st, -1);
	} else if (shelf) {
		desk_apps_init(false);
		desk_draw_shelf(cr, w, h, 3, 1.0, -1);
		desk_draw_shelf_gadgets(cr, w, h, time(NULL));
	} else {
		desk_mat_settle(w);   /* the prints under a clear mat, read for this size */
		desk_draw_desktop(cr, w, h, time(NULL), demo, drawer);
	}
	cairo_status_t st = cairo_surface_write_to_png(surf, path);
	cairo_destroy(cr);
	cairo_surface_destroy(surf);
	if (st != CAIRO_STATUS_SUCCESS) {
		fprintf(stderr, "failed to write %s\n", path);
		return 1;
	}
	printf("wrote %s (%dx%d)\n", path, w, h);
	return 0;
}
