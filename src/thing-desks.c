/* ================================================================
 * The desks' tabs: more than one desk (wm.c, desks_*).
 *
 * Every desk the paper can lie on has a tab of leather standing out on the screen's left edge,
 * one under the other, each its own colour with its number stamped in gold: the one in front
 * of you now stands out further, and lighter. A click on another's tab slides the row of desks
 * along until that one is in front of you; a window let go of on a tab goes to that desk. The
 * tabs lie over what is folded on the desk and under the windows: one over them hides them, as
 * a sheet would. They stay where they are as the desks go by, as the things at the back do.
 * With one desk there are none.
 * When another desk comes in front of you, its tab comes out as the other's goes back in.
 * ================================================================ */

#include "thing.h"
#include "desk.h"
#include "fonts.h"
#include "i18n.h"

#include <linux/input-event-codes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <wlr/types/wlr_buffer.h>
#include <wlr/types/wlr_scene.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define DESKS_TABS 4

/* each desk's tab: green, oxblood, navy, mustard */
static const double LEATHER[DESKS_TABS][3] = {
	{ 0.19, 0.36, 0.27 }, { 0.42, 0.15, 0.16 }, { 0.15, 0.23, 0.39 }, { 0.58, 0.45, 0.16 },
};

/* how far a tab stands out from the screen's edge, in points: the desk in front of you's, the
 * others' */
#define TAB_OUT_ON 38.0
#define TAB_OUT_OFF 26.0

static struct {
	struct wlr_scene_buffer *node;
	int n, now, w, h, x0, y0;   /* what the picture is of, and where it lies */
	double pt;                  /* pixels to a point */
	double box[DESKS_TABS][4];  /* each tab, on the screen: x, y, w, h */
	double out[DESKS_TABS];     /* how far each stands out now (it goes in and out), points */
	double at;                  /* when they last moved */
} g;

/* where the tabs go: a stack on the desk's left edge, below the middle */
static void layout(struct desk_server *server, int n, int now)
{
	struct wlr_box wa = work_area(server);
	double pt = desk_px_per_pt(desk_width(server));
	double th = 30.0 * pt, gap = 8.0 * pt;
	double stack = n * th + (n - 1) * gap;
	double top = wa.y + wa.height * 0.58 - stack * 0.5;
	g.pt = pt;
	for (int k = 0; k < n; k++) {
		if (g.out[k] <= 0.0) {
			g.out[k] = k == now ? TAB_OUT_ON : TAB_OUT_OFF;
		}
		double out = g.out[k] * pt;
		g.box[k][0] = wa.x;
		g.box[k][1] = top + k * (th + gap);
		g.box[k][2] = out;
		g.box[k][3] = th;
	}
}

static void tab_path(cairo_t *cr, double x, double y, double w, double h, double r)
{
	cairo_new_path(cr);
	cairo_move_to(cr, x - r, y);
	cairo_line_to(cr, x + w - r, y);
	cairo_arc(cr, x + w - r, y + r, r, -M_PI / 2.0, 0.0);
	cairo_line_to(cr, x + w, y + h - r);
	cairo_arc(cr, x + w - r, y + h - r, r, 0.0, M_PI / 2.0);
	cairo_line_to(cr, x - r, y + h);
	cairo_close_path(cr);
}

/* the tabs, drawn into a picture of the stack (its top left at x0, y0 on the screen) */
static cairo_surface_t *paint(int n, int *x0, int *y0)
{
	double pt = g.pt, pad = 10.0 * pt;
	double x = g.box[0][0], y = g.box[0][1] - pad;
	double w = TAB_OUT_ON * pt + pad, h = g.box[n - 1][1] + g.box[n - 1][3] - g.box[0][1] + pad * 2.0;
	int iw = (int)ceil(w), ih = (int)ceil(h);
	cairo_surface_t *s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, iw, ih);
	if (cairo_surface_status(s) != CAIRO_STATUS_SUCCESS) {
		cairo_surface_destroy(s);
		return NULL;
	}
	cairo_t *cr = cairo_create(s);
	cairo_translate(cr, -x, -y);
	double r = 7.0 * pt;
	for (int k = n - 1; k >= 0; k--) {
		const double *b = g.box[k];
		const double *c = LEATHER[k];
		/* how far out it is, from the others' (0) to the one on the desk's (1) */
		double on = fmin(1.0, fmax(0.0, (g.out[k] - TAB_OUT_OFF) / (TAB_OUT_ON - TAB_OUT_OFF)));
		/* its shadow on the desk, a little down and to the right */
		for (int i = 4; i >= 1; i--) {
			tab_path(cr, b[0], b[1] + 1.5 * pt, b[2] + i * 0.8 * pt, b[3] + i * 0.6 * pt, r);
			cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.05);
			cairo_fill(cr);
		}
		/* the leather, lit from the lamp above and to the right */
		tab_path(cr, b[0], b[1], b[2], b[3], r);
		double lit = 0.86 + 0.32 * on;
		cairo_pattern_t *lg = cairo_pattern_create_linear(0.0, b[1], 0.0, b[1] + b[3]);
		cairo_pattern_add_color_stop_rgb(lg, 0.0, fmin(1.0, c[0] * lit * 1.25),
			fmin(1.0, c[1] * lit * 1.25), fmin(1.0, c[2] * lit * 1.25));
		cairo_pattern_add_color_stop_rgb(lg, 1.0, c[0] * lit * 0.78, c[1] * lit * 0.78,
			c[2] * lit * 0.78);
		cairo_set_source(cr, lg);
		cairo_fill_preserve(cr);
		cairo_pattern_destroy(lg);
		cairo_set_source_rgba(cr, 0.05, 0.03, 0.02, 0.55);
		cairo_set_line_width(cr, 0.8 * pt);
		cairo_stroke(cr);
		/* the stitching round its edge */
		tab_path(cr, b[0], b[1] + 3.2 * pt, b[2] - 3.2 * pt, b[3] - 6.4 * pt, r * 0.6);
		double dash[2] = { 2.4 * pt, 1.8 * pt };
		cairo_set_dash(cr, dash, 2, 0.0);
		cairo_set_source_rgba(cr, 0.93, 0.86, 0.68, 0.45 + 0.25 * on);
		cairo_set_line_width(cr, 0.7 * pt);
		cairo_stroke(cr);
		cairo_set_dash(cr, NULL, 0, 0.0);
		/* its number, stamped in gold */
		char num[12];
		snprintf(num, sizeof num, "%d", k + 1);
		desk_font_select(cr, DESK_FONT_ENGRAVE, num, true, false);
		cairo_set_font_size(cr, 15.0 * pt);
		cairo_text_extents_t e;
		desk_text_extents(cr, num, &e);
		double tx = b[0] + b[2] - 13.0 * pt - e.width * 0.5 - e.x_bearing;
		double ty = b[1] + b[3] * 0.5 - e.height * 0.5 - e.y_bearing;
		cairo_move_to(cr, tx + 0.6 * pt, ty + 0.7 * pt);
		cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.45);
		desk_text_show(cr, num);
		cairo_move_to(cr, tx, ty);
		cairo_set_source_rgb(cr, 0.86 + 0.12 * on, 0.72 + 0.12 * on, 0.40 + 0.08 * on);
		desk_text_show(cr, num);
	}
	cairo_destroy(cr);
	cairo_surface_flush(s);
	*x0 = (int)floor(x);
	*y0 = (int)floor(y);
	return s;
}

static void put(struct desk_server *server, cairo_surface_t *s, int x, int y)
{
	struct wlr_scene_tree *tree = desk_tabs_layer(server);
	if (!s || !tree) {
		if (s) {
			cairo_surface_destroy(s);
		}
		if (g.node) {
			wlr_scene_node_destroy(&g.node->node);
			g.node = NULL;
		}
		return;
	}
	struct desk_buf *b = buf_create(cairo_image_surface_get_width(s), cairo_image_surface_get_height(s));
	cairo_set_source_surface(b->cr, s, 0, 0);
	cairo_set_operator(b->cr, CAIRO_OPERATOR_SOURCE);
	cairo_paint(b->cr);
	cairo_surface_destroy(s);
	scene_put(&g.node, tree, b, x, y, NULL);
	/* only a picture: the hand goes through it to what decides (desks_hand_down) */
	g.node->point_accepts_input = shadow_accepts;
}

/* The tabs going in and out: the one whose desk has come in front of you out, the rest in, a
 * quarter of a second or so, quickly at first. True while they are still going. */
static bool tabs_move(int n, int now)
{
	double t = monotonic_sec();
	double dt = g.at > 0.0 ? fmin(0.05, fmax(0.0, t - g.at)) : 0.0;
	g.at = t;
	bool flat = desk_gfx_level() == DESK_GFX_2D;
	bool moving = false;
	for (int k = 0; k < n; k++) {
		double want = k == now ? TAB_OUT_ON : TAB_OUT_OFF;
		if (g.out[k] <= 0.0 || flat) {
			g.out[k] = want;
			continue;
		}
		g.out[k] += (want - g.out[k]) * (1.0 - exp(-dt * 13.0));
		if (fabs(want - g.out[k]) < 0.05) {
			g.out[k] = want;
		} else {
			moving = true;
		}
	}
	return moving;
}

/* Drawn again whenever what it shows has changed: the desks, the one in front of you, the desk's
 * size, and every frame while the tabs go in and out. */
static void desks_tick(struct desk_server *server)
{
	int n = desk_pads(server), now = desk_pad_now(server);
	int w = desk_width(server), h = desk_height(server);
	if (n > DESKS_TABS) {
		n = DESKS_TABS;
	}
	bool moving = n >= 2 && tabs_move(n, now);
	if (moving) {
		server_schedule_frames(server);
	}
	if (!moving && n == g.n && now == g.now && w == g.w && h == g.h && (g.node || n < 2)) {
		return;
	}
	g.n = n;
	g.now = now;
	g.w = w;
	g.h = h;
	if (n < 2 || w < 8 || !desk_tabs_layer(server)) {
		put(server, NULL, 0, 0);
		return;
	}
	layout(server, n, now);
	int x0 = 0, y0 = 0;
	cairo_surface_t *s = paint(n, &x0, &y0);
	g.x0 = x0;
	g.y0 = y0;
	put(server, s, x0, y0);
}

/* the tab under the hand, or -1 */
static int tab_at(struct desk_server *server)
{
	struct wlr_cursor *c = desk_cursor(server);
	if (g.n < 2 || !g.node || desk_busy(server) || desk_window_under(server)) {
		return -1;
	}
	for (int k = 0; k < g.n; k++) {
		const double *b = g.box[k];
		if (c->x >= b[0] && c->x <= b[0] + b[2] && c->y >= b[1] && c->y <= b[1] + b[3]) {
			return k;
		}
	}
	return -1;
}

int desk_tab_at(double x, double y)
{
	if (g.n < 2 || !g.node) {
		return -1;
	}
	for (int k = 0; k < g.n; k++) {
		const double *b = g.box[k];
		if (x >= b[0] && x <= b[0] + b[2] && y >= b[1] && y <= b[1] + b[3]) {
			return k;
		}
	}
	return -1;
}

static bool desks_hand_down(struct desk_server *server, uint32_t button)
{
	int k = tab_at(server);
	if (k < 0 || button != BTN_LEFT) {
		return false;
	}
	/* (the one already in front of you: nothing more to do, but the click is the tab's) */
	desk_pad_go(server, k);
	return true;
}

static bool desks_hand_here(struct desk_server *server)
{
	return tab_at(server) >= 0;
}

static void desks_screen_changed(struct desk_server *server)
{
	g.w = g.h = -1;   /* laid out again on the next frame */
	(void)server;
}

const struct desk_thing desk_thing_desks = {
	.name = "desks",
	.hand_down = desks_hand_down,
	.hand_here = desks_hand_here,
	.tick = desks_tick,
	.screen_changed = desks_screen_changed,
};
