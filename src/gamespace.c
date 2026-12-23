/* The game space, drawn (include/gamespace.h). */
#define _DEFAULT_SOURCE
#include "compat.h"
#include "gamespace.h"
#include "desk.h"
#include "fonts.h"
#include "i18n.h"

#include <dlfcn.h>
#include <pthread.h>
#include <stdatomic.h>
#include <limits.h>
#include <stdint.h>
#include <strings.h>
#include <math.h>
#include <pango/pangocairo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>

#include "gamespace-art.h"
#if !defined GS_HAVE_GLOSS || !defined GS_HAVE_TURNED
#error "art/gamespace/gamespace-art.h is from before 2026-12-15: cut a new bake (art/gamespace/cut.py)"
#endif

/* the room's floor and the lock screen's ceiling (draw.c RM_FLOOR, lk_room) */
#define GS_FLOOR (-19.0)
#define GS_CEILING 48.5

enum desk_gs_tv desk_gs_tv_parse(const char *s)
{
	if (s && !strcmp(s, "tube")) {
		return DESK_GS_TV_TUBE;
	}
	if (s && !strcmp(s, "cabinet")) {
		return DESK_GS_TV_CABINET;
	}
	return DESK_GS_TV_FLAT;
}

/* ---- the pictures ---- */

/* Each TV look has its own wall: the board under it is made for it
 * (2026-12-12), and so is
 * where everything on and in the board is. Only the look in use is held
 * (2026-12-15: with its shines and the cases' sides, a look's pictures are
 * some 45 MB; all three were held before, from the first time the GAMES
 * board was drawn). */
static struct {
	bool tried, ok;
	int look;                      /* whose pictures these are (-1 none yet) */
	cairo_surface_t *base, *cases, *near;   /* (near: the console up close, or none) */
	/* (2026-12-15) the cases' shine, their sides, the stand's cover's
	 * shine: or none, the art from before */
	cairo_surface_t *gloss, *sides, *stand;
	/* the cases turned to show their covers as rendered where they stand,
	 * their shine, their shadows: read the first time a shelf has one */
	cairo_surface_t *turned, *turned_gloss, *turned_shadow;
	bool turned_tried;
	cairo_surface_t *open, *open_gloss, *disc, *disc_gloss;
	/* the boards words are painted on (2026-12-13): the way back to ALL APPS on the wall,
	 * the way here from the bookcase, the board leant in a bay; all three, or the brass
	 * plates as before */
	cairo_surface_t *sign_wall, *sign_games, *board;
	bool signs, signs_tried;
	int present;                   /* the game space's pictures are there at all: -1 not looked yet */
} A = { .look = -1, .present = -1 };

/* the look the tables are read for (desk_gs_set_look; the drawing that is
 * given the TV sets it too) */
static int g_look;

static int look_of(int tv)
{
	return tv < 0 || tv >= DESK_GS_TV_LOOKS ? 0 : tv;
}

void desk_gs_set_look(int tv)
{
	g_look = look_of(tv);
}

/* Where the board back to ALL APPS hangs (desk_gs_set_sign_place): its nail as far from where it
 * was made, in the picture's pixels -- lower on the left, its board clear of the first case on the
 * board whichever TV stands there; lower on the right, under the clock and clear of the console */
static const double SIGN_AT[DESK_GS_SIGN_PLACES][2] = { { 0.0, 0.0 }, { -55.3, 207.6 }, { 1449.7, 212.6 } };
static const char *const SIGN_NAMES[DESK_GS_SIGN_PLACES] = { "left", "lower_left", "lower_right" };
static int g_sign_at;

int desk_gs_sign_parse(const char *s)
{
	for (int i = 0; s && i < DESK_GS_SIGN_PLACES; i++) {
		if (!strcasecmp(s, SIGN_NAMES[i])) {
			return i;
		}
	}
	return -1;
}

const char *desk_gs_sign_name(int place)
{
	return place >= 0 && place < DESK_GS_SIGN_PLACES ? SIGN_NAMES[place] : SIGN_NAMES[0];
}

void desk_gs_set_sign_place(int place)
{
	g_sign_at = place >= 0 && place < DESK_GS_SIGN_PLACES ? place : 0;
}

static cairo_surface_t *art_png(const char *file)
{
	char path[PATH_MAX];
	if (!desk_art_find("gamespace", file, path, sizeof path)) {
		return NULL;
	}
	cairo_surface_t *s = cairo_image_surface_create_from_png(path);
	if (cairo_surface_status(s) != CAIRO_STATUS_SUCCESS) {
		cairo_surface_destroy(s);
		return NULL;
	}
	return s;
}

/* ---- read ahead (2026-12-19) ----
 *
 * The room's pictures are some 45 MB once read, and reading them (PNG) took a third of a second on the
 * desk's own thread: the first time the bookcase was opened, as its GAMES board asked for all of them.
 * Now the board reads only its own (desk_gs_signs), and the rest are read on a thread of their own
 * from then (desk_gs_read_ahead), while the bookcase comes up; the turn to the game space takes them
 * from it (waiting for what is left, if it is not done). Only a file's own picture is read there; what
 * is kept, checked and let go is decided here on the desk's thread, as before. */
static const char *const LOOK_NAME[DESK_GS_TV_LOOKS] = { "flat", "tube", "cabinet" };
static const char *const AHEAD_FIXED[] = { "gs-case.png", "gs-case-gloss.png", "gs-disc.png", "gs-disc-gloss.png" };
static const char *const AHEAD_LOOK[] = { "base", "cases", "near", "cases-gloss", "cases-sides", "stand-gloss" };
#define AHEAD_N (int)(sizeof AHEAD_FIXED / sizeof AHEAD_FIXED[0] + sizeof AHEAD_LOOK / sizeof AHEAD_LOOK[0])
/* Read by one hand, and at a lower priority than the desk's own (2026-12-19): read by three
 * at once, they took the processor from the bookcase coming up -- frames of 70 ms of which 9 were
 * the desk's own work -- and the turn's first frame was no shorter for it (its 50 ms are the
 * turn's two pictures being drawn, gs_turn_ends). AHEAD_HANDS, as many as there may be. */
#define AHEAD_HANDS 1
static struct {
	pthread_t th[AHEAD_HANDS];
	int hands;                     /* how many were started */
	atomic_int state;              /* 0 nothing, 1 reading */
	int look;
	char file[AHEAD_N][64];
	int hand_of[AHEAD_N];          /* which hand reads it (-1: none, it is read when wanted) */
	cairo_surface_t *s[AHEAD_N];
} g_ahead;

static void *ahead_run(void *arg)
{
	int hand = (int)(intptr_t)arg;
	/* (behind whatever the desk itself has to draw) */
	if (setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), 10) != 0) {
		/* (left as it is) */
	}
	for (int i = 0; i < AHEAD_N; i++) {
		if (g_ahead.hand_of[i] == hand && g_ahead.file[i][0]) {
			g_ahead.s[i] = art_png(g_ahead.file[i]);
		}
	}
	return NULL;
}

/* what was read ahead, its threads done with (waited for); for ahead_get */
static void ahead_join(void)
{
	if (atomic_load(&g_ahead.state) == 1) {
		for (int h = 0; h < g_ahead.hands; h++) {
			pthread_join(g_ahead.th[h], NULL);
		}
		g_ahead.hands = 0;
		atomic_store(&g_ahead.state, 0);
	}
}

/* the picture of that file, if it was read ahead (taken: it is not kept there) */
static cairo_surface_t *ahead_get(const char *file)
{
	ahead_join();
	for (int i = 0; i < AHEAD_N; i++) {
		if (g_ahead.s[i] && !strcmp(g_ahead.file[i], file)) {
			cairo_surface_t *s = g_ahead.s[i];
			g_ahead.s[i] = NULL;
			g_ahead.file[i][0] = '\0';
			return s;
		}
	}
	return NULL;
}

/* (what was read ahead and not taken: a look given up before the turn) */
static void ahead_drop(void)
{
	ahead_join();
	for (int i = 0; i < AHEAD_N; i++) {
		if (g_ahead.s[i]) {
			cairo_surface_destroy(g_ahead.s[i]);
			g_ahead.s[i] = NULL;
		}
		g_ahead.file[i][0] = '\0';
	}
}

void desk_gs_read_ahead(void)
{
	if (atomic_load(&g_ahead.state) == 1 || (A.tried && A.look == g_look) || !desk_gs_present()) {
		return;
	}
	ahead_drop();
	int n = 0;
	if (!A.tried) {
		for (size_t i = 0; i < sizeof AHEAD_FIXED / sizeof AHEAD_FIXED[0]; i++) {
			snprintf(g_ahead.file[n++], sizeof g_ahead.file[0], "%s", AHEAD_FIXED[i]);
		}
	}
	if (A.look != g_look) {
		for (size_t i = 0; i < sizeof AHEAD_LOOK / sizeof AHEAD_LOOK[0]; i++) {
			snprintf(g_ahead.file[n++], sizeof g_ahead.file[0], "gs-%s-%s.png", AHEAD_LOOK[i], LOOK_NAME[g_look]);
		}
	}
	if (n == 0) {
		return;
	}
	g_ahead.look = g_look;
	/* shared out by size, the biggest first, each to the hand with the least so far */
	off_t size[AHEAD_N], load[AHEAD_HANDS] = { 0 };
	for (int i = 0; i < AHEAD_N; i++) {
		char path[PATH_MAX];
		struct stat st;
		size[i] = i < n && desk_art_find("gamespace", g_ahead.file[i], path, sizeof path)
			&& stat(path, &st) == 0 ? st.st_size : 0;
		g_ahead.hand_of[i] = -1;
	}
	for (int k = 0; k < n; k++) {
		int big = -1;
		for (int i = 0; i < n; i++) {
			if (g_ahead.hand_of[i] < 0 && (big < 0 || size[i] > size[big])) {
				big = i;
			}
		}
		int h = 0;
		for (int j = 1; j < AHEAD_HANDS; j++) {
			h = load[j] < load[h] ? j : h;
		}
		g_ahead.hand_of[big] = h;
		load[h] += size[big] + 1;
	}
	atomic_store(&g_ahead.state, 1);
	g_ahead.hands = 0;
	for (int h = 0; h < AHEAD_HANDS; h++) {
		if (pthread_create(&g_ahead.th[g_ahead.hands], NULL, ahead_run, (void *)(intptr_t)h) != 0) {
			/* (no thread to be had: that hand's share read here, now) */
			ahead_run((void *)(intptr_t)h);
			continue;
		}
		g_ahead.hands++;
	}
	if (g_ahead.hands == 0) {
		atomic_store(&g_ahead.state, 0);
	}
}

/* a picture of the room: read ahead, or read now */
static cairo_surface_t *room_png(const char *file)
{
	cairo_surface_t *s = ahead_get(file);
	return s ? s : art_png(file);
}

/* a picture of a look: gs-NAME-LOOK.png */
static cairo_surface_t *look_png(const char *name, int look)
{
	char file[64];
	snprintf(file, sizeof file, "gs-%s-%s.png", name, LOOK_NAME[look]);
	return room_png(file);
}

bool desk_gs_present(void)
{
	if (A.present < 0) {
		char path[PATH_MAX];
		A.present = desk_art_find("gamespace", "gs-case.png", path, sizeof path) ? 1 : 0;
	}
	return A.present == 1;
}

static void let_go(cairo_surface_t **s)
{
	if (*s) {
		cairo_surface_destroy(*s);
		*s = NULL;
	}
}

/* the pictures of the look g_look, the last look's let go */
static bool look_art(void)
{
	if (A.look == g_look) {
		return A.base && A.cases;
	}
	cairo_surface_t **held[] = { &A.base, &A.cases, &A.near, &A.gloss, &A.sides, &A.stand, &A.turned,
		&A.turned_gloss, &A.turned_shadow };
	for (size_t i = 0; i < sizeof held / sizeof held[0]; i++) {
		let_go(held[i]);
	}
	A.turned_tried = false;
	A.look = g_look;
	A.base = look_png("base", g_look);
	A.cases = look_png("cases", g_look);
	A.near = look_png("near", g_look);
	if (A.near && cairo_image_surface_get_width(A.near) != GS_NEAR_W) {
		/* (not the one this was built with: the wall made bigger instead) */
		let_go(&A.near);
	}
	if (A.base && (cairo_image_surface_get_width(A.base) != GS_W || cairo_image_surface_get_height(A.base) != GS_H)) {
		let_go(&A.base);
	}
	A.gloss = look_png("cases-gloss", g_look);
	A.sides = look_png("cases-sides", g_look);
	A.stand = look_png("stand-gloss", g_look);
	return A.base && A.cases;
}

/* the boards the words are painted on: only these, for the bookcase's GAMES board (the rest of the
 * room is read ahead from then: desk_gs_read_ahead) */
static void signs_art(void)
{
	if (A.signs_tried) {
		return;
	}
	A.signs_tried = true;
#ifdef GS_HAVE_SIGNS
	A.sign_wall = art_png("gs-sign-wall.png");
	A.sign_games = art_png("gs-sign-games.png");
	A.board = art_png("gs-board.png");
	A.signs = A.sign_wall && A.sign_games && A.board
		&& cairo_image_surface_get_width(A.sign_wall) == (int)GS_SIGN_BOX[2]
		&& cairo_image_surface_get_width(A.sign_games) == GS_GSIGN_W
		&& cairo_image_surface_get_width(A.board) == GS_BOARD_PW;
#endif
}

bool desk_gs_ready(void)
{
	if (!A.tried) {
		A.tried = true;
		A.open = room_png("gs-case.png");
		A.ok = A.open != NULL;
		A.open_gloss = room_png("gs-case-gloss.png");
		A.disc = room_png("gs-disc.png");
		A.disc_gloss = room_png("gs-disc-gloss.png");
		if (A.disc && (cairo_image_surface_get_width(A.disc) != GS_DISC_BOX[2]
				|| cairo_image_surface_get_height(A.disc) != GS_DISC_BOX[3])) {
			let_go(&A.disc);
		}
		signs_art();
	}
	bool ok = A.ok && look_art();
	/* (anything read ahead for a look given up meanwhile) */
	ahead_drop();
	return ok;
}

/* the turned cases' pictures for the look whose pictures are held (read
 * when a shelf first has one: most have none), or false (the art from
 * before: they are drawn as solids) */
static bool turned_art(void)
{
	if (!A.turned_tried) {
		A.turned_tried = true;
		A.turned = look_png("turned", A.look);
		A.turned_gloss = look_png("turned-gloss", A.look);
		A.turned_shadow = look_png("turned-shadow", A.look);
	}
	return A.turned && A.turned_shadow;
}

/* ---- small sums ---- */

static double clamp01(double x)
{
	return x < 0.0 ? 0.0 : x > 1.0 ? 1.0 : x;
}

static double smooth(double e0, double e1, double x)
{
	double t = clamp01((x - e0) / (e1 - e0));
	return t * t * (3.0 - 2.0 * t);
}

static void v_norm(double v[3])
{
	double l = sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
	if (l > 0) {
		v[0] /= l;
		v[1] /= l;
		v[2] /= l;
	}
}

static double v_dot(const double a[3], const double b[3])
{
	return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static void v_cross(const double a[3], const double b[3], double o[3])
{
	o[0] = a[1] * b[2] - a[2] * b[1];
	o[1] = a[2] * b[0] - a[0] * b[2];
	o[2] = a[0] * b[1] - a[1] * b[0];
}

/* A camera turned to the right of straight ahead (the back wall) by yaw and
 * up from straight down by pitch, as draw.c's are (room_cam_shelf): ww
 * forward, uu to the right, vv up the frame. */
static void cam_turned(double yaw, double pitch, double ww[3], double uu[3], double vv[3])
{
	double sp = sin(pitch), cp = cos(pitch);
	ww[0] = sp * sin(yaw);
	ww[1] = -cp;
	ww[2] = -sp * cos(yaw);
	uu[0] = cos(yaw);
	uu[1] = 0.0;
	uu[2] = sin(yaw);
	v_cross(uu, ww, vv);
}

/* the turn and the lift of the camera the wall was rendered through */
static void wall_angles(double *yaw, double *pitch)
{
	double d[3] = { GS_AT_X - GS_EYE_X, GS_AT_Y - GS_EYE_Y, GS_AT_Z - GS_EYE_Z };
	v_norm(d);
	*yaw = atan2(d[0], -d[2]);
	*pitch = acos(fmax(-1.0, fmin(1.0, -d[1])));
}

/* The wall's picture through its own camera: a room point to its pixels. */
static bool photo_px(const double p[3], double *x, double *y)
{
	double yaw, pitch, ww[3], uu[3], vv[3];
	wall_angles(&yaw, &pitch);
	cam_turned(yaw, pitch, ww, uu, vv);
	double d[3] = { p[0] - GS_EYE_X, p[1] - GS_EYE_Y, p[2] - GS_EYE_Z };
	double dw = v_dot(d, ww);
	if (dw < 1e-3) {
		return false;
	}
	*x = (0.5 + (v_dot(d, uu) / dw) / GS_FOV_X) * GS_W;
	*y = (0.5 - (v_dot(d, vv) / dw) / GS_FOV_Y) * GS_H;
	return true;
}

/* ---- the wall on the screen ---- */

/* What a screen has to show of the wall: the tallest of the TVs and the
 * clock's rim at the top, the bookcase's foot at the bottom, its ends and
 * the clock at the sides (in the picture's pixels: x0, y0, x1, y1). The
 * same whichever TV stands there, so that the wall does not move when it
 * is changed. */
static void subject(double b[4])
{
	double r = hypot(GS_CLOCK[1][0] - GS_CLOCK[0][0], GS_CLOCK[1][1] - GS_CLOCK[0][1]) / 0.86;
	double x0 = 1e9, x1 = -1e9, top = 1e9, bot = -1e9;
	for (int i = 0; i < 6; i++) {
		for (int k = 0; k < 4; k++) {
			x0 = fmin(x0, GS_BAY[g_look][i][k][0]);
			x1 = fmax(x1, GS_BAY[g_look][i][k][0]);
			top = fmin(top, GS_BAY[g_look][i][k][1]);
			bot = fmax(bot, GS_BAY[g_look][i][k][1]);
		}
	}
	double side = (x1 - x0) * 0.06;
	double up = GS_CLOCK[0][1] - r * 1.18;
	up = fmin(up, GS_TV_TOP[g_look] - (bot - top) * 0.10);
	b[0] = fmin(x0 - side, GS_CLOCK[0][0] - r * 1.25);
	b[2] = fmax(x1 + side, GS_CLOCK[0][0] + r * 1.25);
#ifdef GS_HAVE_SIGNS
	/* and the board back to ALL APPS on the wall left of the TV, as the clock is on its right --
	 * or wherever else it has been hung (SIGN_AT) */
	b[0] = fmin(b[0], GS_SIGN_BOX[0] + SIGN_AT[g_sign_at][0] - GS_SIGN_BOX[2] * 0.08);
	if (g_sign_at) {
		b[2] = fmax(b[2], GS_SIGN_BOX[0] + SIGN_AT[g_sign_at][0] + GS_SIGN_BOX[2] * 1.08);
	}
#endif
	b[1] = up;
	/* the plinth and a little floor in front of it */
	b[3] = bot + (bot - top) * 0.20;
}

/* The turn's picture of the wall is this much more of it than the screen
 * shows, round what it shows (as far as the picture goes): the eye on its
 * way there, and the spring carrying it a little past, see more of the wall
 * than the screen does at the end. g_wide is it while that is drawn. */
#define GS_TURN_WIDE 1.40
static double g_wide = 1.0;
/* while the eye goes up to the console and back: the part of the picture
 * the screen shows then (desk_gs_draw_fly_view) */
static bool g_crop_on;
static double g_crop[4];

/* The part of the picture a screen w x h shows: the subject whole, as big
 * as it will go, inside the picture (x, y, width, height). */
static void view_crop(int w, int h, double c[4])
{
	if (g_crop_on) {
		memcpy(c, g_crop, sizeof g_crop);
		return;
	}
	double a = (double)w / (h > 0 ? h : 1);
	double b[4];
	subject(b);
	double sw = b[2] - b[0], sh = b[3] - b[1];
	double ch = fmax(sh * 1.03, sw * 1.03 / a), cw = ch * a;
	if (cw > GS_W) {
		cw = GS_W;
		ch = cw / a;
	}
	if (ch > GS_H) {
		ch = GS_H;
		cw = ch * a;
	}
	double x = (b[0] + b[2]) * 0.5 - cw * 0.5, y = (b[1] + b[3]) * 0.5 - ch * 0.5;
	x = fmax(0.0, fmin(GS_W - cw, x));
	y = fmax(0.0, fmin(GS_H - ch, y));
	if (g_wide > 1.0) {
		double cx = x + cw * 0.5, cy = y + ch * 0.5;
		cw = fmin(cw * g_wide, GS_W);
		ch = cw / a;
		if (ch > GS_H) {
			ch = GS_H;
			cw = ch * a;
		}
		x = fmax(0.0, fmin(GS_W - cw, cx - cw * 0.5));
		y = fmax(0.0, fmin(GS_H - ch, cy - ch * 0.5));
	}
	c[0] = x;
	c[1] = y;
	c[2] = cw;
	c[3] = ch;
}

struct xf {
	double s, ox, oy;   /* screen = picture * s + o */
};

static void view_xf(int w, int h, struct xf *x)
{
	double c[4];
	view_crop(w, h, c);
	x->s = w / c[2];
	x->ox = -c[0] * x->s;
	x->oy = -c[1] * x->s;
}

static void at(const struct xf *x, const double p[2], double *sx, double *sy)
{
	*sx = p[0] * x->s + x->ox;
	*sy = p[1] * x->s + x->oy;
}

/* ---- a case as the solid it is (drawn further down: case_solid) ---- */

struct case_xf {
	double s, ox, oy;    /* screen = case picture * s + o */
};

struct case_pose {
	double at[3];   /* where its own middle (the open case's) is */
	double yaw;     /* turned about the upright: 0 cover to the eye, pi/2 spine */
	double tip;     /* its top towards the eye */
	double open;    /* the cover: 0 shut, 1 open flat */
	bool wall;      /* on a shelf of the wall: in the wall's room (units), not the case picture's */
};

struct case_view {
	double f, cx, cy;     /* the case picture's camera: f to a unit away, its middle */
	struct case_xf xf;    /* the picture on the screen */
	bool wall;            /* seen by the wall's camera instead ... */
	struct xf wx;         /* ... the wall's picture onto the screen (or the sheet) */
};

static void case_world(const struct case_pose *p, const double l[3], double o[3]);
static void case_screen(const struct case_view *v, const double r[3], double o[2]);
static void case_solid(cairo_t *cr, const struct case_view *v, const struct case_pose *p,
	const struct desk_game *g, const char *note, bool disc, double bbox[4]);

void desk_gs_wall_cam(int w, int h, const struct desk_gs_cam *shelf, struct desk_gs_cam *out)
{
	double yaw, pitch, c[4];
	wall_angles(&yaw, &pitch);
	view_crop(w, h, c);
	*out = *shelf;
	out->eye[0] = GS_EYE_X;
	out->eye[1] = GS_EYE_Y;
	out->eye[2] = GS_EYE_Z;
	cam_turned(yaw, pitch, out->ww, out->uu, out->vv);
	out->fov_x = c[2] / GS_W * GS_FOV_X;
	out->fov_y = c[3] / GS_H * GS_FOV_Y;
	out->off_x = ((c[0] + c[2] * 0.5) / GS_W - 0.5) * GS_FOV_X;
	out->off_y = (0.5 - (c[1] + c[3] * 0.5) / GS_H) * GS_FOV_Y;
}

/* ---- a game's own picture: its colour, its logo or icon, its name ---- */

static cairo_surface_t *g_pic_s;
static char g_pic_path[512];

static cairo_surface_t *pic_of(const struct desk_game *g)
{
	const char *p = g->logo[0] ? g->logo : g->icon;
	if (!p[0]) {
		return NULL;
	}
	size_t len = strlen(p);
	if (len < 4 || strcasecmp(p + len - 4, ".png")) {
		return NULL;
	}
	if (g_pic_s && !strcmp(g_pic_path, p)) {
		return g_pic_s;
	}
	if (g_pic_s) {
		cairo_surface_destroy(g_pic_s);
		g_pic_s = NULL;
	}
	cairo_surface_t *s = cairo_image_surface_create_from_png(p);
	if (cairo_surface_status(s) != CAIRO_STATUS_SUCCESS) {
		cairo_surface_destroy(s);
		return NULL;
	}
	g_pic_s = s;
	snprintf(g_pic_path, sizeof g_pic_path, "%s", p);
	return s;
}

/* ---- where a game is from: its case and its band ----
 *
 * The cases of that time: the
 * plastic in a colour of its own, and across the top of the cover (and the
 * top of the spine) a band of that colour with the name of what it is for.
 * Here the name is where the game is from, in plain letters (no one's mark). */
struct from_style {
	double plastic[3];     /* the case */
	double band[3];        /* the band across the top */
	double ink[3];         /* the word on it */
};

static const struct from_style STYLE[DESK_GAME_FROMS] = {
	[DESK_GAME_DESK] = { { 0.90, 0.90, 0.91 }, { 0.82, 0.83, 0.85 }, { 0.30, 0.31, 0.34 } },
	[DESK_GAME_STEAM] = { { 0.15, 0.19, 0.26 }, { 0.11, 0.20, 0.32 }, { 0.80, 0.89, 0.98 } },
	[DESK_GAME_EPIC] = { { 0.10, 0.10, 0.11 }, { 0.16, 0.16, 0.17 }, { 0.95, 0.95, 0.95 } },
	[DESK_GAME_GOG] = { { 0.26, 0.14, 0.32 }, { 0.36, 0.18, 0.45 }, { 0.97, 0.93, 1.00 } },
	[DESK_GAME_LUTRIS] = { { 0.28, 0.16, 0.08 }, { 0.66, 0.36, 0.12 }, { 1.00, 0.96, 0.90 } },
};

static const struct from_style *style_of(enum desk_game_from from)
{
	return &STYLE[from >= 0 && from < DESK_GAME_FROMS ? from : DESK_GAME_DESK];
}

/* ---- the pictures of covers ----
 *
 * Steam's tall covers are JPEG, which nothing the desk is built with reads.
 * gdk-pixbuf does, and is wherever there is a desktop: it is opened the
 * first time a cover is wanted (nothing new to build against), and without
 * it a cover is the game's colour and its picture, as before. */
static struct {
	bool tried;
	void *(*load)(const char *, int, int, int, void **);
	int (*w)(const void *), (*h)(const void *), (*stride)(const void *), (*chans)(const void *);
	unsigned char *(*pixels)(const void *);
	void (*unref)(void *);
} PB;

static bool pixbuf_init(void)
{
	if (PB.tried) {
		return PB.load != NULL;
	}
	PB.tried = true;
	void *lib = dlopen("libgdk_pixbuf-2.0.so.0", RTLD_LAZY | RTLD_LOCAL);
	void *gobj = dlopen("libgobject-2.0.so.0", RTLD_LAZY | RTLD_LOCAL);
	if (!lib || !gobj) {
		return false;
	}
	*(void **)&PB.load = dlsym(lib, "gdk_pixbuf_new_from_file_at_scale");
	*(void **)&PB.w = dlsym(lib, "gdk_pixbuf_get_width");
	*(void **)&PB.h = dlsym(lib, "gdk_pixbuf_get_height");
	*(void **)&PB.stride = dlsym(lib, "gdk_pixbuf_get_rowstride");
	*(void **)&PB.chans = dlsym(lib, "gdk_pixbuf_get_n_channels");
	*(void **)&PB.pixels = dlsym(lib, "gdk_pixbuf_get_pixels");
	*(void **)&PB.unref = dlsym(gobj, "g_object_unref");
	if (!PB.w || !PB.h || !PB.stride || !PB.chans || !PB.pixels || !PB.unref) {
		PB.load = NULL;
	}
	return PB.load != NULL;
}

/* a picture file as a surface, no bigger than mw x mh: PNG by cairo, the
 * rest through gdk-pixbuf */
static cairo_surface_t *picture_load(const char *path, int mw, int mh)
{
	size_t len = strlen(path);
	if (len > 4 && !strcasecmp(path + len - 4, ".png")) {
		cairo_surface_t *s = cairo_image_surface_create_from_png(path);
		if (cairo_surface_status(s) == CAIRO_STATUS_SUCCESS) {
			return s;
		}
		cairo_surface_destroy(s);
		return NULL;
	}
	if (!pixbuf_init()) {
		return NULL;
	}
	void *pb = PB.load(path, mw, mh, 1, NULL);
	if (!pb) {
		return NULL;
	}
	int w = PB.w(pb), h = PB.h(pb), st = PB.stride(pb), ch = PB.chans(pb);
	const unsigned char *px = PB.pixels(pb);
	cairo_surface_t *s = NULL;
	if (w > 0 && h > 0 && (ch == 3 || ch == 4)) {
		s = cairo_image_surface_create(ch == 4 ? CAIRO_FORMAT_ARGB32 : CAIRO_FORMAT_RGB24, w, h);
		unsigned char *d = cairo_image_surface_get_data(s);
		int ds = cairo_image_surface_get_stride(s);
		for (int y = 0; y < h; y++) {
			const unsigned char *r = px + (size_t)y * st;
			uint32_t *o = (uint32_t *)(d + (size_t)y * ds);
			for (int x = 0; x < w; x++, r += ch) {
				uint32_t a = ch == 4 ? r[3] : 255;
				/* (premultiplied, as cairo keeps it) */
				uint32_t rr = r[0] * a / 255, gg = r[1] * a / 255, bb = r[2] * a / 255;
				o[x] = a << 24 | rr << 16 | gg << 8 | bb;
			}
		}
		cairo_surface_mark_dirty(s);
	}
	PB.unref(pb);
	return s;
}

/* the covers read so far (a missing one kept as missing, not tried again) */
#define COVERS 32
static struct {
	char path[512];
	cairo_surface_t *s;
	unsigned used;
} g_cov[COVERS];
static unsigned g_cov_clock;

static cairo_surface_t *cover_of(const struct desk_game *g)
{
	if (!g->cover[0]) {
		return NULL;
	}
	int slot = 0;
	for (int i = 0; i < COVERS; i++) {
		if (g_cov[i].path[0] && !strcmp(g_cov[i].path, g->cover)) {
			g_cov[i].used = ++g_cov_clock;
			return g_cov[i].s;
		}
		if (g_cov[i].used < g_cov[slot].used) {
			slot = i;
		}
	}
	if (g_cov[slot].s) {
		cairo_surface_destroy(g_cov[slot].s);
	}
	snprintf(g_cov[slot].path, sizeof g_cov[slot].path, "%s", g->cover);
	g_cov[slot].s = picture_load(g->cover, 400, 600);
	g_cov[slot].used = ++g_cov_clock;
	return g_cov[slot].s;
}

static PangoLayout *text_layout(cairo_t *cr, const char *text, enum desk_font f, double px, bool bold,
	double width)
{
	PangoLayout *lay = pango_cairo_create_layout(cr);
	PangoFontDescription *fd = pango_font_description_new();
	pango_font_description_set_family(fd, desk_font_family_wide(f, text));
	pango_font_description_set_absolute_size(fd, px * PANGO_SCALE);
	if (bold) {
		pango_font_description_set_weight(fd, PANGO_WEIGHT_BOLD);
	}
	pango_layout_set_font_description(lay, fd);
	pango_font_description_free(fd);
	if (width > 0) {
		pango_layout_set_width(lay, (int)(width * PANGO_SCALE));
		pango_layout_set_wrap(lay, PANGO_WRAP_WORD_CHAR);
	}
	pango_layout_set_text(lay, text, -1);
	return lay;
}

/* text at (x, y), its top; returns its width and height */
static void text_at(cairo_t *cr, const char *text, enum desk_font f, double px, bool bold, double x, double y,
	double width, double *tw, double *th)
{
	PangoLayout *lay = text_layout(cr, text, f, px, bold, width);
	int w, h;
	pango_layout_get_pixel_size(lay, &w, &h);
	cairo_move_to(cr, x, y);
	pango_cairo_show_layout(cr, lay);
	g_object_unref(lay);
	if (tw) {
		*tw = w;
	}
	if (th) {
		*th = h;
	}
}

/* Its picture in a box w x h (a cover, a label): the game's colour deepening
 * downward, its logo or icon in the middle, its name across the top. */
/* A word in a band, as large as the band takes it (no wider than wide) */
static void band_word(cairo_t *cr, const char *word, double cx, double cy, double px, double wide)
{
	PangoLayout *lay = text_layout(cr, word, DESK_FONT_ENGRAVE, px, true, -1);
	int iw, ih;
	pango_layout_get_pixel_size(lay, &iw, &ih);
	double k = iw > wide ? wide / iw : 1.0;
	cairo_save(cr);
	cairo_translate(cr, cx, cy);
	cairo_scale(cr, k, k);
	cairo_move_to(cr, -iw * 0.5, -ih * 0.5);
	pango_cairo_show_layout(cr, lay);
	cairo_restore(cr);
	g_object_unref(lay);
}

/* Its cover, w x h: across the top the band of where it is from, with its
 * word; under it the game's own cover (Steam's tall picture), or its colour
 * and its picture (and its name, when name). */
static void cover_paint(cairo_t *cr, double w, double h, const struct desk_game *g, bool name)
{
	const struct from_style *st = style_of(g->from);
	double band = h * 0.115;
	cairo_save(cr);
	cairo_rectangle(cr, 0, band, w, h - band);
	cairo_clip(cr);
	cairo_surface_t *cov = cover_of(g);
	if (cov) {
		/* its own cover, filling what is under the band */
		double pw = cairo_image_surface_get_width(cov), ph = cairo_image_surface_get_height(cov);
		double k = fmax(w / pw, (h - band) / ph);
		cairo_translate(cr, (w - pw * k) * 0.5, band + (h - band - ph * k) * 0.5);
		cairo_scale(cr, k, k);
		cairo_set_source_surface(cr, cov, 0, 0);
		cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
		cairo_paint(cr);
		cairo_restore(cr);
	} else {
		cairo_pattern_t *gr = cairo_pattern_create_linear(0, band, 0, h);
		cairo_pattern_add_color_stop_rgb(gr, 0.0, fmin(1, g->r * 1.5 + 0.10), fmin(1, g->g * 1.5 + 0.10),
			fmin(1, g->b * 1.5 + 0.10));
		cairo_pattern_add_color_stop_rgb(gr, 0.6, g->r, g->g, g->b);
		cairo_pattern_add_color_stop_rgb(gr, 1.0, g->r * 0.45, g->g * 0.45, g->b * 0.45);
		cairo_set_source(cr, gr);
		cairo_paint(cr);
		cairo_pattern_destroy(gr);
		cairo_surface_t *pic = pic_of(g);
		double mid = band + (h - band) * 0.50;
		if (pic) {
			double pw = cairo_image_surface_get_width(pic), ph = cairo_image_surface_get_height(pic);
			double box = fmin(w * 0.66, (h - band) * 0.42);
			double k = fmin(box / pw, box / ph);
			cairo_save(cr);
			cairo_translate(cr, (w - pw * k) * 0.5, mid - ph * k * 0.5);
			cairo_scale(cr, k, k);
			cairo_set_source_surface(cr, pic, 0, 0);
			cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
			cairo_paint(cr);
			cairo_restore(cr);
		} else {
			/* no picture: its first letter, large */
			char first[8] = "";
			const char *n = g->name;
			size_t k = 1;
			while (n[k] && ((unsigned char)n[k] & 0xC0) == 0x80) {
				k++;
			}
			snprintf(first, sizeof first, "%.*s", (int)k, n);
			cairo_set_source_rgba(cr, 1, 1, 1, 0.85);
			PangoLayout *lay = text_layout(cr, first, DESK_FONT_DISPLAY, h * 0.28, true, -1);
			int iw, ih;
			pango_layout_get_pixel_size(lay, &iw, &ih);
			cairo_move_to(cr, (w - iw) * 0.5, mid - ih * 0.5);
			pango_cairo_show_layout(cr, lay);
			g_object_unref(lay);
		}
		if (name) {
			cairo_set_source_rgba(cr, 0, 0, 0, 0.30);
			cairo_rectangle(cr, 0, band, w, h * 0.15);
			cairo_fill(cr);
			cairo_set_source_rgba(cr, 1, 0.97, 0.9, 0.95);
			PangoLayout *lay = text_layout(cr, g->name, DESK_FONT_DISPLAY, h * 0.052, true, w * 0.9);
			pango_layout_set_alignment(lay, PANGO_ALIGN_CENTER);
			pango_layout_set_ellipsize(lay, PANGO_ELLIPSIZE_END);
			pango_layout_set_height(lay, -2);
			int iw, ih;
			pango_layout_get_pixel_size(lay, &iw, &ih);
			cairo_move_to(cr, w * 0.05, band + h * 0.075 - ih * 0.5);
			pango_cairo_show_layout(cr, lay);
			g_object_unref(lay);
		}
		cairo_restore(cr);
	}
	/* the band, lit from above, a line under it */
	cairo_pattern_t *bg = cairo_pattern_create_linear(0, 0, 0, band);
	cairo_pattern_add_color_stop_rgb(bg, 0.0, fmin(1, st->band[0] * 1.18 + 0.03), fmin(1, st->band[1] * 1.18 + 0.03),
		fmin(1, st->band[2] * 1.18 + 0.03));
	cairo_pattern_add_color_stop_rgb(bg, 1.0, st->band[0] * 0.90, st->band[1] * 0.90, st->band[2] * 0.90);
	cairo_set_source(cr, bg);
	cairo_rectangle(cr, 0, 0, w, band);
	cairo_fill(cr);
	cairo_pattern_destroy(bg);
	cairo_set_source_rgba(cr, 0, 0, 0, 0.30);
	cairo_rectangle(cr, 0, band - h * 0.006, w, h * 0.006);
	cairo_fill(cr);
	cairo_set_source_rgb(cr, st->ink[0], st->ink[1], st->ink[2]);
	band_word(cr, desk_games_from_name(g->from), w * 0.5, band * 0.5, band * 0.62, w * 0.86);
}

/* An affine through three corners: (0,0) to a, (1,0) to b, (0,1) to d. */
static void quad_matrix(cairo_matrix_t *m, const double a[2], const double b[2], const double d[2])
{
	cairo_matrix_init(m, b[0] - a[0], b[1] - a[1], d[0] - a[0], d[1] - a[1], a[0], a[1]);
}

static void quad_path(cairo_t *cr, const double q[4][2])
{
	cairo_move_to(cr, q[0][0], q[0][1]);
	for (int i = 1; i < 4; i++) {
		cairo_line_to(cr, q[i][0], q[i][1]);
	}
	cairo_close_path(cr);
}

/* ---- the wall with its games: the picture, made once for what is on it ---- */

static cairo_surface_t *g_sheet;
static uint64_t g_sheet_key;

static uint64_t fnv_str(uint64_t h, const char *s);

static uint64_t sheet_key(const struct desk_game *games, int n, int tv)
{
	uint64_t h = 1469598103934665603ull ^ (uint64_t)tv ^ ((uint64_t)n << 8);
	for (int i = 0; i < n && i < DESK_GAMES_MAX; i++) {
		h = fnv_str(h, games[i].id);
		h = fnv_str(h, games[i].shelf);
		h = fnv_str(h, games[i].cover);
		h = (h ^ (uint64_t)games[i].from) * 1099511628211ull;
		h = (h ^ (uint64_t)(games[i].r * 255) ^ ((uint64_t)(games[i].g * 255) << 8)) * 1099511628211ull;
	}
	return h;
}

/* A case's spine, face on, fw x fh (upright): a label at the top, the
 * game's colour, a dark foot, and its title down it (2026-12-12) -- read with the head turned to the
 * right, as spines are; Chinese, Japanese and Korean stand upright down it,
 * as they do on a spine of their own. */
static void spine_face_paint(cairo_t *cr, double fw, double fh, const struct desk_game *g)
{
	double c[3] = { fmin(1.0, g->r * 1.25 + 0.04), fmin(1.0, g->g * 1.25 + 0.04), fmin(1.0, g->b * 1.25 + 0.04) };
	const struct from_style *st = style_of(g->from);
	double y0 = fh * 0.16, y1 = fh * 0.87;
	cairo_save(cr);
	/* the band of where it is from, its word down it as the title is */
	cairo_set_source_rgb(cr, st->band[0], st->band[1], st->band[2]);
	cairo_rectangle(cr, 0, 0, fw, y0);
	cairo_fill(cr);
	cairo_set_source_rgba(cr, 0, 0, 0, 0.30);
	cairo_rectangle(cr, 0, y0 - fh * 0.004, fw, fh * 0.004);
	cairo_fill(cr);
	{
		cairo_save(cr);
		cairo_set_source_rgb(cr, st->ink[0], st->ink[1], st->ink[2]);
		cairo_translate(cr, fw * 0.5, y0 * 0.5);
		cairo_rotate(cr, M_PI / 2);
		band_word(cr, desk_games_from_name(g->from), 0, 0, fw * 0.46, y0 * 0.86);
		cairo_restore(cr);
	}
	/* the colour, a little rounder in the middle across */
	cairo_pattern_t *gr = cairo_pattern_create_linear(0, 0, fw, 0);
	cairo_pattern_add_color_stop_rgb(gr, 0.0, c[0] * 0.86, c[1] * 0.86, c[2] * 0.86);
	cairo_pattern_add_color_stop_rgb(gr, 0.45, c[0], c[1], c[2]);
	cairo_pattern_add_color_stop_rgb(gr, 1.0, c[0] * 0.84, c[1] * 0.84, c[2] * 0.84);
	cairo_set_source(cr, gr);
	cairo_rectangle(cr, 0, y0, fw, y1 - y0);
	cairo_fill(cr);
	cairo_pattern_destroy(gr);
	cairo_set_source_rgb(cr, c[0] * 0.45, c[1] * 0.45, c[2] * 0.45);
	cairo_rectangle(cr, 0, y1, fw, fh - y1);
	cairo_fill(cr);
	/* the title */
	double lum = 0.30 * c[0] + 0.59 * c[1] + 0.11 * c[2];
	if (lum < 0.55) {
		cairo_set_source_rgb(cr, 0.97, 0.95, 0.90);
	} else {
		cairo_set_source_rgb(cr, 0.13, 0.11, 0.09);
	}
	double len = (y1 - y0) * 0.90, px = fw * 0.50;
	cairo_translate(cr, fw * 0.5, y0 + (y1 - y0) * 0.05);
	cairo_rotate(cr, M_PI / 2);
	PangoLayout *lay = text_layout(cr, g->name, DESK_FONT_UI, px, true, -1);
	PangoContext *pc = pango_layout_get_context(lay);
	pango_context_set_base_gravity(pc, PANGO_GRAVITY_AUTO);
	pango_context_set_gravity_hint(pc, PANGO_GRAVITY_HINT_NATURAL);
	pango_layout_context_changed(lay);
	int iw, ih;
	pango_layout_get_pixel_size(lay, &iw, &ih);
	if (iw > len) {
		/* smaller, down to two thirds; then cut short */
		double k = fmax(0.66, len / iw);
		PangoFontDescription *fd = pango_font_description_copy(pango_layout_get_font_description(lay));
		pango_font_description_set_absolute_size(fd, px * k * PANGO_SCALE);
		pango_layout_set_font_description(lay, fd);
		pango_font_description_free(fd);
		pango_layout_set_width(lay, (int)(len * PANGO_SCALE));
		pango_layout_set_ellipsize(lay, PANGO_ELLIPSIZE_END);
		pango_layout_get_pixel_size(lay, &iw, &ih);
	}
	cairo_move_to(cr, (len - iw) * 0.5, -ih * 0.5);
	pango_cairo_show_layout(cr, lay);
	g_object_unref(lay);
	cairo_restore(cr);
}

/* A case in its place: the blank case of the picture, its spine dyed with
 * its face (spine_face_paint): the light it was rendered in stays on it. */
static void spine_paint(cairo_t *cr, int k, const struct desk_game *g)
{
	const struct gs_slot *s = &GS_SLOT[g_look][k];
	cairo_save(cr);
	quad_path(cr, s->q);
	cairo_clip(cr);
	cairo_set_source_surface(cr, A.cases, GS_BOX_CASES[g_look][0], GS_BOX_CASES[g_look][1]);
	cairo_paint(cr);
	double fw = hypot(s->q[1][0] - s->q[0][0], s->q[1][1] - s->q[0][1]);
	double fh = hypot(s->q[3][0] - s->q[0][0], s->q[3][1] - s->q[0][1]);
	cairo_matrix_t m;
	quad_matrix(&m, s->q[0], s->q[1], s->q[3]);
	cairo_transform(cr, &m);
	cairo_scale(cr, 1.0 / fw, 1.0 / fh);
	cairo_push_group(cr);
	spine_face_paint(cr, fw, fh, g);
	cairo_pop_group_to_source(cr);
	cairo_set_operator(cr, CAIRO_OPERATOR_MULTIPLY);
	cairo_paint(cr);
	cairo_restore(cr);
	/* its top, where it shows over the spine: the case's plastic */
	const struct from_style *st = style_of(g->from);
	double top[4][2] = { { s->q[0][0], s->q[0][1] }, { s->q[1][0], s->q[1][1] },
		{ s->top[1][0], s->top[1][1] }, { s->top[0][0], s->top[0][1] } };
	cairo_save(cr);
	quad_path(cr, top);
	cairo_clip(cr);
	cairo_set_operator(cr, CAIRO_OPERATOR_MULTIPLY);
	cairo_set_source_rgb(cr, st->plastic[0], st->plastic[1], st->plastic[2]);
	cairo_paint(cr);
	cairo_restore(cr);
	/* the shine of its plastic, over the dye (2026-12-15) */
	if (A.gloss) {
		cairo_save(cr);
		quad_path(cr, s->q);
		quad_path(cr, top);
		cairo_set_fill_rule(cr, CAIRO_FILL_RULE_WINDING);
		cairo_clip(cr);
		cairo_set_operator(cr, CAIRO_OPERATOR_ADD);
		cairo_set_source_surface(cr, A.gloss, GS_BOX_CASES[g_look][0], GS_BOX_CASES[g_look][1]);
		cairo_paint(cr);
		cairo_restore(cr);
	}
}

/* The side of the case in place k the eye sees, where the place beside it
 * is empty (2026-12-15: it showed nothing there, the case as thin as a
 * card): the side of the blank case rendered with its neighbours out, dyed
 * with its cover -- the front cover on its right, as a case stands spine
 * out; the back, the game's colour darkened, on its left. */
static void side_paint(cairo_t *cr, int k, const struct desk_game *g)
{
	const struct gs_slot *s = &GS_SLOT[g_look][k];
	if (!A.sides || !s->side) {
		return;
	}
	cairo_save(cr);
	quad_path(cr, s->sq);
	cairo_clip(cr);
	cairo_set_source_surface(cr, A.sides, GS_BOX_CASES[g_look][0], GS_BOX_CASES[g_look][1]);
	cairo_paint(cr);
	/* the cover's edge by the spine at the front, its far edge at the back */
	cairo_matrix_t m;
	quad_matrix(&m, s->sq[0], s->sq[1], s->sq[3]);
	cairo_transform(cr, &m);
	cairo_scale(cr, 1.0 / 135.0, 1.0 / 190.0);
	cairo_push_group(cr);
	if (s->side > 0) {
		cover_paint(cr, 135.0, 190.0, g, false);
	} else {
		const struct from_style *st = style_of(g->from);
		cairo_set_source_rgb(cr, g->r * 0.55 + 0.06, g->g * 0.55 + 0.06, g->b * 0.55 + 0.06);
		cairo_paint(cr);
		cairo_set_source_rgb(cr, st->band[0], st->band[1], st->band[2]);
		cairo_rectangle(cr, 0, 0, 135.0, 190.0 * 0.115);
		cairo_fill(cr);
	}
	cairo_pop_group_to_source(cr);
	cairo_set_operator(cr, CAIRO_OPERATOR_MULTIPLY);
	cairo_paint(cr);
	cairo_restore(cr);
}

/* the places with a case standing in them, and those whose side shows
 * (sheet()) */
static bool g_stands[GS_SLOTS], g_side_shows[GS_SLOTS];

static uint64_t fnv_str(uint64_t h, const char *s)
{
	for (; *s; s++) {
		h = (h ^ (unsigned char)*s) * 1099511628211ull;
	}
	return (h ^ 0xff) * 1099511628211ull;
}

/* ---- the shelves: the games by shelf, row by row ----
 *
 * The six rows are read as a page is (the upper rows across the bays, then
 * the lower); each shelf -- the player's own ones first, then where the
 * games are from -- starts a row of its own, a label at its front, and runs
 * on into the next when it is full. A row with room to spare has its first
 * cases turned to show their covers, as many as the room takes. */

#define SHELF_ROWS 6
static const int ROW_BAY[SHELF_ROWS] = { 0, 1, 2, 0, 1, 2 };
static const int ROW_UP[SHELF_ROWS] = { 1, 1, 1, 0, 0, 0 };   /* (GS_SLOT's row: 1 the upper) */
#define TURN_A (M_PI / 4.0)          /* a case turned this far round from spine out */
#define TURN_GAP 0.25                /* between one turned case and the next (room units) */

struct place {
	int row;              /* -1: no room for it */
	bool turned;
	int turn;             /* turned: the first in its row (0) or the next */
	int slot;             /* spine out: its place (GS_SLOT) */
	struct case_pose pose;  /* turned: as a case on the wall */
};

static struct place g_place[DESK_GAMES_MAX];
static struct {
	int row;
	char name[48];
} g_label[SHELF_ROWS];
static int g_labels;
static uint64_t g_layout_key;

/* the places in a row, left to right */
static int row_slots(int row, int out[GS_SLOTS])
{
	int n = 0;
	for (int i = 0; i < GS_SLOTS; i++) {
		if (GS_SLOT[g_look][i].bay == ROW_BAY[row] && GS_SLOT[g_look][i].row == ROW_UP[row]) {
			out[n++] = i;
		}
	}
	/* (in the table bay by bay, upper row first, left to right: already so) */
	return n;
}

/* how wide a turned case stands on the shelf (room units) */
static double turned_width(void)
{
	return GS_SHELF_CASE_D * sin(TURN_A) + GS_SHELF_CASE_W * cos(TURN_A);
}

/* the turned case rendered where the turn-th of row stands (2026-12-15), or
 * NULL: no more than GS_TURN_MAX are */
static const struct gs_turned *turned_at(int row, int turn)
{
	if (row < 0 || row >= SHELF_ROWS || turn < 0 || turn >= GS_TURN_MAX) {
		return NULL;
	}
	return &GS_TURNED[g_look][ROW_BAY[row]][ROW_UP[row]][turn];
}

/* the turn-th turned case of a row, standing with its footprint's left end
 * at z, on the row's floor, its front at the front of the cases -- a little
 * off the 45 degrees and in from the front, as it was rendered there (put
 * there by a hand, 2026-12-15) */
static void turned_pose(int row, int turn, double z, struct case_pose *p)
{
	memset(p, 0, sizeof *p);
	p->wall = true;
	p->yaw = M_PI * 0.5 - TURN_A;
	double push = 0.0;
	const struct gs_turned *t = turned_at(row, turn);
	if (t) {
		p->yaw += t->yaw;
		push = t->push;
	}
	double T = GS_CASE_THICK, s = T * 0.5, W = GS_CASE_HALF_W, H = GS_CASE_TALL;
	double lo[3] = { 1e9, 1e9, 1e9 };
	for (int i = 0; i < 8; i++) {
		double l[3] = { i & 1 ? T * 0.5 + W : T * 0.5, i & 2 ? s * 0.5 : -s * 1.5, i & 4 ? H * 0.5 : -H * 0.5 };
		double o[3];
		case_world(p, l, o);
		for (int k = 0; k < 3; k++) {
			lo[k] = fmin(lo[k], o[k]);
		}
	}
	double floor_y = GS_ROWS[ROW_UP[row]][0];
	p->at[0] = GS_CASE_FRONT[g_look] + push - lo[0];
	p->at[1] = floor_y - lo[1];
	p->at[2] = z - lo[2];
}

static const char *shelf_of(const struct desk_game *g)
{
	return desk_games_shelf_name(g);
}

static double board_foot(void);
static double board_dim(int i);
static struct gs_board_at { int row; double z; } *board_place(void);

static void layout(const struct desk_game *games, int n)
{
	uint64_t key = 14695981039346656037ull ^ (uint64_t)n ^ ((uint64_t)g_look << 40);
	for (int i = 0; i < n; i++) {
		key = fnv_str(key, games[i].id);
		key = fnv_str(key, games[i].shelf);
		key = (key ^ (uint64_t)games[i].from) * 1099511628211ull;
	}
	if (key == g_layout_key) {
		return;
	}
	g_layout_key = key;
	g_labels = 0;
	/* (all: those past n are read by the hole a case leaves, hole_paint) */
	for (int i = 0; i < DESK_GAMES_MAX; i++) {
		g_place[i].row = -1;
	}
	/* the shelves in order: the player's own (by name), then where the
	 * games are from */
	char names[DESK_GAMES_MAX][48];
	int nn = 0;
	for (int pass = 0; pass < 2; pass++) {
		for (int i = 0; i < n && i < DESK_GAMES_MAX; i++) {
			if ((pass == 0) != (games[i].shelf[0] != '\0')) {
				continue;
			}
			const char *nm = shelf_of(&games[i]);
			bool have = false;
			for (int k = 0; k < nn && !have; k++) {
				have = !strcmp(names[k], nm);
			}
			if (!have && nn < DESK_GAMES_MAX) {
				snprintf(names[nn++], sizeof names[0], "%s", nm);
			}
		}
		if (pass == 0) {
			/* the player's own by name */
			for (int a = 0; a < nn; a++) {
				for (int b = a + 1; b < nn; b++) {
					if (strcasecmp(names[b], names[a]) < 0) {
						char t[48];
						memcpy(t, names[a], sizeof t);
						memcpy(names[a], names[b], sizeof t);
						memcpy(names[b], t, sizeof t);
					}
				}
			}
		}
	}
	/* (where they are from in a fixed order: Steam, Epic, GOG, Lutris, the desk's own) */
	{
		int own = 0;
		while (own < nn) {
			bool is_own = false;
			for (int i = 0; i < n && !is_own; i++) {
				is_own = games[i].shelf[0] && !strcmp(games[i].shelf, names[own]);
			}
			if (!is_own) {
				break;
			}
			own++;
		}
		static const enum desk_game_from ORDER[] = { DESK_GAME_STEAM, DESK_GAME_EPIC, DESK_GAME_GOG,
			DESK_GAME_LUTRIS, DESK_GAME_DESK };
		int k = own;
		for (size_t o = 0; o < sizeof ORDER / sizeof ORDER[0]; o++) {
			struct desk_game probe;
			memset(&probe, 0, sizeof probe);
			probe.from = ORDER[o];
			const char *nm = shelf_of(&probe);
			for (int j = k; j < nn; j++) {
				if (!strcmp(names[j], nm)) {
					char t[48];
					memcpy(t, names[k], sizeof t);
					memcpy(names[k], names[j], sizeof t);
					memcpy(names[j], t, sizeof t);
					k++;
					break;
				}
			}
		}
	}
	/* The board to put a game in leans after the last of them (2026-12-13), where the next one
	 * would go: its room is kept in that row (not turned into covers); if the row has none, at
	 * the start of the next; if there is no next, nowhere (the brass plate instead). */
	struct gs_board_at *bd = board_place();
	bd->row = -1;
	double keep = desk_gs_signs() ? board_foot() : 0.0;
	int row = 0;
	if (nn == 0 && keep > 0.0) {
		bd->row = 0;
		bd->z = GS_BAYS[ROW_BAY[0]][0] + 0.45;
	}
	for (int gi = 0; gi < nn && row < SHELF_ROWS; gi++) {
		int idx[DESK_GAMES_MAX], cnt = 0;
		for (int i = 0; i < n && i < DESK_GAMES_MAX; i++) {
			if (!strcmp(shelf_of(&games[i]), names[gi])) {
				idx[cnt++] = i;
			}
		}
		if (!cnt) {
			continue;
		}
		g_label[g_labels].row = row;
		memcpy(g_label[g_labels].name, names[gi], sizeof g_label[0].name);
		g_label[g_labels].name[sizeof g_label[0].name - 1] = '\0';
		g_labels++;
		int k = 0;
		while (k < cnt && row < SHELF_ROWS) {
			int slots[GS_SLOTS];
			int cap = row_slots(row, slots);
			int m = cnt - k < cap ? cnt - k : cap;
			/* the room to spare turned into covers: a turned case takes the
			 * room of this many spines */
			double tw = turned_width() + TURN_GAP;
			bool last = gi == nn - 1 && k + m == cnt;
			int spare = cap - m - (last && keep > 0.0 ? (int)ceil(keep / GS_SHELF_PITCH) : 0);
			int a = spare > 0 ? (int)floor(spare * GS_SHELF_PITCH / fmax(0.1, tw - GS_SHELF_PITCH)) : 0;
			a = a < 0 ? 0 : a > m ? m : a;
			double z0 = GS_BAYS[ROW_BAY[row]][0] + 0.2, z = z0 + 0.05;
			for (int j = 0; j < a; j++) {
				struct place *p = &g_place[idx[k + j]];
				p->row = row;
				p->turned = true;
				p->turn = j;
				turned_pose(row, j, z, &p->pose);
				z += tw;
			}
			int s0 = (int)ceil((z - z0) / GS_SHELF_PITCH - 1e-6);
			for (int j = a; j < m; j++) {
				int si = s0 + (j - a);
				struct place *p = &g_place[idx[k + j]];
				if (si >= cap) {
					break;
				}
				p->row = row;
				p->turned = false;
				p->slot = slots[si];
			}
			if (last && keep > 0.0) {
				/* past the last spine (or the last turned case) */
				double end = m - a > 0 ? z0 + (s0 + (m - a)) * GS_SHELF_PITCH : z;
				double z1 = GS_BAYS[ROW_BAY[row]][1] - 0.2;
				if (end + 0.3 + board_dim(0) <= z1) {
					bd->row = row;
					bd->z = end + 0.3;
				} else if (row + 1 < SHELF_ROWS) {
					bd->row = row + 1;
					bd->z = GS_BAYS[ROW_BAY[row + 1]][0] + 0.45;
				}
			}
			k += m;
			row++;
		}
	}
}

/* a game's place, or NULL (no room for it) */
static const struct place *place_of(int i)
{
	return i >= 0 && i < DESK_GAMES_MAX && g_place[i].row >= 0 ? &g_place[i] : NULL;
}

/* a turned case's outline on the screen (or the sheet): the box round it */
static void turned_box(const struct xf *x, const struct case_pose *p, double b[4])
{
	struct case_view v;
	memset(&v, 0, sizeof v);
	v.wall = true;
	v.wx = *x;
	double T = GS_CASE_THICK, s = T * 0.5, W = GS_CASE_HALF_W, H = GS_CASE_TALL;
	b[0] = b[1] = 1e9;
	b[2] = b[3] = -1e9;
	for (int i = 0; i < 8; i++) {
		double l[3] = { i & 1 ? T * 0.5 + W : T * 0.5, i & 2 ? s * 0.5 : -s * 1.5, i & 4 ? H * 0.5 : -H * 0.5 };
		double o[3], q[2];
		case_world(p, l, o);
		case_screen(&v, o, q);
		b[0] = fmin(b[0], q[0]);
		b[1] = fmin(b[1], q[1]);
		b[2] = fmax(b[2], q[0]);
		b[3] = fmax(b[3], q[1]);
	}
}

/* a turned case drawn on the wall (x: the wall's picture onto where it is drawn) */
static void turned_paint(cairo_t *cr, const struct xf *x, const struct case_pose *p, const struct desk_game *g)
{
	struct case_view v;
	memset(&v, 0, sizeof v);
	v.wall = true;
	v.wx = *x;
	/* its shadow on the shelf, under it and behind it */
	double b[4];
	turned_box(x, p, b);
	cairo_save(cr);
	cairo_pattern_t *sh = cairo_pattern_create_radial((b[0] + b[2]) * 0.5, b[3], 0,
		(b[0] + b[2]) * 0.5, b[3], (b[2] - b[0]) * 0.6);
	cairo_pattern_add_color_stop_rgba(sh, 0.0, 0, 0, 0, 0.45);
	cairo_pattern_add_color_stop_rgba(sh, 1.0, 0, 0, 0, 0.0);
	cairo_translate(cr, 0, 0);
	cairo_rectangle(cr, b[0] - (b[2] - b[0]) * 0.3, b[3] - (b[3] - b[1]) * 0.12, (b[2] - b[0]) * 1.6,
		(b[3] - b[1]) * 0.16);
	cairo_set_source(cr, sh);
	cairo_fill(cr);
	cairo_pattern_destroy(sh);
	cairo_restore(cr);
	case_solid(cr, &v, p, g, NULL, true, NULL);
}

/* the turned case of place p as it was rendered there (2026-12-15), or NULL:
 * drawn as a solid (the pictures not there, or one past those rendered) */
static const struct gs_turned *turned_of(const struct place *p)
{
	return p && p->turned && A.turned && A.turned_shadow ? turned_at(p->row, p->turn) : NULL;
}

/* a rendered turned case's outline: its cover, its spine, its top (each going
 * round the same way: fill it WINDING), the wall's picture through x */
static void turned_outline(cairo_t *cr, const struct xf *x, const struct gs_turned *t)
{
	const double (*const face[3])[2] = { t->cover, t->spine, t->top };
	for (int i = 0; i < 3; i++) {
		double q[4][2];
		for (int k = 0; k < 4; k++) {
			at(x, face[i][k], &q[k][0], &q[k][1]);
		}
		quad_path(cr, q);
	}
}

/* the labels at the front of the rows where shelves start */
static void labels_paint(cairo_t *cr, const struct xf *x)
{
	for (int i = 0; i < g_labels; i++) {
		int r = g_label[i].row;
		const double (*bq)[2] = GS_BAY[g_look][ROW_BAY[r] * 2 + ROW_UP[r]];
		/* on the front of the board under the row, at its left end: as
		 * deep as the board is (the upper rows' board is the one between
		 * the rows, the lower ones' the bottom), not over the row below */
		double fx, fy, rx, ry;
		at(x, bq[3], &fx, &fy);
		at(x, bq[2], &rx, &ry);
		double bw = rx - fx;
		double board;
		if (ROW_UP[r]) {
			double lx0, ly0;
			at(x, GS_BAY[g_look][ROW_BAY[r] * 2][0], &lx0, &ly0);
			board = ly0 - fy;
		} else {
			/* (the bottom board: 0.8 to the row's 6.9) */
			double ty, tx;
			at(x, bq[0], &tx, &ty);
			board = (fy - ty) * 0.8 / 6.9;
		}
		double hgt = fmax(board * 1.05, bw * 0.040);
		PangoLayout *lay = text_layout(cr, g_label[i].name, DESK_FONT_PRINT, hgt * 0.64, true, -1);
		int iw, ih;
		pango_layout_get_pixel_size(lay, &iw, &ih);
		double lw = fmin(bw * 0.6, iw + hgt * 0.9), lx = fx + bw * 0.04, ly = fy + (board - hgt) * 0.5;
		cairo_save(cr);
		/* a card in a brass holder, as on a library's shelf */
		cairo_set_source_rgba(cr, 0, 0, 0, 0.35);
		cairo_rectangle(cr, lx + hgt * 0.06, ly + hgt * 0.10, lw, hgt);
		cairo_fill(cr);
		cairo_pattern_t *br = cairo_pattern_create_linear(0, ly, 0, ly + hgt);
		cairo_pattern_add_color_stop_rgb(br, 0.0, 0.86, 0.68, 0.36);
		cairo_pattern_add_color_stop_rgb(br, 0.5, 0.62, 0.45, 0.20);
		cairo_pattern_add_color_stop_rgb(br, 1.0, 0.48, 0.34, 0.14);
		cairo_set_source(cr, br);
		cairo_rectangle(cr, lx, ly, lw, hgt);
		cairo_fill(cr);
		cairo_pattern_destroy(br);
		cairo_set_source_rgb(cr, 0.95, 0.92, 0.84);
		cairo_rectangle(cr, lx + hgt * 0.10, ly + hgt * 0.12, lw - hgt * 0.20, hgt * 0.76);
		cairo_fill(cr);
		cairo_rectangle(cr, lx + hgt * 0.10, ly + hgt * 0.12, lw - hgt * 0.20, hgt * 0.76);
		cairo_clip(cr);
		cairo_set_source_rgb(cr, 0.22, 0.18, 0.14);
		cairo_move_to(cr, lx + (lw - fmin(iw, lw - hgt * 0.3)) * 0.5, ly + (hgt - ih) * 0.5);
		pango_cairo_show_layout(cr, lay);
		cairo_restore(cr);
		g_object_unref(lay);
	}
}

/* the wall's own picture where a case was (its place empty), on the screen */
static void hole_paint(cairo_t *cr, int w, int h, int i)
{
	const struct place *p = place_of(i);
	if (!p) {
		return;
	}
	struct xf x;
	view_xf(w, h, &x);
	cairo_save(cr);
	const struct gs_turned *tu = turned_of(p);
	if (tu) {
		/* (as rendered: only where it was, the cases turned beside it
		 * put back over that as the sheet has them -- the nearer one
		 * hides a corner of it) */
		turned_outline(cr, &x, tu);
		cairo_set_fill_rule(cr, CAIRO_FILL_RULE_WINDING);
	} else if (p->turned) {
		double b[4];
		turned_box(&x, &p->pose, b);
		cairo_rectangle(cr, b[0] - 1, b[1] - 1, b[2] - b[0] + 2, b[3] - b[1] + 2);
	} else {
		const struct gs_slot *sl = &GS_SLOT[g_look][p->slot];
		double q[4][2], tq[4][2] = { { sl->q[0][0], sl->q[0][1] }, { sl->q[1][0], sl->q[1][1] },
			{ sl->top[1][0], sl->top[1][1] }, { sl->top[0][0], sl->top[0][1] } };
		for (int k = 0; k < 4; k++) {
			at(&x, sl->q[k], &q[k][0], &q[k][1]);
		}
		quad_path(cr, q);
		for (int k = 0; k < 4; k++) {
			at(&x, tq[k], &q[k][0], &q[k][1]);
		}
		quad_path(cr, q);
		if (g_side_shows[p->slot]) {
			/* (and its side, where it was painted) */
			for (int k = 0; k < 4; k++) {
				at(&x, sl->sq[k], &q[k][0], &q[k][1]);
			}
			quad_path(cr, q);
		}
		cairo_set_fill_rule(cr, CAIRO_FILL_RULE_WINDING);
	}
	cairo_clip(cr);
	cairo_translate(cr, x.ox, x.oy);
	cairo_scale(cr, x.s, x.s);
	cairo_set_source_surface(cr, A.base, 0, 0);
	cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
	cairo_paint(cr);
	cairo_restore(cr);
	if (tu && g_sheet) {
		const struct xf same = { 1.0, 0.0, 0.0 };
		for (int k = 0; k < DESK_GAMES_MAX; k++) {
			const struct gs_turned *o = k == i ? NULL : turned_of(place_of(k));
			if (!o || o->y > tu->y + tu->h || o->y + o->h < tu->y) {
				continue;
			}
			cairo_save(cr);
			cairo_translate(cr, x.ox, x.oy);
			cairo_scale(cr, x.s, x.s);
			turned_outline(cr, &same, o);
			cairo_set_fill_rule(cr, CAIRO_FILL_RULE_WINDING);
			cairo_clip(cr);
			cairo_set_source_surface(cr, g_sheet, 0, 0);
			cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
			cairo_paint(cr);
			cairo_restore(cr);
		}
	}
}

static bool turned_baked(cairo_t *cr, const struct desk_game *games, int n);

static cairo_surface_t *sheet(const struct desk_game *games, int n, int tv)
{
	tv = look_of(tv);
	g_look = tv;
	if (!desk_gs_ready()) {
		return NULL;
	}
	uint64_t key = sheet_key(games, n, tv);
	if (g_sheet && key == g_sheet_key) {
		return g_sheet;
	}
	if (!g_sheet) {
		g_sheet = cairo_image_surface_create(CAIRO_FORMAT_RGB24, GS_W, GS_H);
	}
	cairo_t *cr = cairo_create(g_sheet);
	cairo_set_source_surface(cr, A.base, 0, 0);
	cairo_paint(cr);
	/* the shelves: the turned cases as they were rendered where they stand
	 * (2026-12-15) -- first, their shadows on the room going under the spines
	 * and the sides standing there --, the spines in their places, the
	 * turned cases not rendered as solids (the far ones first: right to
	 * left, as the eye is to their left), the labels */
	layout(games, n);
	const struct xf same = { 1.0, 0.0, 0.0 };
	bool baked = turned_baked(cr, games, n);
	/* which places have a case, and which cases show a side: the place
	 * beside them on the side the eye sees empty, or the end of the row */
	memset(g_stands, 0, sizeof g_stands);
	memset(g_side_shows, 0, sizeof g_side_shows);
	for (int k = 0; k < n && k < DESK_GAMES_MAX; k++) {
		const struct place *p = place_of(k);
		if (p && !p->turned) {
			g_stands[p->slot] = true;
		}
	}
	for (int k = 0; k < n && k < DESK_GAMES_MAX; k++) {
		const struct place *p = place_of(k);
		if (!p || p->turned) {
			continue;
		}
		const struct gs_slot *sl = &GS_SLOT[g_look][p->slot];
		int nb = p->slot + sl->side;
		bool row = nb >= 0 && nb < GS_SLOTS && GS_SLOT[g_look][nb].bay == sl->bay
			&& GS_SLOT[g_look][nb].row == sl->row;
		g_side_shows[p->slot] = sl->side && (!row || !g_stands[nb]);
		if (g_side_shows[p->slot]) {
			side_paint(cr, p->slot, &games[k]);
		}
	}
	for (int k = 0; k < n && k < DESK_GAMES_MAX; k++) {
		const struct place *p = place_of(k);
		if (p && !p->turned) {
			spine_paint(cr, p->slot, &games[k]);
		}
	}
	for (int k = (n < DESK_GAMES_MAX ? n : DESK_GAMES_MAX) - 1; k >= 0; k--) {
		const struct place *p = place_of(k);
		if (p && p->turned && !(baked && turned_of(p))) {
			turned_paint(cr, &same, &p->pose, &games[k]);
		}
	}
	labels_paint(cr, &same);
	/* the one played last, face out on the stand: its cover over the blank
	 * one, which keeps the light it was rendered in */
	if (n > 0) {
		cairo_save(cr);
		quad_path(cr, GS_STAND[g_look]);
		cairo_clip(cr);
		cairo_matrix_t m;
		quad_matrix(&m, GS_STAND[g_look][0], GS_STAND[g_look][1], GS_STAND[g_look][3]);
		cairo_transform(cr, &m);
		cairo_scale(cr, 1.0 / 135.0, 1.0 / 190.0);
		cairo_push_group(cr);
		cover_paint(cr, 135.0, 190.0, &games[0], false);
		cairo_pop_group_to_source(cr);
		cairo_set_operator(cr, CAIRO_OPERATOR_MULTIPLY);
		cairo_paint(cr);
		cairo_restore(cr);
		if (A.stand) {
			/* and the shine of the case's plastic over it */
			cairo_save(cr);
			cairo_set_operator(cr, CAIRO_OPERATOR_ADD);
			cairo_set_source_surface(cr, A.stand, GS_BOX_STAND[g_look][0], GS_BOX_STAND[g_look][1]);
			cairo_paint(cr);
			cairo_restore(cr);
		}
	}
	cairo_destroy(cr);
	cairo_surface_flush(g_sheet);
	g_sheet_key = key;
	return g_sheet;
}

void desk_gs_draw_wall(cairo_t *cr, int w, int h, const struct desk_game *games, int n, int tv)
{
	cairo_surface_t *s = sheet(games, n, tv);
	if (!s) {
		cairo_set_source_rgb(cr, 0.10, 0.08, 0.06);
		cairo_paint(cr);
		return;
	}
	struct xf x;
	view_xf(w, h, &x);
	cairo_save(cr);
	cairo_translate(cr, x.ox, x.oy);
	cairo_scale(cr, x.s, x.s);
	cairo_set_source_surface(cr, s, 0, 0);
	cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
	cairo_paint(cr);
	cairo_restore(cr);
}

void desk_gs_draw_turn_wall(cairo_t *cr, int w, int h, const struct desk_game *games, int n, int tv, time_t now)
{
	g_wide = GS_TURN_WIDE;
	desk_gs_draw_wall(cr, w, h, games, n, tv);
	desk_gs_draw_clock(cr, w, h, now);
	desk_gs_draw_light(cr, w, h, 0);
	/* the boards, hanging and leant as they will be when the eye is there */
	desk_gs_draw_sign(cr, w, h, 0.0, false);
	desk_gs_draw_board(cr, w, h, 0.0, false);
	g_wide = 1.0;
}

/* ---- what changes on it ---- */

/* the hands, on a face whose middle, twelve and three are c, t, r */
static void clock_paint(cairo_t *cr, const double c[2], const double t[2], const double r[2], time_t now)
{
	struct tm tm;
	localtime_r(&now, &tm);
	double sec = tm.tm_sec, min = tm.tm_min + sec / 60.0, hr = (tm.tm_hour % 12) + min / 60.0;
	/* the face's own frame: x to three, y down to six, a unit to the rim */
	cairo_matrix_t m;
	cairo_matrix_init(&m, r[0] - c[0], r[1] - c[1], c[0] - t[0], c[1] - t[1], c[0], c[1]);
	struct { double a, len, tail, wid; double col; } hand[3] = {
		{ hr / 12.0 * 2 * M_PI, 0.50, 0.12, 0.055, 0.10 },
		{ min / 60.0 * 2 * M_PI, 0.78, 0.14, 0.038, 0.10 },
		{ sec / 60.0 * 2 * M_PI, 0.84, 0.20, 0.012, 0.0 },
	};
	double px = fabs(r[0] - c[0]) + 1e-3;
	for (int pass = 0; pass < 2; pass++) {
		for (int i = 0; i < 3; i++) {
			cairo_save(cr);
			if (pass == 0) {
				/* its shadow on the face, down and to the right */
				cairo_translate(cr, px * 0.035, px * 0.05);
			}
			cairo_transform(cr, &m);
			cairo_rotate(cr, hand[i].a);
			cairo_move_to(cr, -hand[i].wid * 0.5, hand[i].tail);
			cairo_line_to(cr, -hand[i].wid * 0.28, -hand[i].len);
			cairo_line_to(cr, hand[i].wid * 0.28, -hand[i].len);
			cairo_line_to(cr, hand[i].wid * 0.5, hand[i].tail);
			cairo_close_path(cr);
			if (pass == 0) {
				cairo_set_source_rgba(cr, 0, 0, 0, 0.22);
			} else if (i == 2) {
				cairo_set_source_rgb(cr, 0.62, 0.12, 0.08);
			} else {
				cairo_set_source_rgb(cr, hand[i].col, hand[i].col * 0.9, hand[i].col * 0.8);
			}
			cairo_fill(cr);
			cairo_restore(cr);
		}
	}
	cairo_save(cr);
	cairo_transform(cr, &m);
	cairo_arc(cr, 0, 0, 0.05, 0, 2 * M_PI);
	cairo_set_source_rgb(cr, 0.55, 0.42, 0.20);
	cairo_fill(cr);
	cairo_restore(cr);
}

void desk_gs_draw_clock(cairo_t *cr, int w, int h, time_t now)
{
	struct xf x;
	view_xf(w, h, &x);
	double c[2], t[2], r[2];
	at(&x, GS_CLOCK[0], &c[0], &c[1]);
	at(&x, GS_CLOCK[1], &t[0], &t[1]);
	at(&x, GS_CLOCK[2], &r[0], &r[1]);
	clock_paint(cr, c, t, r, now);
}

/* The console's light: the strip down in its slot, from l to r on the
 * screen (s: the screen's pixels to a pixel of the wall's picture there),
 * faint while it waits, bright and a little wider with a disc in it. */
static void light_paint(cairo_t *cr, const double l[2], const double r[2], double s, int lit)
{
	double a = lit ? 0.90 : 0.30;
	double rgb[3] = { 0.42, 0.72, 1.0 };
	/* (in from the slot's ends, a little under its middle: where the strip is) */
	double dx = r[0] - l[0], dy = r[1] - l[1];
	double x0 = l[0] + dx * 0.04, y0 = l[1] + dy * 0.04 + s * 1.2;
	double x1 = r[0] - dx * 0.04, y1 = r[1] - dy * 0.04 + s * 1.2;
	cairo_save(cr);
	cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
	cairo_set_operator(cr, CAIRO_OPERATOR_ADD);
	for (int i = 4; i >= 1; i--) {
		cairo_set_line_width(cr, fmax(1.0, s * (1.6 + i * i * (lit ? 2.4 : 1.4))));
		cairo_set_source_rgba(cr, rgb[0], rgb[1], rgb[2], a * 0.10 / i);
		cairo_move_to(cr, x0, y0);
		cairo_line_to(cr, x1, y1);
		cairo_stroke(cr);
	}
	cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
	cairo_set_line_width(cr, fmax(0.8, s * 1.3));
	cairo_set_source_rgba(cr, fmin(1, rgb[0] + 0.35), fmin(1, rgb[1] + 0.2), 1.0, a);
	cairo_move_to(cr, x0, y0);
	cairo_line_to(cr, x1, y1);
	cairo_stroke(cr);
	cairo_restore(cr);
}

void desk_gs_draw_light(cairo_t *cr, int w, int h, int lit)
{
	struct xf x;
	view_xf(w, h, &x);
	double l[2], r[2];
	at(&x, GS_SLOT_L[g_look], &l[0], &l[1]);
	at(&x, GS_SLOT_R[g_look], &r[0], &r[1]);
	light_paint(cr, l, r, x.s, lit);
}

static void tv_quad_screen(int w, int h, int tv, double q[4][2])
{
	tv = look_of(tv);
	g_look = tv;
	struct xf x;
	view_xf(w, h, &x);
	for (int i = 0; i < 4; i++) {
		at(&x, GS_TV_QUAD[tv][i], &q[i][0], &q[i][1]);
	}
}

/* A game's card as it starts, on a screen: its picture, its name, a line
 * that says it is coming. In the screen's frame (q's corners). */
static void card_on(cairo_t *cr, const double q[4][2], const struct desk_game *g, double alpha)
{
	cairo_save(cr);
	quad_path(cr, q);
	cairo_clip(cr);
	cairo_matrix_t m;
	quad_matrix(&m, q[0], q[1], q[3]);
	cairo_transform(cr, &m);
	cairo_scale(cr, 1.0 / 1600.0, 1.0 / 900.0);
	cairo_push_group(cr);
	cairo_pattern_t *gr = cairo_pattern_create_linear(0, 0, 0, 900);
	cairo_pattern_add_color_stop_rgb(gr, 0.0, g->r * 0.55, g->g * 0.55, g->b * 0.55);
	cairo_pattern_add_color_stop_rgb(gr, 1.0, g->r * 0.18, g->g * 0.18, g->b * 0.18);
	cairo_set_source(cr, gr);
	cairo_paint(cr);
	cairo_pattern_destroy(gr);
	cairo_surface_t *pic = pic_of(g);
	if (pic) {
		double pw = cairo_image_surface_get_width(pic), ph = cairo_image_surface_get_height(pic);
		double k = fmin(700.0 / pw, 330.0 / ph);
		cairo_save(cr);
		cairo_translate(cr, 800 - pw * k * 0.5, 380 - ph * k * 0.5);
		cairo_scale(cr, k, k);
		cairo_set_source_surface(cr, pic, 0, 0);
		cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
		cairo_paint(cr);
		cairo_restore(cr);
	}
	cairo_set_source_rgba(cr, 1, 0.97, 0.92, 0.95);
	PangoLayout *lay = text_layout(cr, g->name, DESK_FONT_DISPLAY, 78, true, 1400);
	pango_layout_set_alignment(lay, PANGO_ALIGN_CENTER);
	int iw, ih;
	pango_layout_get_pixel_size(lay, &iw, &ih);
	cairo_move_to(cr, 100, pic ? 600 : 400 - ih * 0.5);
	pango_cairo_show_layout(cr, lay);
	g_object_unref(lay);
	cairo_set_source_rgba(cr, 1, 1, 1, 0.75);
	lay = text_layout(cr, TR("Starting…"), DESK_FONT_UI, 34, false, 1400);
	pango_layout_set_alignment(lay, PANGO_ALIGN_CENTER);
	cairo_move_to(cr, 100, 780);
	pango_cairo_show_layout(cr, lay);
	g_object_unref(lay);
	cairo_pop_group_to_source(cr);
	cairo_paint_with_alpha(cr, alpha);
	cairo_restore(cr);
}

static void screen_paint(cairo_t *cr, const double q[4][2], const struct desk_game *g, double on, bool hot);

/* The game as it was when the eye stepped out of the TV (2026-12-12, a handheld's home screen over a game put aside): its last
 * picture, dim, and its logo over it. While it is there, the TV shows it
 * instead of the game's starting card. */
static cairo_surface_t *g_snap;

void desk_gs_set_snapshot(cairo_surface_t *s)
{
	if (g_snap) {
		cairo_surface_destroy(g_snap);
	}
	g_snap = s ? cairo_surface_reference(s) : NULL;
}

/* the game put aside, on a screen q: its picture under a dimness of dim
 * (0 as it is: the eye in the TV .. 1 stepped out), its logo over it as dim */
static void aside_on(cairo_t *cr, const double q[4][2], const struct desk_game *g, double dim)
{
	cairo_save(cr);
	quad_path(cr, q);
	cairo_clip(cr);
	cairo_matrix_t m;
	quad_matrix(&m, q[0], q[1], q[3]);
	cairo_transform(cr, &m);
	cairo_scale(cr, 1.0 / 1600.0, 1.0 / 900.0);
	/* its picture, filling the screen */
	double pw = cairo_image_surface_get_width(g_snap), ph = cairo_image_surface_get_height(g_snap);
	double k = fmax(1600.0 / pw, 900.0 / ph);
	cairo_save(cr);
	cairo_translate(cr, (1600 - pw * k) * 0.5, (900 - ph * k) * 0.5);
	cairo_scale(cr, k, k);
	cairo_set_source_surface(cr, g_snap, 0, 0);
	cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
	cairo_paint(cr);
	cairo_restore(cr);
	/* dim: darker at the foot, as a screen behind glass with the room in it */
	cairo_pattern_t *dk = cairo_pattern_create_linear(0, 0, 0, 900);
	cairo_pattern_add_color_stop_rgba(dk, 0.0, 0.02, 0.02, 0.04, 0.52 * dim);
	cairo_pattern_add_color_stop_rgba(dk, 1.0, 0.02, 0.02, 0.04, 0.70 * dim);
	cairo_set_source(cr, dk);
	cairo_paint(cr);
	cairo_pattern_destroy(dk);
	if (g && dim > 0.01) {
		/* its logo (or its picture, or its name) in the middle, a soft
		 * dark under it */
		cairo_surface_t *pic = pic_of(g);
		cairo_pattern_t *glow = cairo_pattern_create_radial(800, 430, 0, 800, 430, 560);
		cairo_pattern_add_color_stop_rgba(glow, 0.0, 0, 0, 0, 0.35 * dim);
		cairo_pattern_add_color_stop_rgba(glow, 1.0, 0, 0, 0, 0.0);
		cairo_set_source(cr, glow);
		cairo_paint(cr);
		cairo_pattern_destroy(glow);
		if (pic) {
			double lw = cairo_image_surface_get_width(pic), lh = cairo_image_surface_get_height(pic);
			double kk = fmin(820.0 / lw, 340.0 / lh);
			cairo_save(cr);
			cairo_translate(cr, 800 - lw * kk * 0.5, 430 - lh * kk * 0.5);
			cairo_scale(cr, kk, kk);
			cairo_set_source_surface(cr, pic, 0, 0);
			cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
			cairo_paint_with_alpha(cr, dim);
			cairo_restore(cr);
		} else {
			cairo_set_source_rgba(cr, 1, 0.97, 0.92, 0.95 * dim);
			PangoLayout *lay = text_layout(cr, g->name, DESK_FONT_DISPLAY, 96, true, 1400);
			pango_layout_set_alignment(lay, PANGO_ALIGN_CENTER);
			int iw, ih;
			pango_layout_get_pixel_size(lay, &iw, &ih);
			cairo_move_to(cr, 100, 430 - ih * 0.5);
			pango_cairo_show_layout(cr, lay);
			g_object_unref(lay);
		}
	}
	cairo_restore(cr);
}

/* The room in the TV's glass over what it shows (2026-12-15): the glass of
 * the picture, the TV off, is black but for what it reflects -- the window
 * across the room, a lamp, the smears and the dust on it -- and a lit screen
 * still has it on it. */
static void glass_paint(cairo_t *cr, int w, int h, const double q[4][2], double a)
{
	if (!A.base || a <= 0.001) {
		return;
	}
	struct xf x;
	view_xf(w, h, &x);
	cairo_save(cr);
	quad_path(cr, q);
	cairo_clip(cr);
	cairo_translate(cr, x.ox, x.oy);
	cairo_scale(cr, x.s, x.s);
	cairo_set_source_surface(cr, A.base, 0, 0);
	cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_BILINEAR);
	cairo_set_operator(cr, CAIRO_OPERATOR_ADD);
	cairo_paint_with_alpha(cr, a);
	cairo_restore(cr);
}

void desk_gs_draw_screen(cairo_t *cr, int w, int h, int tv, const struct desk_game *g, double on, bool hot)
{
	double q[4][2];
	tv_quad_screen(w, h, tv, q);
	if (g_snap && g && on > 0.001) {
		aside_on(cr, q, g, 1.0);
		glass_paint(cr, w, h, q, 1.0);
		if (hot) {
			screen_paint(cr, q, NULL, 0.0, true);
		}
		return;
	}
	screen_paint(cr, q, g, on, hot);
	if (g && on > 0.001) {
		glass_paint(cr, w, h, q, on);
	}
}

/* what the TV shows, its screen's corners on the screen q */
static void screen_paint(cairo_t *cr, const double q[4][2], const struct desk_game *g, double on, bool hot)
{
	if (on > 0.001 && g) {
		card_on(cr, q, g, on);
		/* the screen's light on what is round it */
		double cx = (q[0][0] + q[2][0]) * 0.5, cy = (q[0][1] + q[2][1]) * 0.5;
		double rr = fabs(q[1][0] - q[0][0]) * 1.1;
		cairo_pattern_t *gl = cairo_pattern_create_radial(cx, cy, rr * 0.4, cx, cy, rr);
		cairo_pattern_add_color_stop_rgba(gl, 0.0, 0.6, 0.75, 1.0, 0.10 * on);
		cairo_pattern_add_color_stop_rgba(gl, 1.0, 0.6, 0.75, 1.0, 0.0);
		cairo_save(cr);
		cairo_set_operator(cr, CAIRO_OPERATOR_ADD);
		cairo_set_source(cr, gl);
		cairo_paint(cr);
		cairo_restore(cr);
		cairo_pattern_destroy(gl);
	} else if (hot) {
		cairo_save(cr);
		quad_path(cr, q);
		cairo_clip(cr);
		cairo_pattern_t *gl = cairo_pattern_create_linear(q[0][0], q[0][1], q[2][0], q[2][1]);
		cairo_pattern_add_color_stop_rgba(gl, 0.0, 1, 1, 1, 0.10);
		cairo_pattern_add_color_stop_rgba(gl, 0.5, 1, 1, 1, 0.02);
		cairo_pattern_add_color_stop_rgba(gl, 1.0, 1, 1, 1, 0.0);
		cairo_set_source(cr, gl);
		cairo_paint(cr);
		cairo_pattern_destroy(gl);
		cairo_restore(cr);
	}
}

/* ---- the hand on the shelves ---- */

static void slot_screen(const struct xf *x, int k, double q[4][2])
{
	for (int i = 0; i < 4; i++) {
		at(x, GS_SLOT[g_look][k].q[i], &q[i][0], &q[i][1]);
	}
}

static bool in_quad(const double q[4][2], double px, double py)
{
	int sgn = 0;
	for (int i = 0; i < 4; i++) {
		const double *a = q[i], *b = q[(i + 1) % 4];
		double c = (b[0] - a[0]) * (py - a[1]) - (b[1] - a[1]) * (px - a[0]);
		int s = c > 0 ? 1 : c < 0 ? -1 : 0;
		if (s && sgn && s != sgn) {
			return false;
		}
		sgn = s ? s : sgn;
	}
	return true;
}

int desk_gs_slot_at(int w, int h, int n, double px, double py)
{
	if (!desk_gs_ready()) {
		return -1;
	}
	struct xf x;
	view_xf(w, h, &x);
	int best = -1;
	double bd = 1e9;
	/* (the turned ones first: they stand out wider than a spine) */
	for (int k = 0; k < n && k < DESK_GAMES_MAX; k++) {
		const struct place *p = place_of(k);
		if (p && p->turned) {
			double b[4];
			turned_box(&x, &p->pose, b);
			if (px >= b[0] && px <= b[2] && py >= b[1] && py <= b[3]) {
				return k;
			}
		}
	}
	for (int k = 0; k < n && k < DESK_GAMES_MAX; k++) {
		const struct place *p = place_of(k);
		if (!p || p->turned) {
			continue;
		}
		double q[4][2];
		slot_screen(&x, p->slot, q);
		double cx = (q[0][0] + q[1][0] + q[2][0] + q[3][0]) * 0.25;
		double top = fmin(q[0][1], q[1][1]), bot = fmax(q[2][1], q[3][1]);
		if (py < top - 2 || py > bot + 2) {
			continue;
		}
		if (in_quad(q, px, py)) {
			return k;
		}
		/* the spines are thin: the nearest within a little of the hand */
		double d = fabs(px - cx);
		if (d < bd && d < fmax(3.0, fabs(q[1][0] - q[0][0]))) {
			bd = d;
			best = k;
		}
	}
	return best;
}

bool desk_gs_tv_at(int w, int h, int tv, double px, double py)
{
	if (!desk_gs_ready()) {
		return false;
	}
	double q[4][2];
	tv_quad_screen(w, h, tv, q);
	return in_quad(q, px, py);
}

/* The case under the hand, drawn out of its place towards the room: its
 * place dark behind it, a shadow, and its name on a slip over the shelf. */
void desk_gs_draw_hover(cairo_t *cr, int w, int h, const struct desk_game *games, int game, double out)
{
	const struct place *pl = place_of(game);
	if (!desk_gs_ready() || !pl || !g_sheet) {
		return;
	}
	struct xf x;
	view_xf(w, h, &x);
	double q[4][2];
	double slip_x, slip_top;   /* where its name goes: over its middle, over its top */
	const struct gs_turned *tu = turned_of(pl);
	if (tu) {
		/* a turned case as it was rendered (2026-12-15): its picture off
		 * the shelf, a little bigger and lifted as a spine is, a shadow
		 * behind it, its place empty */
		hole_paint(cr, w, h, game);
		double b[4] = { 1e9, 1e9, -1e9, -1e9 };
		const double (*const face[3])[2] = { tu->cover, tu->spine, tu->top };
		for (int i = 0; i < 3; i++) {
			for (int k = 0; k < 4; k++) {
				double px, py;
				at(&x, face[i][k], &px, &py);
				b[0] = fmin(b[0], px);
				b[1] = fmin(b[1], py);
				b[2] = fmax(b[2], px);
				b[3] = fmax(b[3], py);
			}
		}
		double cw = b[2] - b[0], ch = b[3] - b[1];
		double cx = (b[0] + b[2]) * 0.5, cy0 = (b[1] + b[3]) * 0.5;
		double dy = -ch * 0.06 * out, grow = 1.0 + 0.12 * out;
		cairo_save(cr);
		cairo_translate(cr, cx, cy0 + dy);
		cairo_scale(cr, grow, grow);
		cairo_translate(cr, -cx, -cy0);
		cairo_save(cr);
		cairo_translate(cr, cw * 0.10, ch * 0.02);
		turned_outline(cr, &x, tu);
		cairo_set_fill_rule(cr, CAIRO_FILL_RULE_WINDING);
		cairo_set_source_rgba(cr, 0, 0, 0, 0.35 * out);
		cairo_fill(cr);
		cairo_restore(cr);
		turned_outline(cr, &x, tu);
		cairo_set_fill_rule(cr, CAIRO_FILL_RULE_WINDING);
		cairo_clip(cr);
		cairo_translate(cr, x.ox, x.oy);
		cairo_scale(cr, x.s, x.s);
		cairo_set_source_surface(cr, g_sheet, 0, 0);
		cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
		cairo_paint(cr);
		cairo_restore(cr);
		slip_x = cx;
		slip_top = cy0 + dy - ch * 0.5 * grow;
	} else if (pl->turned) {
		/* a turned case: drawn out towards the eye and a little up, its
		 * place empty behind it */
		hole_paint(cr, w, h, game);
		struct case_pose p = pl->pose;
		p.at[0] -= 1.4 * out;
		p.at[1] += 0.25 * out;
		turned_paint(cr, &x, &p, &games[game]);
		double b[4];
		turned_box(&x, &p, b);
		q[0][0] = q[3][0] = b[0];
		q[1][0] = q[2][0] = b[2];
		q[0][1] = q[1][1] = b[1];
		q[2][1] = q[3][1] = b[3];
		slip_x = (b[0] + b[2]) * 0.5;
		slip_top = b[1];
	} else {
	slot_screen(&x, pl->slot, q);
	/* how far "out" is on the screen: the shelves are seen square on, so
	 * towards the eye is bigger, and up a little, off the shelf */
	double sw = hypot(q[1][0] - q[0][0], q[1][1] - q[0][1]);
	double sh = hypot(q[3][0] - q[0][0], q[3][1] - q[0][1]);
	double dx = 0.0, dy = -sh * 0.06 * out, grow = 1.0 + 0.12 * out;
	/* its place empty behind it */
	hole_paint(cr, w, h, game);
	cairo_save(cr);
	/* the case, a little bigger and out of its place: grown about its
	 * middle and lifted as much, so that its foot stays on the shelf */
	double cx = (q[0][0] + q[1][0]) * 0.5, cy0 = (q[0][1] + q[3][1]) * 0.5;
	cairo_translate(cr, cx + dx, cy0 + dy);
	cairo_scale(cr, grow, grow);
	cairo_translate(cr, -cx, -cy0);
	cairo_save(cr);
	cairo_translate(cr, sw * 0.35, sh * 0.02);
	quad_path(cr, q);
	cairo_set_source_rgba(cr, 0, 0, 0, 0.35 * out);
	cairo_fill(cr);
	cairo_restore(cr);
	quad_path(cr, q);
	cairo_clip(cr);
	cairo_translate(cr, x.ox, x.oy);
	cairo_scale(cr, x.s, x.s);
	cairo_set_source_surface(cr, g_sheet, 0, 0);
	cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
	cairo_paint(cr);
	cairo_restore(cr);
	slip_x = cx + dx;
	slip_top = q[0][1] + dy;
	}
	/* its name, on a slip over the shelf */
	if (out > 0.2) {
		const struct desk_game *g = &games[game];
		double pt = desk_px_per_pt(w);
		double fs = 13.0 * pt;
		PangoLayout *lay = text_layout(cr, g->name, DESK_FONT_PRINT, fs, true, -1);
		int iw, ih;
		pango_layout_get_pixel_size(lay, &iw, &ih);
		double pad = 7.0 * pt;
		double bw = iw + pad * 2, bh = ih + pad * 1.4;
		double bx = fmin(fmax(slip_x - bw * 0.5, 6.0), w - bw - 6.0);
		double by = slip_top - bh - 10.0 * pt;
		double a = clamp01((out - 0.2) / 0.5);
		cairo_save(cr);
		cairo_set_source_rgba(cr, 0, 0, 0, 0.35 * a);
		cairo_rectangle(cr, bx + 2 * pt, by + 3 * pt, bw, bh);
		cairo_fill(cr);
		cairo_set_source_rgba(cr, 0.96, 0.94, 0.88, a);
		cairo_rectangle(cr, bx, by, bw, bh);
		cairo_fill(cr);
		cairo_set_source_rgba(cr, 0.22, 0.18, 0.14, a);
		cairo_move_to(cr, bx + pad, by + pad * 0.7);
		pango_cairo_show_layout(cr, lay);
		cairo_restore(cr);
		g_object_unref(lay);
	}
}

/* ---- the plate back to the bookcase ---- */

/* on the front of the bookcase's top board, over its left bay */
static void plate_box(int w, int h, double b[4])
{
	struct xf x;
	view_xf(w, h, &x);
	double tl[2], tr[2];
	at(&x, GS_BAY[g_look][1][0], &tl[0], &tl[1]);
	at(&x, GS_BAY[g_look][1][1], &tr[0], &tr[1]);
	double pt = desk_px_per_pt(w);
	double bw = 108.0 * pt, bh = 21.0 * pt;
	double cx = (tl[0] + tr[0]) * 0.5, top = fmin(tl[1], tr[1]);
	b[0] = cx - bw * 0.5;
	b[1] = top - bh * 0.55;
	b[2] = bw;
	b[3] = bh;
}

bool desk_gs_plate_at(int w, int h, double px, double py)
{
	if (!desk_gs_ready()) {
		return false;
	}
	double b[4];
	plate_box(w, h, b);
	double pad = 6.0 * desk_px_per_pt(w);
	return px >= b[0] - pad && px <= b[0] + b[2] + pad && py >= b[1] - pad && py <= b[1] + b[3] + pad;
}

void desk_gs_brass(cairo_t *cr, double x, double y, double bw, double bh, const char *label, bool hot)
{
	cairo_save(cr);
	cairo_set_source_rgba(cr, 0, 0, 0, 0.45);
	cairo_rectangle(cr, x + 1.5, y + 2.0, bw, bh);
	cairo_fill(cr);
	cairo_pattern_t *g = cairo_pattern_create_linear(0, y, 0, y + bh);
	cairo_pattern_add_color_stop_rgb(g, 0.0, 0.86, 0.72, 0.40);
	cairo_pattern_add_color_stop_rgb(g, 0.45, 0.70, 0.55, 0.26);
	cairo_pattern_add_color_stop_rgb(g, 1.0, 0.50, 0.37, 0.15);
	cairo_set_source(cr, g);
	cairo_rectangle(cr, x, y, bw, bh);
	cairo_fill(cr);
	cairo_pattern_destroy(g);
	cairo_set_source_rgba(cr, 1, 0.95, 0.75, 0.6);
	cairo_set_line_width(cr, 1);
	cairo_move_to(cr, x + bh * 0.3, y + 1.2);
	cairo_line_to(cr, x + bw - bh * 0.3, y + 1.2);
	cairo_stroke(cr);
	for (int i = 0; i < 2; i++) {
		double sx = i ? x + bw - bh * 0.45 : x + bh * 0.45;
		cairo_set_source_rgb(cr, 0.42, 0.31, 0.12);
		cairo_arc(cr, sx, y + bh * 0.5, bh * 0.15, 0, 2 * M_PI);
		cairo_fill(cr);
		cairo_set_source_rgba(cr, 1, 0.9, 0.6, 0.5);
		cairo_set_line_width(cr, 0.8);
		cairo_move_to(cr, sx - bh * 0.11, y + bh * 0.56);
		cairo_line_to(cr, sx + bh * 0.11, y + bh * 0.44);
		cairo_stroke(cr);
	}
	PangoLayout *lay = text_layout(cr, label, DESK_FONT_ENGRAVE, bh * 0.50, true, -1);
	int iw, ih;
	pango_layout_get_pixel_size(lay, &iw, &ih);
	cairo_set_source_rgba(cr, 1, 0.92, 0.7, 0.45);
	cairo_move_to(cr, x + (bw - iw) * 0.5, y + (bh - ih) * 0.5 + 1);
	pango_cairo_show_layout(cr, lay);
	cairo_set_source_rgb(cr, 0.24, 0.17, 0.07);
	cairo_move_to(cr, x + (bw - iw) * 0.5, y + (bh - ih) * 0.5);
	pango_cairo_show_layout(cr, lay);
	g_object_unref(lay);
	if (hot) {
		cairo_pattern_t *gl = cairo_pattern_create_radial(x + bw * 0.5, y + bh * 0.5, 2, x + bw * 0.5,
			y + bh * 0.5, bw * 0.8);
		cairo_pattern_add_color_stop_rgba(gl, 0, 1, 0.9, 0.6, 0.22);
		cairo_pattern_add_color_stop_rgba(gl, 1, 1, 0.9, 0.6, 0);
		cairo_set_source(cr, gl);
		cairo_rectangle(cr, x - bw * 0.3, y - bw * 0.3, bw * 1.6, bh + bw * 0.6);
		cairo_fill(cr);
		cairo_pattern_destroy(gl);
	}
	cairo_restore(cr);
}

void desk_gs_draw_plate(cairo_t *cr, int w, int h, bool hot)
{
	double b[4];
	plate_box(w, h, b);
	char label[96];
	snprintf(label, sizeof label, "\u2190  %s", TR("ALL APPS"));
	desk_gs_brass(cr, b[0], b[1], b[2], b[3], label, hot);
}

/* ---- the boards (2026-12-13) ----
 *
 * Boards of oak made blank in Blender (gamespace.py --only signs), a panel painted
 * cream on each; the words are painted on here, in the desk's language. The way back to ALL
 * APPS hangs by its twine from a nail on the wall left of the TV (the clock is on its right);
 * the way here from the bookcase is the same board turned the other way, hung in the bookcase
 * (draw.c); a plain board leans against the back of the bay after the last game, where the next
 * one would go. A hung board swings on its nail when the hand comes to it (wm.c keeps the swing
 * going and says how far over it is); the leant one tips up a little to meet it. Without the
 * boards' pictures, the brass plates as before. */

#define SIGN_W_UNITS 9.6        /* the hung board across (gamespace.py SIGN) */
#define BOARD_K 0.80            /* the leant board, smaller than it was made */
#define BOARD_LEAN 0.20         /* how far back it leans (radians from upright) */

bool desk_gs_signs(void)
{
	if (!desk_gs_present()) {
		return false;
	}
	signs_art();
	/* (the bookcase is up: the rest of the room read from now, for the turn to it) */
	desk_gs_read_ahead();
	return A.signs;
}

/* the words in a panel (x0, y0, x1, y1), painted by hand: one line as big as it will go, a line
 * round the panel a little in from its edge; with plus, a big "+" over them */
static void paint_words(cairo_t *cr, double x0, double y0, double x1, double y1, const char *words, bool plus)
{
	double pw = x1 - x0, ph = y1 - y0;
	double in = ph * (plus ? 0.07 : 0.11);
	cairo_save(cr);
	cairo_set_source_rgba(cr, 0.32, 0.18, 0.08, 0.55);
	cairo_set_line_width(cr, fmax(1.0, ph * 0.024));
	cairo_rectangle(cr, x0 + in, y0 + in, pw - 2 * in, ph - 2 * in);
	cairo_stroke(cr);
	double top = y0 + in * 1.7, bot = y1 - in * 1.7, left = x0 + in * 2.2, right = x1 - in * 2.2;
	if (plus) {
		double cx = (x0 + x1) * 0.5, cy = top + (bot - top) * 0.27, r = (bot - top) * 0.19, t = r * 0.32;
		cairo_set_source_rgba(cr, 0.22, 0.12, 0.05, 0.92);
		cairo_rectangle(cr, cx - r, cy - t * 0.5, 2 * r, t);
		cairo_rectangle(cr, cx - t * 0.5, cy - r, t, 2 * r);
		cairo_fill(cr);
		top = cy + r + (bot - top) * 0.07;
	}
	double size = (bot - top) * (plus ? 0.66 : 0.60);
	PangoLayout *lay = NULL;
	int tw = 0, th = 0;
	for (int i = 0; i < 14; i++) {
		if (lay) {
			g_object_unref(lay);
		}
		lay = text_layout(cr, words, DESK_FONT_DISPLAY, size, true, -1);
		pango_layout_get_pixel_size(lay, &tw, &th);
		if (tw <= right - left && th <= (bot - top) * 1.2) {
			break;
		}
		size *= 0.9;
	}
	double tx = (left + right - tw) * 0.5, ty = (top + bot - th) * 0.5;
	/* (the paint stands a little proud of the panel: lighter just under it) */
	cairo_set_source_rgba(cr, 1.0, 0.96, 0.86, 0.30);
	cairo_move_to(cr, tx, ty + fmax(0.6, size * 0.03));
	pango_cairo_show_layout(cr, lay);
	cairo_set_source_rgba(cr, 0.20, 0.11, 0.05, 0.93);
	cairo_move_to(cr, tx, ty);
	pango_cairo_show_layout(cr, lay);
	g_object_unref(lay);
	cairo_restore(cr);
}

/* a board with its words on, and its shape made soft for its shadow: made again when the words
 * change (the desk's language) */
struct painted {
	cairo_surface_t *s, *soft;
	int pad;
	char words[96];
};
static struct painted g_paint[3];   /* the wall's, the bookcase's, the leant one */

static void blur_line(unsigned char *p, int n, int step, int r, unsigned char *tmp)
{
	int acc = 0, w = 2 * r + 1;
	for (int i = -r; i <= r; i++) {
		acc += p[(size_t)(i < 0 ? 0 : i >= n ? n - 1 : i) * step];
	}
	for (int i = 0; i < n; i++) {
		tmp[i] = (unsigned char)(acc / w);
		int out = i - r, in = i + r + 1;
		acc += p[(size_t)(in >= n ? n - 1 : in) * step] - p[(size_t)(out < 0 ? 0 : out) * step];
	}
	for (int i = 0; i < n; i++) {
		p[(size_t)i * step] = tmp[i];
	}
}

/* src's shape, blurred by about r (three box passes), pad all round */
static cairo_surface_t *soft_shape(cairo_surface_t *src, int r, int *pad)
{
	int w = cairo_image_surface_get_width(src), h = cairo_image_surface_get_height(src);
	*pad = r * 3;
	int W = w + 2 * *pad, H = h + 2 * *pad;
	cairo_surface_t *a = cairo_image_surface_create(CAIRO_FORMAT_A8, W, H);
	cairo_t *cr = cairo_create(a);
	cairo_set_source_surface(cr, src, *pad, *pad);
	cairo_paint(cr);
	cairo_destroy(cr);
	cairo_surface_flush(a);
	unsigned char *px = cairo_image_surface_get_data(a);
	int stride = cairo_image_surface_get_stride(a);
	unsigned char *tmp = malloc((size_t)(W > H ? W : H));
	if (tmp) {
		for (int pass = 0; pass < 3; pass++) {
			for (int y = 0; y < H; y++) {
				blur_line(px + (size_t)y * stride, W, 1, r, tmp);
			}
			for (int x = 0; x < W; x++) {
				blur_line(px + x, H, stride, r, tmp);
			}
		}
		free(tmp);
	}
	cairo_surface_mark_dirty(a);
	return a;
}

static const struct painted *painted(int k, cairo_surface_t *board, const double panel[4][2], double ox,
	double oy, const char *words, bool plus, int soft)
{
	struct painted *p = &g_paint[k];
	if (p->s && !strcmp(p->words, words)) {
		return p;
	}
	if (p->s) {
		cairo_surface_destroy(p->s);
	}
	if (p->soft) {
		cairo_surface_destroy(p->soft);
		p->soft = NULL;
	}
	int w = cairo_image_surface_get_width(board), h = cairo_image_surface_get_height(board);
	p->s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
	cairo_t *cr = cairo_create(p->s);
	cairo_set_source_surface(cr, board, 0, 0);
	cairo_paint(cr);
	double x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9;
	for (int i = 0; i < 4; i++) {
		x0 = fmin(x0, panel[i][0] - ox);
		x1 = fmax(x1, panel[i][0] - ox);
		y0 = fmin(y0, panel[i][1] - oy);
		y1 = fmax(y1, panel[i][1] - oy);
	}
	paint_words(cr, x0, y0, x1, y1, words, plus);
	cairo_destroy(cr);
	if (soft > 0) {
		p->soft = soft_shape(p->s, soft, &p->pad);
	}
	snprintf(p->words, sizeof p->words, "%s", words);
	return p;
}

/* The boards' words painted ahead of the first turn to the room, as the drawings below will ask
 * for them: one board a call, false once all three are (2026-12-19: painted in the first
 * frame of the turn, the words fitted to each board and its shadow blurred, they were most of a
 * stop of 50 ms there). */
bool desk_gs_warm(void)
{
#ifdef GS_HAVE_SIGNS
	if (!desk_gs_present()) {
		return false;
	}
	signs_art();
	if (!A.signs) {
		return false;
	}
	const char *all = TR("ALL APPS"), *games = TR("GAMES"), *add = TR("ADD A GAME");
	if (!g_paint[0].s || strcmp(g_paint[0].words, all)) {
		painted(0, A.sign_wall, GS_SIGN_PANEL, GS_SIGN_BOX[0], GS_SIGN_BOX[1], all, false, 5);
		return true;
	}
	if (!g_paint[1].s || strcmp(g_paint[1].words, games)) {
		painted(1, A.sign_games, GS_GSIGN_PANEL, 0.0, 0.0, games, false, 20);
		return true;
	}
	if (!g_paint[2].s || strcmp(g_paint[2].words, add)) {
		painted(2, A.board, GS_BOARD_PANEL, 0.0, 0.0, add, true, 0);
		return true;
	}
#endif
	return false;
}

/* ---- the board hung on the wall, back to ALL APPS ---- */

/* the wall's colour over a box of the picture (x, y, w, h), channel by channel, 0..1 */
static void wall_mean(double x, double y, double w, double h, double m[3])
{
	m[0] = m[1] = m[2] = 0.0;
	cairo_surface_t *s = A.base;
	if (!s) {
		return;
	}
	cairo_surface_flush(s);
	const unsigned char *px = cairo_image_surface_get_data(s);
	int stride = cairo_image_surface_get_stride(s);
	int x0 = (int)fmax(0.0, x), x1 = (int)fmin(GS_W - 1.0, x + w);
	int y0 = (int)fmax(0.0, y), y1 = (int)fmin(GS_H - 1.0, y + h);
	long n = 0;
	for (int j = y0; px && j <= y1; j += 2) {
		const uint32_t *row = (const uint32_t *)(px + (size_t)j * stride);
		for (int i = x0; i <= x1; i += 2) {
			m[0] += (row[i] >> 16 & 255u) / 255.0;
			m[1] += (row[i] >> 8 & 255u) / 255.0;
			m[2] += (row[i] & 255u) / 255.0;
			n++;
		}
	}
	for (int k = 0; n && k < 3; k++) {
		m[k] /= n;
	}
}

/* the light on the wall where the board hangs, against the light where it was pictured: each
 * channel of the wall round it there over the same round where it was made (kept by look and place) */
static void sign_light(double t[3])
{
	static double kept[DESK_GS_TV_LOOKS][DESK_GS_SIGN_PLACES][3];
	static bool have[DESK_GS_TV_LOOKS][DESK_GS_SIGN_PLACES];
	t[0] = t[1] = t[2] = 1.0;
#ifdef GS_HAVE_SIGNS
	if (!have[g_look][g_sign_at]) {
		double made[3], here[3];
		const double *b = GS_SIGN_BOX;
		wall_mean(b[0], b[1], b[2], b[3], made);
		wall_mean(b[0] + SIGN_AT[g_sign_at][0], b[1] + SIGN_AT[g_sign_at][1], b[2], b[3], here);
		for (int k = 0; k < 3; k++) {
			kept[g_look][g_sign_at][k] = made[k] > 0.004 ? fmin(1.6, fmax(0.5, here[k] / made[k])) : 1.0;
		}
		have[g_look][g_sign_at] = true;
	}
	memcpy(t, kept[g_look][g_sign_at], sizeof kept[0][0]);
#endif
}

static bool sign_on(int w, int h, struct xf *x, double nail[2])
{
	if (!desk_gs_signs()) {
		return false;
	}
	view_xf(w, h, x);
#ifdef GS_HAVE_SIGNS
	const double n[2] = { GS_SIGN_NAIL[0] + SIGN_AT[g_sign_at][0], GS_SIGN_NAIL[1] + SIGN_AT[g_sign_at][1] };
	at(x, n, &nail[0], &nail[1]);
#else
	nail[0] = nail[1] = 0.0;
#endif
	return true;
}

/* the box it takes on the screen, swung as far as it goes, its shadow with it */
bool desk_gs_sign_box(int w, int h, double b[4])
{
	struct xf x;
	double nail[2];
	if (!sign_on(w, h, &x, nail)) {
		return false;
	}
#ifdef GS_HAVE_SIGNS
	double r = 0.0;
	for (int i = 0; i < 4; i++) {
		double px = GS_SIGN_BOX[0] + (i & 1 ? GS_SIGN_BOX[2] : 0.0) + (i & 1 ? 30.0 : -30.0);
		double py = GS_SIGN_BOX[1] + (i & 2 ? GS_SIGN_BOX[3] : 0.0) + (i & 2 ? 40.0 : 0.0);
		r = fmax(r, hypot(px - GS_SIGN_NAIL[0], py - GS_SIGN_NAIL[1]));
	}
	r *= x.s;
	b[0] = nail[0] - r;
	b[1] = nail[1] - 12.0 * x.s;
	b[2] = 2 * r;
	b[3] = r + 12.0 * x.s;
#endif
	return true;
}

/* is the pointer on the board (not its twine) */
bool desk_gs_sign_at(int w, int h, double px, double py)
{
	struct xf x;
	double nail[2];
	if (!sign_on(w, h, &x, nail)) {
		return false;
	}
#ifdef GS_HAVE_SIGNS
	double ph = GS_SIGN_PANEL[2][1] - GS_SIGN_PANEL[0][1], ox = SIGN_AT[g_sign_at][0], oy = SIGN_AT[g_sign_at][1];
	double q0[2] = { GS_SIGN_BOX[0] + ox, GS_SIGN_PANEL[0][1] - ph * 0.40 + oy };
	double q1[2] = { GS_SIGN_BOX[0] + GS_SIGN_BOX[2] + ox, GS_SIGN_BOX[1] + GS_SIGN_BOX[3] + oy };
	double a0, b0, a1, b1;
	at(&x, q0, &a0, &b0);
	at(&x, q1, &a1, &b1);
	double pad = 4.0 * desk_px_per_pt(w);
	return px >= a0 - pad && px <= a1 + pad && py >= b0 - pad && py <= b1 + pad;
#else
	(void)px;
	(void)py;
	return false;
#endif
}

/* swing: how far over it is (radians, + clockwise); hot: the hand on it */
void desk_gs_draw_sign(cairo_t *cr, int w, int h, double swing, bool hot)
{
	struct xf x;
	double nail[2];
	if (!sign_on(w, h, &x, nail)) {
		return;
	}
#ifdef GS_HAVE_SIGNS
	const struct painted *p = painted(0, A.sign_wall, GS_SIGN_PANEL, GS_SIGN_BOX[0], GS_SIGN_BOX[1],
		TR("ALL APPS"), false, 5);
	cairo_save(cr);
	cairo_translate(cr, nail[0], nail[1]);
	/* its shadow on the wall, down and a little to the right of it, swinging with it */
	cairo_save(cr);
	cairo_rotate(cr, swing * 0.85);
	cairo_scale(cr, x.s, x.s);
	cairo_translate(cr, GS_SIGN_BOX[0] - GS_SIGN_NAIL[0] + 5.0, GS_SIGN_BOX[1] - GS_SIGN_NAIL[1] + 13.0);
	cairo_set_source_rgba(cr, 0.02, 0.01, 0.0, 0.50);
	cairo_mask_surface(cr, p->soft, -p->pad, -p->pad);
	cairo_restore(cr);
	cairo_rotate(cr, swing);
	cairo_scale(cr, x.s, x.s);
	cairo_translate(cr, GS_SIGN_BOX[0] - GS_SIGN_NAIL[0], GS_SIGN_BOX[1] - GS_SIGN_NAIL[1]);
	cairo_set_source_surface(cr, p->s, 0, 0);
	cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
	cairo_paint(cr);
	if (g_sign_at) {
		/* hung elsewhere, in the light the wall has there against where it was pictured: as much
		 * less of each channel, or more of all of it (a multiply cannot lighten) */
		double t[3];
		sign_light(t);
		double m = fmax(1.0, fmax(t[0], fmax(t[1], t[2])));
		cairo_set_operator(cr, CAIRO_OPERATOR_MULTIPLY);
		cairo_set_source_rgb(cr, t[0] / m, t[1] / m, t[2] / m);
		cairo_mask_surface(cr, p->s, 0, 0);
		if (m > 1.0) {
			cairo_set_operator(cr, CAIRO_OPERATOR_ADD);
			cairo_set_source_surface(cr, p->s, 0, 0);
			cairo_paint_with_alpha(cr, m - 1.0);
		}
		cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
	}
	if (hot) {
		/* (a little more of the light on it, as if turned to it) */
		cairo_set_source_rgba(cr, 1.0, 0.90, 0.70, 0.13);
		cairo_mask_surface(cr, p->s, 0, 0);
	}
	cairo_restore(cr);
#else
	(void)cr;
	(void)swing;
	(void)hot;
#endif
}

/* ---- the same board, turned the other way, hung on the wall beside the bookcase (draw.c) ---- */

/* the light the board was pictured in, against the game space's own board on its wall in that
 * wall's light -- its cream panel there over here (gs-sign-wall against gs-sign-games: 160 140 112
 * against 231 224 213) -- and that wall's own colour round its board, which the light on the wall
 * it hangs on is taken against (draw.c tints by the two) */
static const double GSIGN_LIGHT[3] = { 0.69, 0.63, 0.53 };

/* what it takes round its nail hanging still, in board widths: x0, y0, x1, y1 (down positive) */
void desk_gs_games_sign_extent(double e[4])
{
#ifdef GS_HAVE_SIGNS
	double k = GS_GSIGN_UNIT / SIGN_W_UNITS;   /* (board widths a pixel of its picture) */
	e[0] = -GS_GSIGN_NAIL[0] * k;
	e[1] = -GS_GSIGN_NAIL[1] * k;
	e[2] = (GS_GSIGN_W - GS_GSIGN_NAIL[0]) * k;
	e[3] = (GS_GSIGN_H - GS_GSIGN_NAIL[1]) * k;
#else
	e[0] = e[1] = e[2] = e[3] = 0.0;
#endif
}

void desk_gs_draw_games_sign(cairo_t *cr, double nx, double ny, const double across[2],
	const double down[2], double swing, bool hot, const double tint[3])
{
	if (!desk_gs_signs()) {
		return;
	}
#ifdef GS_HAVE_SIGNS
	/* (its shadow as soft as a board's that hangs against the wall, a breath off it) */
	const struct painted *p = painted(1, A.sign_games, GS_GSIGN_PANEL, 0.0, 0.0, TR("GAMES"), false, 20);
	double k = GS_GSIGN_UNIT / SIGN_W_UNITS;
	cairo_matrix_t wall;
	cairo_matrix_init(&wall, across[0], across[1], down[0], down[1], nx, ny);
	cairo_save(cr);
	cairo_transform(cr, &wall);
	/* its shadow on the wall, down and a little to the right of it -- the lamp is up in front, over
	 * the desk -- swinging with it, a little behind */
	cairo_save(cr);
	cairo_translate(cr, 0.010, 0.040);
	cairo_rotate(cr, swing * 0.85);
	cairo_scale(cr, k, k);
	cairo_translate(cr, -GS_GSIGN_NAIL[0], -GS_GSIGN_NAIL[1]);
	cairo_set_source_rgba(cr, 0.015, 0.010, 0.005, 0.62);
	cairo_mask_surface(cr, p->soft, -p->pad, -p->pad);
	cairo_restore(cr);
	/* and where the twine meets the nail, the nail's own: a dot of shadow under it */
	cairo_save(cr);
	cairo_translate(cr, 0.004, 0.010);
	cairo_scale(cr, 1.0, 0.8);
	cairo_pattern_t *g = cairo_pattern_create_radial(0, 0, 0, 0, 0, 0.012);
	cairo_pattern_add_color_stop_rgba(g, 0.0, 0.0, 0.0, 0.0, 0.45);
	cairo_pattern_add_color_stop_rgba(g, 1.0, 0.0, 0.0, 0.0, 0.0);
	cairo_set_source(cr, g);
	cairo_arc(cr, 0, 0, 0.012, 0, 2 * M_PI);
	cairo_fill(cr);
	cairo_pattern_destroy(g);
	cairo_restore(cr);
	cairo_rotate(cr, swing);
	cairo_scale(cr, k, k);
	cairo_translate(cr, -GS_GSIGN_NAIL[0], -GS_GSIGN_NAIL[1]);
	cairo_set_source_surface(cr, p->s, 0, 0);
	cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
	cairo_paint(cr);
	/* in the light that wall has: the game space's board's light, times that wall's against the
	 * game space's */
	double t[3];
	for (int i = 0; i < 3; i++) {
		t[i] = fmin(1.0, fmax(0.15, GSIGN_LIGHT[i] * (tint ? tint[i] : 1.0)));
	}
	cairo_set_operator(cr, CAIRO_OPERATOR_MULTIPLY);
	cairo_set_source_rgb(cr, t[0], t[1], t[2]);
	cairo_mask_surface(cr, p->s, 0, 0);
	cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
	if (hot) {
		cairo_set_source_rgba(cr, 1.0, 0.90, 0.70, 0.14);
		cairo_mask_surface(cr, p->s, 0, 0);
	}
	cairo_restore(cr);
#else
	(void)cr;
	(void)nx;
	(void)ny;
	(void)across;
	(void)down;
	(void)swing;
	(void)hot;
	(void)tint;
#endif
}

/* ---- the board leant in a bay, to put a game in ---- */

/* where it leans (layout): the row, and its left end along the wall (room units); row -1 none */
static struct gs_board_at g_board = { -1, 0.0 };

static struct gs_board_at *board_place(void)
{
	return &g_board;
}

static double board_dim(int i)
{
#ifdef GS_HAVE_SIGNS
	return GS_BOARD_SIZE[i] * BOARD_K;
#else
	(void)i;
	return 0.0;
#endif
}

/* how much of a row it takes, with a little room either side (room units) */
static double board_foot(void)
{
	return board_dim(0) + 0.6;
}

/* its corners in the room: bit 1 its right end, 2 its top, 4 its back; propped up at the front of
 * the shelf as the cases stand, leant back from upright by lean (as deep in the bay as they are,
 * so that on the screen it keeps to its own place beside them) */
static void board_corners(double lean, double c[8][3])
{
	double W = board_dim(0), H = board_dim(1), T = board_dim(2);
	double y0 = GS_ROWS[ROW_UP[g_board.row]][0];
	double ca = cos(lean), sa = sin(lean);
	double xb = GS_CASE_FRONT[g_look] + 0.35;
	for (int i = 0; i < 8; i++) {
		double x = xb, y = y0;
		if (i & 2) {
			x += H * sa;
			y += H * ca;
		}
		if (i & 4) {
			x += T * ca;
			y -= T * sa;
		}
		c[i][0] = x;
		c[i][1] = y;
		c[i][2] = g_board.z + (i & 1 ? W : 0.0);
	}
}

static void board_screen(const struct xf *x, const double r[3], double o[2])
{
	double px = 0, py = 0;
	photo_px(r, &px, &py);
	at(x, (const double[2]) { px, py }, &o[0], &o[1]);
}

static bool board_on(int w, int h, struct xf *x)
{
	if (!desk_gs_signs() || g_board.row < 0) {
		return false;
	}
	view_xf(w, h, x);
	return true;
}

/* the box it takes on the screen, and its shadow */
bool desk_gs_board_box(int w, int h, double b[4])
{
	struct xf x;
	if (!board_on(w, h, &x)) {
		return false;
	}
	double c[8][3], c2[8][3];
	board_corners(BOARD_LEAN, c);
	board_corners(BOARD_LEAN - 0.10, c2);
	b[0] = b[1] = 1e9;
	b[2] = b[3] = -1e9;
	for (int i = 0; i < 16; i++) {
		double q[2];
		board_screen(&x, i < 8 ? c[i] : c2[i - 8], q);
		b[0] = fmin(b[0], q[0]);
		b[1] = fmin(b[1], q[1]);
		b[2] = fmax(b[2], q[0]);
		b[3] = fmax(b[3], q[1]);
	}
	double m = (b[2] - b[0]) * 0.12;
	b[0] -= m;
	b[1] -= m;
	b[2] = b[2] - b[0] + m;
	b[3] = b[3] - b[1] + m;
	return true;
}

bool desk_gs_board_at(int w, int h, double px, double py)
{
	struct xf x;
	if (!board_on(w, h, &x)) {
		return false;
	}
	double c[8][3], q[4][2];
	board_corners(BOARD_LEAN, c);
	static const int F[4] = { 2, 3, 1, 0 };
	for (int i = 0; i < 4; i++) {
		board_screen(&x, c[F[i]], q[i]);
	}
	/* (inside the front: on the same side of each edge) */
	int sgn = 0;
	for (int i = 0; i < 4; i++) {
		const double *a = q[i], *b = q[(i + 1) % 4];
		double cr = (b[0] - a[0]) * (py - a[1]) - (b[1] - a[1]) * (px - a[0]);
		int sg = cr > 0 ? 1 : -1;
		if (sgn && sg != sgn) {
			return false;
		}
		sgn = sg;
	}
	return true;
}

/* a face's four corners (top left, top right, bottom right, bottom left as seen) in flat light */
static void board_face(cairo_t *cr, const struct xf *x, const double c[8][3], const int idx[4], double r,
	double g, double b)
{
	double q[4][2];
	for (int i = 0; i < 4; i++) {
		board_screen(x, c[idx[i]], q[i]);
	}
	quad_path(cr, q);
	cairo_set_source_rgb(cr, r, g, b);
	cairo_fill(cr);
}

/* lift: 0 leant as it stands, 1 tipped up a little to meet the hand */
void desk_gs_draw_board(cairo_t *cr, int w, int h, double lift, bool hot)
{
	struct xf x;
	if (!board_on(w, h, &x)) {
		return;
	}
#ifdef GS_HAVE_SIGNS
	double lean = BOARD_LEAN - 0.10 * clamp01(lift);
	double c[8][3];
	board_corners(lean, c);
	double foot[2][2];
	board_screen(&x, c[0], foot[0]);
	board_screen(&x, c[1], foot[1]);
	/* its shadow on the shelf, at its foot, and on the back of the bay behind its top */
	cairo_save(cr);
	double fw = foot[1][0] - foot[0][0];
	cairo_pattern_t *sh = cairo_pattern_create_radial((foot[0][0] + foot[1][0]) * 0.5, foot[0][1], 0,
		(foot[0][0] + foot[1][0]) * 0.5, foot[0][1], fw * 0.62);
	cairo_pattern_add_color_stop_rgba(sh, 0.0, 0, 0, 0, 0.50);
	cairo_pattern_add_color_stop_rgba(sh, 1.0, 0, 0, 0, 0.0);
	cairo_rectangle(cr, foot[0][0] - fw * 0.2, foot[0][1] - fw * 0.06, fw * 1.4, fw * 0.10);
	cairo_set_source(cr, sh);
	cairo_fill(cr);
	cairo_pattern_destroy(sh);
	cairo_restore(cr);
	/* the end towards the eye, then the top, then the front */
	static const int LEFT[4] = { 6, 2, 0, 4 }, RIGHT[4] = { 3, 7, 5, 1 }, TOP[4] = { 6, 7, 3, 2 };
	double eye_z = GS_EYE_Z;
	if (eye_z < c[0][2]) {
		board_face(cr, &x, c, LEFT, 0.115, 0.072, 0.038);
	} else if (eye_z > c[1][2]) {
		board_face(cr, &x, c, RIGHT, 0.115, 0.072, 0.038);
	}
	board_face(cr, &x, c, TOP, 0.30, 0.19, 0.10);
	const struct painted *p = painted(2, A.board, GS_BOARD_PANEL, 0.0, 0.0, TR("ADD A GAME"), true, 0);
	double q[4][2];
	static const int FRONT[4] = { 2, 3, 1, 0 };
	for (int i = 0; i < 4; i++) {
		board_screen(&x, c[FRONT[i]], q[i]);
	}
	/* the board's own part of its picture (made with a little room round it) */
	double mx = 0.1 / GS_BOARD_UNITS[0] * GS_BOARD_PW, my = 0.1 / GS_BOARD_UNITS[1] * GS_BOARD_PH;
	double t0[2] = { mx, my }, t1[2] = { GS_BOARD_PW - mx, my }, t3[2] = { mx, GS_BOARD_PH - my };
	/* (a face this small and this square on: one affine through three of its corners) */
	cairo_save(cr);
	quad_path(cr, q);
	cairo_clip(cr);
	cairo_matrix_t to, from;
	quad_matrix(&to, q[0], q[1], q[3]);
	quad_matrix(&from, t0, t1, t3);
	cairo_matrix_invert(&from);
	cairo_matrix_t m;
	cairo_matrix_multiply(&m, &from, &to);
	cairo_transform(cr, &m);
	cairo_set_source_surface(cr, p->s, 0, 0);
	cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
	cairo_paint(cr);
	cairo_restore(cr);
	/* the light in the bay on it: from the strip under the board above, more at its top */
	cairo_save(cr);
	quad_path(cr, q);
	cairo_pattern_t *lg = cairo_pattern_create_linear(0, fmin(q[0][1], q[1][1]), 0, fmax(q[2][1], q[3][1]));
	cairo_pattern_add_color_stop_rgba(lg, 0.0, 0.05, 0.03, 0.01, hot ? 0.02 : 0.10);
	cairo_pattern_add_color_stop_rgba(lg, 1.0, 0.05, 0.03, 0.01, hot ? 0.24 : 0.36);
	cairo_set_source(cr, lg);
	cairo_fill(cr);
	cairo_pattern_destroy(lg);
	cairo_restore(cr);
#else
	(void)cr;
	(void)lift;
	(void)hot;
#endif
}

/* ---- over a game: a letter's slip ----
 *
 * While a game has the screen the post box keeps quiet, and a letter that
 * comes is a slip of paper at the top right of the game's screen for a few
 * seconds: who it is from and what it says (2026-12-12: Discord and
 * the like used at the same time). w x h the game's screen. */
void desk_gs_draw_slips(cairo_t *cr, int w, int h, const struct desk_gs_slip *s, int n)
{
	(void)h;
	double pt = desk_px_per_pt(w);
	double sw = 300.0 * pt, x = w - sw - 22.0 * pt, y = 22.0 * pt;
	for (int i = 0; i < n; i++) {
		double a = s[i].alpha;
		if (a <= 0.0) {
			continue;
		}
		/* (sliding in from the right as it comes) */
		double dx = (1.0 - fmin(1.0, a * 1.6)) * 40.0 * pt;
		PangoLayout *ttl = text_layout(cr, s[i].from, DESK_FONT_UI, 12.5 * pt, true, sw - 30 * pt);
		pango_layout_set_ellipsize(ttl, PANGO_ELLIPSIZE_END);
		PangoLayout *bdy = text_layout(cr, s[i].text, DESK_FONT_PRINT, 15.0 * pt, false, sw - 30 * pt);
		pango_layout_set_ellipsize(bdy, PANGO_ELLIPSIZE_END);
		pango_layout_set_height(bdy, -2);
		int tw, th, bw, bh;
		pango_layout_get_pixel_size(ttl, &tw, &th);
		pango_layout_get_pixel_size(bdy, &bw, &bh);
		double hh = 14 * pt + th + 4 * pt + bh + 13 * pt;
		cairo_save(cr);
		cairo_translate(cr, x + dx, y);
		cairo_set_source_rgba(cr, 0, 0, 0, 0.35 * a);
		cairo_rectangle(cr, 4 * pt, 6 * pt, sw, hh);
		cairo_fill(cr);
		cairo_set_source_rgba(cr, 0.97, 0.95, 0.90, 0.97 * a);
		cairo_rectangle(cr, 0, 0, sw, hh);
		cairo_fill(cr);
		/* a stamp's red at its left edge: a letter */
		cairo_set_source_rgba(cr, 0.70, 0.18, 0.14, 0.9 * a);
		cairo_rectangle(cr, 0, 0, 4 * pt, hh);
		cairo_fill(cr);
		cairo_set_source_rgba(cr, 0.42, 0.36, 0.30, a);
		cairo_move_to(cr, 16 * pt, 13 * pt);
		pango_cairo_show_layout(cr, ttl);
		cairo_set_source_rgba(cr, 0.18, 0.15, 0.12, a);
		cairo_move_to(cr, 16 * pt, 13 * pt + th + 4 * pt);
		pango_cairo_show_layout(cr, bdy);
		cairo_restore(cr);
		g_object_unref(ttl);
		g_object_unref(bdy);
		y += hh + 10 * pt;
	}
}

/* ---- a program put in the game space by hand ---- */

/* the plate: on the front of the board over the right bay, as the one
 * back to the bookcase is over the left */
static void add_plate_box(int w, int h, double b[4])
{
	struct xf x;
	view_xf(w, h, &x);
	double tl[2], tr[2];
	at(&x, GS_BAY[g_look][5][0], &tl[0], &tl[1]);
	at(&x, GS_BAY[g_look][5][1], &tr[0], &tr[1]);
	double pt = desk_px_per_pt(w);
	double bw = 132.0 * pt, bh = 21.0 * pt;
	double cx = (tl[0] + tr[0]) * 0.5, top = fmin(tl[1], tr[1]);
	b[0] = cx - bw * 0.5;
	b[1] = top - bh * 0.55;
	b[2] = bw;
	b[3] = bh;
}

bool desk_gs_add_plate_at(int w, int h, double px, double py)
{
	if (!desk_gs_ready()) {
		return false;
	}
	double b[4];
	add_plate_box(w, h, b);
	double pad = 6.0 * desk_px_per_pt(w);
	return px >= b[0] - pad && px <= b[0] + b[2] + pad && py >= b[1] - pad && py <= b[1] + b[3] + pad;
}

void desk_gs_draw_add_plate(cairo_t *cr, int w, int h, bool hot)
{
	double b[4];
	add_plate_box(w, h, b);
	char label[96];
	snprintf(label, sizeof label, "+ %s", TR("ADD A GAME"));
	desk_gs_brass(cr, b[0], b[1], b[2], b[3], label, hot);
}

/* the sheet: its box, its first row's top, a row's height (the screen's) */
static void pick_box(int w, int h, double b[4], double *row0, double *rowh)
{
	double pt = desk_px_per_pt(w);
	double bw = fmin(w * 0.50, 640.0 * pt), bh = h * 0.82;
	b[0] = (w - bw) * 0.5;
	b[1] = (h - bh) * 0.5;
	b[2] = bw;
	b[3] = bh;
	*row0 = b[1] + 96.0 * pt;
	*rowh = 40.0 * pt;
}

int desk_gs_pick_rows(int w, int h)
{
	double b[4], r0, rh;
	pick_box(w, h, b, &r0, &rh);
	return (int)fmax(1.0, floor((b[1] + b[3] - 18.0 * desk_px_per_pt(w) - r0) / rh));
}

int desk_gs_pick_at(int w, int h, int n, int scroll, double px, double py)
{
	double b[4], r0, rh;
	pick_box(w, h, b, &r0, &rh);
	if (px < b[0] || px > b[0] + b[2] || py < b[1] || py > b[1] + b[3]) {
		return -2;
	}
	if (py < r0) {
		return -1;
	}
	int k = (int)floor((py - r0) / rh);
	if (k >= desk_gs_pick_rows(w, h)) {
		return -1;
	}
	k += scroll;
	return k >= 0 && k < n ? k : -1;
}

/* a program's icon (PNG), kept as the covers are */
static cairo_surface_t *icon_of(const char *path)
{
	if (!path || !path[0]) {
		return NULL;
	}
	struct desk_game probe;
	memset(&probe, 0, sizeof probe);
	snprintf(probe.cover, sizeof probe.cover, "%s", path);
	size_t len = strlen(path);
	if (len < 4 || strcasecmp(path + len - 4, ".png")) {
		return NULL;
	}
	return cover_of(&probe);
}

void desk_gs_draw_pick(cairo_t *cr, int w, int h, const struct desk_gs_pick *items, int n, int scroll, int hover)
{
	double pt = desk_px_per_pt(w);
	double b[4], r0, rh;
	pick_box(w, h, b, &r0, &rh);
	/* the room back behind it */
	cairo_set_source_rgba(cr, 0.02, 0.015, 0.01, 0.55);
	cairo_paint(cr);
	/* a sheet of paper, its shadow under it */
	cairo_save(cr);
	cairo_set_source_rgba(cr, 0, 0, 0, 0.40);
	cairo_rectangle(cr, b[0] + 6 * pt, b[1] + 9 * pt, b[2], b[3]);
	cairo_fill(cr);
	cairo_pattern_t *pg = cairo_pattern_create_linear(0, b[1], 0, b[1] + b[3]);
	cairo_pattern_add_color_stop_rgb(pg, 0.0, 0.97, 0.95, 0.90);
	cairo_pattern_add_color_stop_rgb(pg, 1.0, 0.92, 0.89, 0.83);
	cairo_set_source(cr, pg);
	cairo_rectangle(cr, b[0], b[1], b[2], b[3]);
	cairo_fill(cr);
	cairo_pattern_destroy(pg);
	double ink[3] = { 0.20, 0.17, 0.14 }, grey[3] = { 0.45, 0.41, 0.36 };
	cairo_set_source_rgb(cr, ink[0], ink[1], ink[2]);
	text_at(cr, TR("Put a program in the game space"), DESK_FONT_DISPLAY, 24 * pt, true, b[0] + 26 * pt,
		b[1] + 20 * pt, b[2] - 52 * pt, NULL, NULL);
	cairo_set_source_rgb(cr, grey[0], grey[1], grey[2]);
	text_at(cr, TR("Click one to put it in; again to take it out."), DESK_FONT_UI, 12.5 * pt, false,
		b[0] + 27 * pt, b[1] + 58 * pt, b[2] - 54 * pt, NULL, NULL);
	int rows = desk_gs_pick_rows(w, h);
	cairo_save(cr);
	cairo_rectangle(cr, b[0], r0 - 2, b[2], rows * rh + 4);
	cairo_clip(cr);
	for (int r = 0; r < rows; r++) {
		int k = scroll + r;
		if (k < 0 || k >= n) {
			break;
		}
		double y = r0 + r * rh;
		if (k == hover) {
			cairo_set_source_rgba(cr, 0.85, 0.72, 0.42, 0.30);
			cairo_rectangle(cr, b[0] + 12 * pt, y + 2, b[2] - 24 * pt, rh - 4);
			cairo_fill(cr);
		}
		/* its icon, its name, and whether it is in the game space */
		cairo_surface_t *ic = icon_of(items[k].icon);
		double isz = rh * 0.72;
		if (ic) {
			double iw = cairo_image_surface_get_width(ic), ih = cairo_image_surface_get_height(ic);
			double kk = isz / fmax(iw, ih);
			cairo_save(cr);
			cairo_translate(cr, b[0] + 26 * pt, y + (rh - ih * kk) * 0.5);
			cairo_scale(cr, kk, kk);
			cairo_set_source_surface(cr, ic, 0, 0);
			cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
			cairo_paint(cr);
			cairo_restore(cr);
		}
		cairo_set_source_rgb(cr, ink[0], ink[1], ink[2]);
		text_at(cr, items[k].name, DESK_FONT_PRINT, 16 * pt, items[k].state != 0, b[0] + 26 * pt + isz + 14 * pt,
			y + (rh - 22 * pt) * 0.5, b[2] * 0.56, NULL, NULL);
		if (items[k].state) {
			const char *st = items[k].state == 2 ? TR("Put here by hand") : TR("In the game space");
			PangoLayout *ly = text_layout(cr, st, DESK_FONT_UI, 12 * pt, false, -1);
			int lw, lh;
			pango_layout_get_pixel_size(ly, &lw, &lh);
			cairo_set_source_rgb(cr, items[k].state == 2 ? 0.16 : grey[0], items[k].state == 2 ? 0.40 : grey[1],
				items[k].state == 2 ? 0.22 : grey[2]);
			cairo_move_to(cr, b[0] + b[2] - 26 * pt - lw, y + (rh - lh) * 0.5);
			pango_cairo_show_layout(cr, ly);
			g_object_unref(ly);
		}
		cairo_set_source_rgba(cr, grey[0], grey[1], grey[2], 0.25);
		cairo_set_line_width(cr, 1);
		cairo_move_to(cr, b[0] + 20 * pt, y + rh - 0.5);
		cairo_line_to(cr, b[0] + b[2] - 20 * pt, y + rh - 0.5);
		cairo_stroke(cr);
	}
	cairo_restore(cr);
	/* how far down the list it is: a thin bar at the right */
	if (n > rows) {
		double track = rows * rh, th2 = fmax(18 * pt, track * rows / n);
		double ty = r0 + (track - th2) * scroll / fmax(1, n - rows);
		cairo_set_source_rgba(cr, grey[0], grey[1], grey[2], 0.45);
		cairo_rectangle(cr, b[0] + b[2] - 9 * pt, ty, 3 * pt, th2);
		cairo_fill(cr);
	}
	cairo_restore(cr);
}

/* ---- a case open ---- */

/* where the open case's picture lies on the screen at t: from its place in
 * the shelf (small) to the middle of the screen (most of its height) */

static void case_xf_at(int w, int h, int slot, double t, struct case_xf *c)
{
	double s1 = fmin(w * 0.86 / GS_CASE_W, h * 0.94 / GS_CASE_H);
	double ox1 = (w - GS_CASE_W * s1) * 0.5, oy1 = (h - GS_CASE_H * s1) * 0.5;
	double sx = w * 0.5, sy = h * 0.6, s0 = s1 * 0.12;
	if (slot >= 0 && slot < GS_SLOTS) {
		struct xf x;
		view_xf(w, h, &x);
		double q[4][2];
		slot_screen(&x, slot, q);
		sx = (q[0][0] + q[2][0]) * 0.5;
		sy = (q[0][1] + q[2][1]) * 0.5;
		s0 = fabs(q[3][1] - q[0][1]) / (GS_CASE_H * 0.4);
	}
	double e = smooth(0.0, 1.0, t);
	double s = s0 + (s1 - s0) * e;
	/* the middle of the case goes from the slot to the middle of the screen */
	double mx = sx + (w * 0.5 - sx) * e, my = sy + (h * 0.5 - sy) * e;
	c->s = s;
	c->ox = mx - GS_CASE_W * 0.5 * s;
	c->oy = my - GS_CASE_H * 0.5 * s;
	(void)ox1;
	(void)oy1;
}

static void case_pt(const struct case_xf *c, const double p[2], double o[2])
{
	o[0] = p[0] * c->s + c->ox;
	o[1] = p[1] * c->s + c->oy;
}

/* the card: its corners on the screen */
static void card_quad(int w, int h, double q[4][2])
{
	struct case_xf c;
	case_xf_at(w, h, -1, 1.0, &c);
	for (int i = 0; i < 4; i++) {
		case_pt(&c, GS_CARD[i], q[i]);
	}
}

/* the card's note: its part of the card (in the card's own 0..1) */
#define NOTE_Y0 0.66
#define NOTE_Y1 0.97

/* the card's rows: where the first is, how far apart (its own 500 x 712) */
#define CARD_ROW0 (712 * 0.355)
#define CARD_ROW 46.0

static void card_paint(cairo_t *cr, const struct desk_game *g, const char *note, int caret,
	const char *shelf_text, int shelf_caret)
{
	/* the card's own frame: 500 wide, 712 high (125 by 178 mm) */
	const double W = 500, H = 712;
	double ink[3] = { 0.20, 0.17, 0.14 }, grey[3] = { 0.45, 0.41, 0.36 };
	cairo_save(cr);
	cairo_rectangle(cr, 0, 0, W, H * 0.21);
	cairo_clip(cr);
	cairo_save(cr);
	cairo_scale(cr, W / 135.0, W / 135.0);
	cover_paint(cr, 135.0, 190.0, g, false);
	cairo_restore(cr);
	cairo_restore(cr);
	cairo_set_source_rgba(cr, 0, 0, 0, 0.25);
	cairo_rectangle(cr, 0, H * 0.21 - 2, W, 2);
	cairo_fill(cr);
	cairo_set_source_rgb(cr, ink[0], ink[1], ink[2]);
	double tw, th;
	PangoLayout *lay = text_layout(cr, g->name, DESK_FONT_PRINT, 34, true, W - 60);
	pango_layout_set_ellipsize(lay, PANGO_ELLIPSIZE_END);
	pango_layout_set_height(lay, -1);
	cairo_move_to(cr, 30, H * 0.235);
	pango_cairo_show_layout(cr, lay);
	g_object_unref(lay);
	char from[160];
	snprintf(from, sizeof from, "%s", g->steam[0] ? TR("Steam") : TR("On this computer"));
	cairo_set_source_rgb(cr, grey[0], grey[1], grey[2]);
	text_at(cr, from, DESK_FONT_UI, 15, false, 32, H * 0.30, W - 64, &tw, &th);
	char v[4][96];
	time_t now = time(NULL);
	desk_games_hours(g->played, v[0], sizeof v[0]);
	desk_games_when(g->last, now, v[1], sizeof v[1]);
	desk_games_when(g->first, now, v[2], sizeof v[2]);
	const char *keys[4] = { TR("PLAY TIME"), TR("LAST PLAYED"), TR("FIRST PLAYED"), TR("SHELF") };
	/* the shelf it is on: the player's, or where it is from; being named,
	 * what is written so far */
	char shelf[96];
	if (shelf_text) {
		snprintf(shelf, sizeof shelf, "%s", shelf_text);
	} else {
		snprintf(shelf, sizeof shelf, "%s  \u203a", desk_games_shelf_name(g));
	}
	const char *vals[4] = { v[0], v[1], v[2], shelf };
	double y = CARD_ROW0;
	for (int i = 0; i < 4; i++) {
		cairo_set_source_rgb(cr, grey[0], grey[1], grey[2]);
		text_at(cr, keys[i], DESK_FONT_UI, 13, true, 32, y + 8, 170, NULL, NULL);
		if (i == 3) {
			/* (its own colour: it can be changed) */
			cairo_set_source_rgb(cr, 0.16, 0.30, 0.52);
		} else {
			cairo_set_source_rgb(cr, ink[0], ink[1], ink[2]);
		}
		double tw2 = 0, th2 = 0;
		text_at(cr, vals[i], i == 3 && shelf_text ? DESK_FONT_HAND : DESK_FONT_PRINT, i == 3 ? 21 : 23, false, 205,
			y + (i == 3 ? 2 : 0), W - 235, &tw2, &th2);
		if (i == 3 && shelf_text && shelf_caret >= 0) {
			cairo_rectangle(cr, 205 + tw2 + 2, y + 6, 2, 26);
			cairo_fill(cr);
		}
		cairo_set_source_rgba(cr, grey[0], grey[1], grey[2], 0.35);
		cairo_set_line_width(cr, 1);
		cairo_move_to(cr, 30, y + 38);
		cairo_line_to(cr, W - 30, y + 38);
		cairo_stroke(cr);
		y += CARD_ROW;
	}
	if (g->added) {
		/* put here by hand: it can be taken off the shelf again */
		cairo_set_source_rgb(cr, 0.55, 0.20, 0.16);
		PangoLayout *ly = text_layout(cr, TR("Take off the shelf"), DESK_FONT_UI, 14, true, -1);
		int lw, lh;
		pango_layout_get_pixel_size(ly, &lw, &lh);
		cairo_move_to(cr, W - 30 - lw, H - 12 - lh);
		pango_cairo_show_layout(cr, ly);
		g_object_unref(ly);
	}
	/* the note, ruled, in the player's hand */
	double ny0 = H * NOTE_Y0;
	cairo_set_source_rgb(cr, grey[0], grey[1], grey[2]);
	text_at(cr, TR("NOTE"), DESK_FONT_UI, 13, true, 32, ny0 - 28, 200, NULL, NULL);
	cairo_set_source_rgba(cr, 0.55, 0.65, 0.80, 0.55);
	cairo_set_line_width(cr, 1);
	for (int i = 1; i <= 5; i++) {
		double ly = ny0 + i * 38;
		if (ly > H * NOTE_Y1) {
			break;
		}
		cairo_move_to(cr, 30, ly);
		cairo_line_to(cr, W - 30, ly);
	}
	cairo_stroke(cr);
	const char *n = note ? note : g->note;
	if (n && n[0]) {
		cairo_set_source_rgb(cr, 0.12, 0.20, 0.45);
		lay = text_layout(cr, n, DESK_FONT_HAND, 25, false, W - 76);
		pango_layout_set_spacing(lay, (int)(6 * PANGO_SCALE));
		cairo_move_to(cr, 38, ny0 + 4);
		pango_cairo_show_layout(cr, lay);
		if (caret >= 0) {
			PangoRectangle pos;
			int at = caret > (int)strlen(n) ? (int)strlen(n) : caret;
			pango_layout_get_cursor_pos(lay, at, &pos, NULL);
			cairo_rectangle(cr, 38 + pos.x / (double)PANGO_SCALE, ny0 + 4 + pos.y / (double)PANGO_SCALE, 2,
				pos.height / (double)PANGO_SCALE);
			cairo_fill(cr);
		}
		g_object_unref(lay);
	} else if (caret >= 0) {
		cairo_set_source_rgb(cr, 0.12, 0.20, 0.45);
		cairo_rectangle(cr, 38, ny0 + 8, 2, 28);
		cairo_fill(cr);
	} else {
		cairo_set_source_rgba(cr, grey[0], grey[1], grey[2], 0.8);
		text_at(cr, TR("Write a note…"), DESK_FONT_HAND, 22, false, 40, ny0 + 6, W - 80, NULL, NULL);
	}
}

/* the disc's label: the game's picture round the hole, its name over it */
#define LABEL_IN 0.387
#define LABEL_OUT 0.975
static void label_paint(cairo_t *cr, const struct desk_game *g)
{
	/* the unit circle: the printed ring between the mirror band and the
	 * clear rim (gamespace.py: 23.2 to 58.5 of 60 mm; the picture has the
	 * clear middle and the band, 2026-12-15) */
	cairo_save(cr);
	cairo_arc(cr, 0, 0, LABEL_OUT, 0, 2 * M_PI);
	cairo_arc_negative(cr, 0, 0, LABEL_IN, 2 * M_PI, 0);
	cairo_clip(cr);
	cairo_save(cr);
	cairo_translate(cr, -1, -1);
	cairo_scale(cr, 2.0 / 135.0, 2.0 / 135.0);
	cover_paint(cr, 135.0, 135.0, g, false);
	cairo_restore(cr);
	if (cover_of(g)) {
		/* its own cover has its name in it: not printed again over it
		 * (2026-12-15: twice, one over the other, it looked made up) */
		cairo_restore(cr);
		return;
	}
	cairo_set_source_rgba(cr, 0, 0, 0, 0.3);
	cairo_rectangle(cr, -1, -0.80, 2, 0.24);
	cairo_fill(cr);
	cairo_set_source_rgba(cr, 1, 0.97, 0.9, 0.95);
	cairo_scale(cr, 1.0 / 400.0, 1.0 / 400.0);
	PangoLayout *lay = text_layout(cr, g->name, DESK_FONT_DISPLAY, 38, true, 600);
	pango_layout_set_alignment(lay, PANGO_ALIGN_CENTER);
	pango_layout_set_ellipsize(lay, PANGO_ELLIPSIZE_END);
	pango_layout_set_height(lay, -1);
	int iw, ih;
	pango_layout_get_pixel_size(lay, &iw, &ih);
	cairo_move_to(cr, -300, -272 - ih * 0.5);
	pango_cairo_show_layout(cr, lay);
	g_object_unref(lay);
	cairo_restore(cr);
}

static void disc_frame(const struct case_xf *c, cairo_matrix_t *m)
{
	double cc[2], tp[2], rt[2];
	case_pt(c, GS_DISC[0], cc);
	case_pt(c, GS_DISC[1], tp);
	case_pt(c, GS_DISC[2], rt);
	cairo_matrix_init(m, rt[0] - cc[0], rt[1] - cc[1], cc[0] - tp[0], cc[1] - tp[1], cc[0], cc[1]);
}

/* ---- the case taken out, turned and opened ----
 *
 * The case is drawn as the solid it is while it moves: drawn out of
 * its place spine first, turned until its cover faces the eye, brought up in
 * front of it, and its cover swung open towards the eye like a book's. It is
 * the open case of the picture (art/gamespace/gamespace.py case_scene: two
 * halves as thick as half the case, the spine between them, its own camera),
 * so that at the end the picture can take over where it stands.
 *
 * In the picture's room (metres; x right, y away from the eye, z up; the eye
 * GS_CASE_EYE in front of the middle): the tray, the right half, stands
 * still in the case's own frame; the cover turns about the line between the
 * halves at x = 0, from in front of the tray (shut) to left of it (open);
 * the spine is the face between the tray's back edge and the cover's front
 * one, its outside to the left when shut (the title) and its inside between
 * the halves when open. */

static void case_view_init(int w, int h, struct case_view *v)
{
	memset(v, 0, sizeof *v);
	v->f = GS_CASE_W * 0.5 / tan(GS_CASE_FOV_DEG * M_PI / 360.0);
	v->cx = GS_CASE_W * 0.5;
	v->cy = GS_CASE_H * 0.5;
	case_xf_at(w, h, -1, 1.0, &v->xf);
}

/* a point of the case (its own frame) into the room, and onto the screen */
static void case_world(const struct case_pose *p, const double l[3], double o[3])
{
	double cy = cos(p->yaw), sy = sin(p->yaw), ct = cos(p->tip), st = sin(p->tip);
	double x = l[0] * cy - l[1] * sy, y = l[0] * sy + l[1] * cy, z = l[2];
	if (p->wall) {
		/* on a shelf of the wall: its metres made the room's units, and
		 * its right the room's z, its away the room's x, its up the
		 * room's y (seen spine out, yaw pi/2, as the cases stand) */
		double k = GS_SHELF_CASE_H / GS_CASE_TALL;
		o[0] = p->at[0] + y * k;
		o[1] = p->at[1] + z * k;
		o[2] = p->at[2] + x * k;
		return;
	}
	/* tipped as the picture's case is, about x (GS_CASE_TIP_DEG: from
	 * 2026-12-15 its top away from the eye, as one open on a desk is seen) */
	o[0] = p->at[0] + x;
	o[1] = p->at[1] + y * ct - z * st;
	o[2] = p->at[2] + y * st + z * ct;
}

static void case_screen(const struct case_view *v, const double r[3], double o[2])
{
	if (v->wall) {
		double px = 0, py = 0;
		photo_px(r, &px, &py);
		at(&v->wx, (const double[2]) { px, py }, &o[0], &o[1]);
		return;
	}
	double d = fmax(1e-3, r[1] + GS_CASE_EYE);
	double px = v->cx + r[0] / d * v->f, py = v->cy - r[2] / d * v->f;
	o[0] = px * v->xf.s + v->xf.ox;
	o[1] = py * v->xf.s + v->xf.oy;
}

/* how far from the eye, for drawing the far faces first */
static double case_depth(const struct case_view *v, const double r[3])
{
	return v->wall ? r[0] : r[1];
}

/* the cover's points: shut in front of the tray, turned about the line
 * between the halves (x 0, y -s/2) towards the eye by open * pi */
static void cover_pt(double open, double x, double y, double z, double o[3])
{
	double s = GS_CASE_THICK * 0.5, th = open * M_PI;
	double dx = x, dy = y + s * 0.5;
	o[0] = dx * cos(th) + dy * sin(th);
	o[1] = -dx * sin(th) + dy * cos(th) - s * 0.5;
	o[2] = z;
}

/* what is on a face */
enum case_face_kind { CF_PLAIN, CF_COVER, CF_CARD, CF_TRAY, CF_SPINE, CF_TRAY_EMPTY, CF_KINDS };

struct case_face {
	double r[4][3];     /* in the room: top left, top right, bottom right, bottom left, seen from outside */
	enum case_face_kind kind;
	double depth;
};

/* the textures, made once for a game (its name and its note) */
static struct {
	uint64_t key;
	cairo_surface_t *tex[CF_KINDS];
} g_ctex;

/* the plastic of the case being drawn (case_solid) */
static double g_plastic[3] = { 0.16, 0.17, 0.20 };

static uint64_t fnv(uint64_t h, const void *p, size_t n)
{
	const unsigned char *b = p;
	for (size_t i = 0; i < n; i++) {
		h = (h ^ b[i]) * 1099511628211ull;
	}
	return h;
}

static uint64_t case_tex_key(const struct desk_game *g, const char *note)
{
	const char *nt = note ? note : g->note;
	uint64_t key = fnv(14695981039346656037ull, g->name, strlen(g->name) + 1);
	key = fnv(key, nt, strlen(nt) + 1);
	key = fnv(key, &g->r, sizeof g->r);
	key = fnv(key, &g->g, sizeof g->g);
	key = fnv(key, &g->from, sizeof g->from);
	key = fnv(key, g->cover, strlen(g->cover));
	return fnv(key, &g->b, sizeof g->b);
}

static bool case_tex_made(const struct desk_game *g, const char *note, enum case_face_kind k)
{
	return g_ctex.key == case_tex_key(g, note) && g_ctex.tex[k];
}

/* ---- the open case put together (2026-12-15) ----
 *
 * The picture of the case open (art/gamespace/gamespace.py case_scene: real
 * sizes, a rim round each half, the clips, the hub; its disc out of it), its
 * plastic dyed the colour of where the game is from but for the card, the
 * plastic's shine added over the dye, the card written on; and the disc
 * (gs-disc.png: clear at its middle and its rim, the mirror band, its shadow)
 * with its label printed on and its shine, laid over it where it lies. Each
 * made again only when what is on it changes. */

/* the unit circle of the disc, in the open case's pixels moved by ox, oy */
static void disc_unit(cairo_matrix_t *m, double ox, double oy)
{
	const double *cc = GS_DISC[0], *tp = GS_DISC[1], *rt = GS_DISC[2];
	cairo_matrix_init(m, rt[0] - cc[0], rt[1] - cc[1], cc[0] - tp[0], cc[1] - tp[1], cc[0] + ox, cc[1] + oy);
}

/* a disc without its picture (the art from before): silver, the label on it */
static void disc_plain(cairo_t *cr, const struct desk_game *g)
{
	cairo_pattern_t *sil = cairo_pattern_create_linear(-1, -1, 1, 1);
	cairo_pattern_add_color_stop_rgb(sil, 0.0, 0.92, 0.93, 0.96);
	cairo_pattern_add_color_stop_rgb(sil, 0.45, 0.62, 0.64, 0.70);
	cairo_pattern_add_color_stop_rgb(sil, 0.55, 0.88, 0.86, 0.95);
	cairo_pattern_add_color_stop_rgb(sil, 1.0, 0.55, 0.57, 0.62);
	cairo_arc(cr, 0, 0, 1.0, 0, 2 * M_PI);
	cairo_arc_negative(cr, 0, 0, 0.13, 2 * M_PI, 0);
	cairo_set_source(cr, sil);
	cairo_fill(cr);
	cairo_pattern_destroy(sil);
	cairo_push_group(cr);
	cairo_set_source_rgb(cr, 1, 1, 1);
	cairo_paint(cr);
	label_paint(cr, g);
	cairo_pop_group_to_source(cr);
	cairo_save(cr);
	cairo_arc(cr, 0, 0, LABEL_OUT, 0, 2 * M_PI);
	cairo_arc_negative(cr, 0, 0, LABEL_IN, 2 * M_PI, 0);
	cairo_clip(cr);
	cairo_set_operator(cr, CAIRO_OPERATOR_MULTIPLY);
	cairo_paint(cr);
	cairo_restore(cr);
}

/* the card written on: its own 500 x 712 (125 by 178 mm) */
static void card_fill(cairo_surface_t *card, const struct desk_game *g, const char *note, int caret,
	const char *shelf_text, int shelf_caret)
{
	cairo_t *c2 = cairo_create(card);
	cairo_set_source_rgb(c2, 1, 1, 1);
	cairo_paint(c2);
	card_paint(c2, g, note, caret, shelf_text, shelf_caret);
	cairo_destroy(c2);
	cairo_surface_flush(card);
}

/* the case open, its disc out, into cr in the picture's own pixels */
static void open_compose(cairo_t *cr, const struct desk_game *g, cairo_surface_t *card)
{
	const struct from_style *st = style_of(g->from);
	cairo_save(cr);
	cairo_set_source_surface(cr, A.open, 0, 0);
	cairo_paint(cr);
	/* the dye, where the picture is but for the card */
	cairo_save(cr);
	cairo_rectangle(cr, 0, 0, GS_CASE_W, GS_CASE_H);
	quad_path(cr, GS_CARD);
	cairo_set_fill_rule(cr, CAIRO_FILL_RULE_EVEN_ODD);
	cairo_clip(cr);
	cairo_set_operator(cr, CAIRO_OPERATOR_MULTIPLY);
	cairo_set_source_rgb(cr, st->plastic[0], st->plastic[1], st->plastic[2]);
	cairo_mask_surface(cr, A.open, 0, 0);
	cairo_restore(cr);
	/* the plastic's shine over the dye */
	if (A.open_gloss) {
		cairo_save(cr);
		cairo_set_operator(cr, CAIRO_OPERATOR_ADD);
		cairo_set_source_surface(cr, A.open_gloss, 0, 0);
		cairo_mask_surface(cr, A.open, 0, 0);
		cairo_restore(cr);
	}
	/* the card, written on: over the blank card, which keeps the light it
	 * was rendered in */
	if (card) {
		cairo_save(cr);
		quad_path(cr, GS_CARD);
		cairo_clip(cr);
		cairo_matrix_t m;
		quad_matrix(&m, GS_CARD[0], GS_CARD[1], GS_CARD[3]);
		cairo_transform(cr, &m);
		cairo_scale(cr, 1.0 / 500.0, 1.0 / 712.0);
		cairo_set_source_surface(cr, card, 0, 0);
		cairo_set_operator(cr, CAIRO_OPERATOR_MULTIPLY);
		cairo_paint(cr);
		cairo_restore(cr);
	}
	cairo_restore(cr);
}

static cairo_surface_t *g_open, *g_disc;
static uint64_t g_open_key, g_disc_key;

/* the case put together with this card (key: what is on the card) */
static cairo_surface_t *open_sheet(const struct desk_game *g, cairo_surface_t *card, uint64_t card_key)
{
	uint64_t key = fnv(card_key, &g->from, sizeof g->from);
	if (g_open && key == g_open_key) {
		return g_open;
	}
	if (!g_open) {
		g_open = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, GS_CASE_W, GS_CASE_H);
	}
	cairo_t *cr = cairo_create(g_open);
	cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
	cairo_paint(cr);
	cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
	open_compose(cr, g, card);
	cairo_destroy(cr);
	cairo_surface_flush(g_open);
	g_open_key = key;
	return g_open;
}

/* the disc printed: its picture (its box's) with the label on its ring and
 * its shine over that; or none, the art from before */
static cairo_surface_t *disc_sheet(const struct desk_game *g)
{
	if (!A.disc) {
		return NULL;
	}
	uint64_t key = fnv(14695981039346656037ull, g->name, strlen(g->name) + 1);
	key = fnv(key, g->id, strlen(g->id) + 1);
	key = fnv(key, &g->from, sizeof g->from);
	if (g_disc && key == g_disc_key) {
		return g_disc;
	}
	if (!g_disc) {
		g_disc = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, GS_DISC_BOX[2], GS_DISC_BOX[3]);
	}
	cairo_t *cr = cairo_create(g_disc);
	cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
	cairo_set_source_surface(cr, A.disc, 0, 0);
	cairo_paint(cr);
	cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
	cairo_save(cr);
	cairo_matrix_t dm;
	disc_unit(&dm, -GS_DISC_BOX[0], -GS_DISC_BOX[1]);
	cairo_transform(cr, &dm);
	cairo_push_group(cr);
	label_paint(cr, g);
	cairo_pop_group_to_source(cr);
	cairo_set_operator(cr, CAIRO_OPERATOR_MULTIPLY);
	cairo_paint(cr);
	cairo_restore(cr);
	if (A.disc_gloss) {
		cairo_set_operator(cr, CAIRO_OPERATOR_ADD);
		cairo_set_source_surface(cr, A.disc_gloss, 0, 0);
		cairo_mask_surface(cr, A.disc, 0, 0);
	}
	cairo_destroy(cr);
	cairo_surface_flush(g_disc);
	g_disc_key = key;
	return g_disc;
}

/* A half of the case put together, as a face of the case drawn while it
 * moves (case_solid): the cover's inside with the card, or the tray with
 * or without its disc -- the picture's, its quad laid flat into tw x th. */
static cairo_surface_t *half_tex(const struct desk_game *g, const char *note, bool cover, bool disc, int tw, int th)
{
	cairo_surface_t *ds = disc ? disc_sheet(g) : NULL;
	if (disc && !ds) {
		return NULL;
	}
	cairo_surface_t *card = NULL;
	if (cover) {
		card = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 500, 712);
		card_fill(card, g, note, -1, NULL, -1);
	}
	/* (only the half's part of the picture put together: a third of it) */
	const double (*q)[2] = cover ? GS_CASE_COVER : GS_CASE_TRAY;
	double x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9;
	for (int i = 0; i < 4; i++) {
		x0 = fmin(x0, q[i][0]);
		y0 = fmin(y0, q[i][1]);
		x1 = fmax(x1, q[i][0]);
		y1 = fmax(y1, q[i][1]);
	}
	x0 = floor(x0) - 1;
	y0 = floor(y0) - 1;
	cairo_surface_t *pic = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, (int)ceil(x1 - x0) + 2,
		(int)ceil(y1 - y0) + 2);
	cairo_t *pc = cairo_create(pic);
	cairo_translate(pc, -x0, -y0);
	open_compose(pc, g, card);
	if (ds) {
		cairo_set_source_surface(pc, ds, GS_DISC_BOX[0], GS_DISC_BOX[1]);
		cairo_paint(pc);
	}
	cairo_destroy(pc);
	cairo_surface_flush(pic);
	cairo_surface_t *t = cairo_image_surface_create(CAIRO_FORMAT_RGB24, tw, th);
	cairo_t *cr = cairo_create(t);
	/* (the picture's rounded corners: the plastic under them) */
	const double *pl = style_of(g->from)->plastic;
	cairo_set_source_rgb(cr, pl[0] * 0.55, pl[1] * 0.55, pl[2] * 0.55);
	cairo_paint(cr);
	double tq[4][2] = { { 0, 0 }, { tw, 0 }, { tw, th }, { 0, th } };
	static const int TRI[2][3] = { { 0, 1, 3 }, { 1, 2, 3 } };
	for (int k = 0; k < 2; k++) {
		const double *s0 = q[TRI[k][0]], *s1 = q[TRI[k][1]], *s2 = q[TRI[k][2]];
		const double *t0 = tq[TRI[k][0]], *t1 = tq[TRI[k][1]], *t2 = tq[TRI[k][2]];
		/* the affine taking the picture's triangle onto the face's */
		double ax = s1[0] - s0[0], ay = s1[1] - s0[1], bx = s2[0] - s0[0], by = s2[1] - s0[1];
		double det = ax * by - bx * ay;
		if (fabs(det) < 1e-9) {
			continue;
		}
		double px = t1[0] - t0[0], py = t1[1] - t0[1], qx = t2[0] - t0[0], qy = t2[1] - t0[1];
		cairo_matrix_t m;
		m.xx = (px * by - qx * ay) / det;
		m.xy = (qx * ax - px * bx) / det;
		m.yx = (py * by - qy * ay) / det;
		m.yy = (qy * ax - py * bx) / det;
		m.x0 = t0[0] - m.xx * s0[0] - m.xy * s0[1];
		m.y0 = t0[1] - m.yx * s0[0] - m.yy * s0[1];
		cairo_save(cr);
		cairo_move_to(cr, t0[0], t0[1]);
		cairo_line_to(cr, t1[0], t1[1]);
		cairo_line_to(cr, t2[0], t2[1]);
		cairo_close_path(cr);
		cairo_clip(cr);
		cairo_transform(cr, &m);
		cairo_set_source_surface(cr, pic, x0, y0);
		cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
		cairo_paint(cr);
		cairo_restore(cr);
	}
	cairo_destroy(cr);
	cairo_surface_flush(t);
	cairo_surface_destroy(pic);
	if (card) {
		cairo_surface_destroy(card);
	}
	return t;
}

static cairo_surface_t *case_tex(const struct desk_game *g, const char *note, enum case_face_kind k)
{
	uint64_t key = case_tex_key(g, note);
	if (key != g_ctex.key) {
		for (int i = 0; i < CF_KINDS; i++) {
			if (g_ctex.tex[i]) {
				cairo_surface_destroy(g_ctex.tex[i]);
				g_ctex.tex[i] = NULL;
			}
		}
		g_ctex.key = key;
	}
	if (g_ctex.tex[k]) {
		return g_ctex.tex[k];
	}
	/* sizes in the face's own shape, fine enough for the case up close */
	double W = GS_CASE_HALF_W, H = GS_CASE_TALL;
	int tw = k == CF_SPINE ? 96 : 540, th = k == CF_SPINE ? (int)(96 * H / GS_CASE_THICK) : (int)(540 * H / W);
	if (k == CF_CARD || k == CF_TRAY || k == CF_TRAY_EMPTY) {
		/* (2026-12-15) the halves as the picture has them, put together */
		cairo_surface_t *ht = half_tex(g, note, k == CF_CARD, k == CF_TRAY, tw, th);
		if (ht) {
			g_ctex.tex[k] = ht;
			return ht;
		}
	}
	cairo_surface_t *t = cairo_image_surface_create(CAIRO_FORMAT_RGB24, tw, th);
	cairo_t *cr = cairo_create(t);
	if (k == CF_SPINE) {
		spine_face_paint(cr, tw, th, g);
	} else if (k == CF_COVER) {
		cairo_scale(cr, tw / 135.0, th / 190.0);
		cover_paint(cr, 135.0, 190.0, g, true);
	} else {
		/* the plastic inside a half */
		cairo_set_source_rgb(cr, g_plastic[0] * 0.92, g_plastic[1] * 0.92, g_plastic[2] * 0.92);
		cairo_paint(cr);
		double k2 = tw / W;   /* pixels to a metre */
		if (k == CF_CARD) {
			/* the card in the middle of the cover's inside, held by two clips
			 * at its outer edge (the left, seen open) */
			double cw = 0.125 * k2, ch = 0.178 * k2;
			double x = (tw - cw) * 0.5, y = (th - ch) * 0.5;
			cairo_save(cr);
			cairo_translate(cr, x, y);
			cairo_scale(cr, cw / 500.0, ch / 712.0);
			cairo_set_source_rgb(cr, 0.93, 0.92, 0.88);
			cairo_rectangle(cr, 0, 0, 500, 712);
			cairo_fill(cr);
			card_paint(cr, g, note, -1, NULL, -1);
			cairo_restore(cr);
			cairo_set_source_rgb(cr, 0.10, 0.11, 0.13);
			for (int i = -1; i <= 1; i += 2) {
				cairo_rectangle(cr, x - 0.004 * k2, th * 0.5 + i * 0.072 * k2 - 0.008 * k2, 0.012 * k2,
					0.016 * k2);
			}
			cairo_fill(cr);
		} else if (k == CF_TRAY_EMPTY) {
			/* its disc gone (into the console): the hub, a ring round where it lay */
			double cx = tw * 0.5, cy = th * 0.5, rr = 0.06 * k2;
			cairo_arc(cr, cx, cy, rr, 0, 2 * M_PI);
			cairo_arc_negative(cr, cx, cy, rr * 0.19, 2 * M_PI, 0);
			cairo_set_source_rgb(cr, g_plastic[0] * 0.80, g_plastic[1] * 0.80, g_plastic[2] * 0.80);
			cairo_fill(cr);
			cairo_arc(cr, cx, cy, rr * 0.17, 0, 2 * M_PI);
			cairo_set_source_rgb(cr, g_plastic[0] * 1.05, g_plastic[1] * 1.05, g_plastic[2] * 1.05);
			cairo_fill(cr);
		} else {
			/* the disc on its hub, in the middle of the tray */
			double cx = tw * 0.5, cy = th * 0.5, rr = 0.06 * k2;
			cairo_save(cr);
			cairo_translate(cr, cx, cy);
			cairo_scale(cr, rr, rr);
			disc_plain(cr, g);
			cairo_restore(cr);
		}
	}
	cairo_destroy(cr);
	cairo_surface_flush(t);
	g_ctex.tex[k] = t;
	return t;
}

static void v3_sub(const double a[3], const double b[3], double o[3])
{
	o[0] = a[0] - b[0];
	o[1] = a[1] - b[1];
	o[2] = a[2] - b[2];
}

static void face_normal(const struct case_face *f, double n[3])
{
	double e1[3], e2[3];
	v3_sub(f->r[1], f->r[0], e1);
	v3_sub(f->r[3], f->r[0], e2);
	/* (corners go round clockwise seen from outside, y away: this points out) */
	v_cross(e2, e1, n);
	v_norm(n);
}

/* the six faces of a box of the case's frame, through the pose (cover: the
 * cover's, turned) -- each kind as given, -1 not drawn */
static int case_box(const struct case_pose *p, const double lo[3], const double hi[3], bool cover,
	const int kinds[6], struct case_face *out)
{
	/* the box's corners: x lo/hi, y lo/hi (lo nearer the eye), z lo/hi */
	double c[8][3];
	for (int i = 0; i < 8; i++) {
		double l[3] = { i & 1 ? hi[0] : lo[0], i & 2 ? hi[1] : lo[1], i & 4 ? hi[2] : lo[2] };
		if (cover) {
			double t[3];
			cover_pt(p->open, l[0], l[1], l[2], t);
			l[0] = t[0];
			l[1] = t[1];
			l[2] = t[2];
		}
		case_world(p, l, c[i]);
	}
	/* front (y lo), back (y hi), left (x lo), right (x hi), top (z hi), bottom (z lo):
	 * corners top left, top right, bottom right, bottom left, seen from outside */
	static const int F[6][4] = {
		{ 4, 5, 1, 0 }, { 7, 6, 2, 3 }, { 6, 4, 0, 2 }, { 5, 7, 3, 1 }, { 6, 7, 5, 4 }, { 0, 1, 3, 2 },
	};
	int n = 0;
	for (int i = 0; i < 6; i++) {
		if (kinds[i] < 0) {
			continue;
		}
		for (int k = 0; k < 4; k++) {
			memcpy(out[n].r[k], c[F[i][k]], sizeof out[n].r[k]);
		}
		out[n].kind = (enum case_face_kind)kinds[i];
		n++;
	}
	return n;
}

/* A face's picture t laid on it, with op: in strips across, each two
 * triangles laid flat between the corners they have in the room -- exact at
 * every corner, so the strips meet, and as near to the perspective as the eye
 * can tell at this size. The triangles are cut without smoothing, so that
 * each pixel is one of theirs and none is half of two (a seam); the face's
 * own edge is cut smooth after. */
static void face_tex(cairo_t *cr, const struct case_view *v, const struct case_face *f, cairo_surface_t *t,
	cairo_operator_t op)
{
	double q[4][2];
	for (int k = 0; k < 4; k++) {
		case_screen(v, f->r[k], q[k]);
	}
	double tw = cairo_image_surface_get_width(t), th = cairo_image_surface_get_height(t);
	const int N = 24;
	/* (the face's own outline first: the smooth edge, and the group
	 * no bigger than the face) */
	cairo_save(cr);
	quad_path(cr, q);
	cairo_clip(cr);
	cairo_push_group(cr);
	cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
	cairo_set_antialias(cr, CAIRO_ANTIALIAS_NONE);
	for (int i = 0; i < N; i++) {
		double u0 = (double)i / N, u1 = (double)(i + 1) / N;
		double a[3], b[3], c3[3], d[3], sq[4][2];
		for (int k = 0; k < 3; k++) {
			a[k] = f->r[0][k] + (f->r[1][k] - f->r[0][k]) * u0;
			b[k] = f->r[0][k] + (f->r[1][k] - f->r[0][k]) * u1;
			c3[k] = f->r[3][k] + (f->r[2][k] - f->r[3][k]) * u1;
			d[k] = f->r[3][k] + (f->r[2][k] - f->r[3][k]) * u0;
		}
		case_screen(v, a, sq[0]);
		case_screen(v, b, sq[1]);
		case_screen(v, c3, sq[2]);
		case_screen(v, d, sq[3]);
		/* the picture's corners of the strip, in its pixels */
		double tq[4][2] = { { u0 * tw, 0 }, { u1 * tw, 0 }, { u1 * tw, th }, { u0 * tw, th } };
		static const int TRI[2][3] = { { 0, 1, 3 }, { 1, 2, 3 } };
		for (int k = 0; k < 2; k++) {
			const double *s0 = sq[TRI[k][0]], *s1 = sq[TRI[k][1]], *s2 = sq[TRI[k][2]];
			const double *t0 = tq[TRI[k][0]], *t1 = tq[TRI[k][1]], *t2 = tq[TRI[k][2]];
			/* the affine taking the picture's triangle onto the screen's */
			double ax = t1[0] - t0[0], ay = t1[1] - t0[1], bx = t2[0] - t0[0], by = t2[1] - t0[1];
			double det = ax * by - bx * ay;
			if (fabs(det) < 1e-9) {
				continue;
			}
			double px = s1[0] - s0[0], py = s1[1] - s0[1], qx = s2[0] - s0[0], qy = s2[1] - s0[1];
			cairo_matrix_t m;
			m.xx = (px * by - qx * ay) / det;
			m.xy = (qx * ax - px * bx) / det;
			m.yx = (py * by - qy * ay) / det;
			m.yy = (qy * ax - py * bx) / det;
			m.x0 = s0[0] - m.xx * t0[0] - m.xy * t0[1];
			m.y0 = s0[1] - m.yx * t0[0] - m.yy * t0[1];
			cairo_save(cr);
			cairo_move_to(cr, s0[0], s0[1]);
			cairo_line_to(cr, s1[0], s1[1]);
			cairo_line_to(cr, s2[0], s2[1]);
			cairo_close_path(cr);
			cairo_clip(cr);
			cairo_transform(cr, &m);
			cairo_set_source_surface(cr, t, 0, 0);
			/* (made about as fine as it is seen up close) */
			cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_BILINEAR);
			cairo_pattern_set_extend(cairo_get_source(cr), CAIRO_EXTEND_PAD);
			cairo_paint(cr);
			cairo_restore(cr);
		}
	}
	cairo_pop_group_to_source(cr);
	cairo_set_operator(cr, op);
	cairo_paint(cr);
	cairo_restore(cr);
}

static void case_face_draw(cairo_t *cr, const struct case_view *v, const struct case_face *f,
	const struct desk_game *g, const char *note)
{
	double n[3], mid[3] = { 0, 0, 0 };
	face_normal(f, n);
	for (int k = 0; k < 4; k++) {
		for (int i = 0; i < 3; i++) {
			mid[i] += f->r[k][i] * 0.25;
		}
	}
	double eye[3] = { -mid[0], -GS_CASE_EYE - mid[1], -mid[2] };
	if (v->wall) {
		eye[0] = GS_EYE_X - mid[0];
		eye[1] = GS_EYE_Y - mid[1];
		eye[2] = GS_EYE_Z - mid[2];
	}
	v_norm(eye);
	double facing = v_dot(n, eye);
	if (facing <= 0.0) {
		return;
	}
	/* light as the picture's: a key from the upper left in front, a fill
	 * from the right, the room's dark round it. On a shelf, the room's:
	 * the lamp over the desk behind the eye, up to the left, the strip of
	 * light under the board over the row, and the dark of the bay */
	double key[3] = { -0.5, -0.8, 0.6 }, fill[3] = { 0.6, -0.6, 0.0 };
	double lit;
	if (v->wall) {
		key[0] = -0.75;
		key[1] = 0.62;
		key[2] = -0.20;
		fill[0] = 0.0;
		fill[1] = 1.0;
		fill[2] = 0.0;
		v_norm(key);
		lit = 0.24 + 0.46 * fmax(0.0, v_dot(n, key)) + 0.30 * fmax(0.0, v_dot(n, fill));
	} else {
		v_norm(key);
		v_norm(fill);
		lit = 0.30 + 0.62 * fmax(0.0, v_dot(n, key)) + 0.16 * fmax(0.0, v_dot(n, fill));
	}
	double hh[3] = { key[0] + eye[0], key[1] + eye[1], key[2] + eye[2] };
	v_norm(hh);
	double gloss = pow(fmax(0.0, v_dot(n, hh)), 40.0) * 0.55;
	double q[4][2];
	for (int k = 0; k < 4; k++) {
		case_screen(v, f->r[k], q[k]);
	}
	cairo_save(cr);
	if (f->kind == CF_PLAIN) {
		quad_path(cr, q);
		cairo_set_source_rgb(cr, fmin(1, g_plastic[0] * lit * 1.25), fmin(1, g_plastic[1] * lit * 1.25),
			fmin(1, g_plastic[2] * lit * 1.25));
		cairo_fill(cr);
	} else {
		face_tex(cr, v, f, case_tex(g, note, f->kind), CAIRO_OPERATOR_OVER);
		/* the light on it */
		quad_path(cr, q);
		cairo_set_source_rgba(cr, 0, 0, 0, fmax(0.0, 1.0 - fmin(1.0, lit * 1.08)) * 0.85);
		cairo_fill(cr);
	}
	/* the plastic's shine: a band down it, brighter where the key comes off
	 * it towards the eye */
	if (gloss > 0.01 || f->kind != CF_SPINE) {
		cairo_pattern_t *gr = cairo_pattern_create_linear(q[0][0], q[0][1], q[2][0], q[2][1]);
		double a0 = 0.05 + gloss;
		cairo_pattern_add_color_stop_rgba(gr, 0.0, 1, 1, 1, a0 * 0.6);
		cairo_pattern_add_color_stop_rgba(gr, 0.35, 1, 1, 1, a0);
		cairo_pattern_add_color_stop_rgba(gr, 0.55, 1, 1, 1, 0.0);
		cairo_pattern_add_color_stop_rgba(gr, 1.0, 1, 1, 1, 0.0);
		quad_path(cr, q);
		cairo_set_source(cr, gr);
		cairo_fill(cr);
		cairo_pattern_destroy(gr);
	}
	cairo_restore(cr);
}

static int face_far_first(const void *a, const void *b)
{
	const struct case_face *x = a, *y = b;
	return x->depth < y->depth ? 1 : x->depth > y->depth ? -1 : 0;
}

/* the case drawn whole at a pose (bbox: where on the screen it is, x0 y0 x1 y1) */
static void case_solid(cairo_t *cr, const struct case_view *v, const struct case_pose *p,
	const struct desk_game *g, const char *note, bool disc, double bbox[4])
{
	double T = GS_CASE_THICK, s = T * 0.5, W = GS_CASE_HALF_W, H = GS_CASE_TALL;
	memcpy(g_plastic, style_of(g->from)->plastic, sizeof g_plastic);
	struct case_face f[16];
	int n = 0;
	/* the tray: its inside (the disc) to the eye, its back, its edges; the
	 * side by the spine is under the spine */
	double tlo[3] = { T * 0.5, -s * 0.5, -H * 0.5 }, thi[3] = { T * 0.5 + W, s * 0.5, H * 0.5 };
	int tk[6] = { disc ? CF_TRAY : CF_TRAY_EMPTY, CF_PLAIN, -1, CF_PLAIN, CF_PLAIN, CF_PLAIN };
	n += case_box(p, tlo, thi, false, tk, f + n);
	/* the cover, shut: its outside (the game's cover) to the eye, its inside
	 * (the card) on the tray */
	double clo[3] = { T * 0.5, -s * 1.5, -H * 0.5 }, chi[3] = { T * 0.5 + W, -s * 0.5, H * 0.5 };
	int ck[6] = { CF_COVER, CF_CARD, -1, CF_PLAIN, CF_PLAIN, CF_PLAIN };
	n += case_box(p, clo, chi, true, ck, f + n);
	/* the spine: from the tray's back edge to the cover's front one */
	{
		double a0[3] = { T * 0.5, s * 0.5, H * 0.5 }, a1[3] = { T * 0.5, s * 0.5, -H * 0.5 };
		double b0[3], b1[3];
		cover_pt(p->open, T * 0.5, -s * 1.5, H * 0.5, b0);
		cover_pt(p->open, T * 0.5, -s * 1.5, -H * 0.5, b1);
		/* inside: top left the cover's edge (the front, shut), facing in
		 * when shut and to the eye when open */
		struct case_face *in = &f[n++];
		case_world(p, b0, in->r[0]);
		case_world(p, a0, in->r[1]);
		case_world(p, a1, in->r[2]);
		case_world(p, b1, in->r[3]);
		in->kind = CF_PLAIN;
		/* outside, the title: the same the other way round (seen from the
		 * left when shut: the back edge on the left) */
		struct case_face *o = &f[n++];
		memcpy(o->r[0], in->r[1], sizeof o->r[0]);
		memcpy(o->r[1], in->r[0], sizeof o->r[1]);
		memcpy(o->r[2], in->r[3], sizeof o->r[2]);
		memcpy(o->r[3], in->r[2], sizeof o->r[3]);
		o->kind = CF_SPINE;
	}
	for (int i = 0; i < n; i++) {
		double d = 0;
		for (int k = 0; k < 4; k++) {
			d += case_depth(v, f[i].r[k]) * 0.25;
		}
		f[i].depth = d;
	}
	qsort(f, (size_t)n, sizeof f[0], face_far_first);
	if (bbox) {
		bbox[0] = bbox[1] = 1e9;
		bbox[2] = bbox[3] = -1e9;
		for (int i = 0; i < n; i++) {
			for (int k = 0; k < 4; k++) {
				double q[2];
				case_screen(v, f[i].r[k], q);
				bbox[0] = fmin(bbox[0], q[0]);
				bbox[1] = fmin(bbox[1], q[1]);
				bbox[2] = fmax(bbox[2], q[0]);
				bbox[3] = fmax(bbox[3], q[1]);
			}
		}
		return;
	}
	for (int i = 0; i < n; i++) {
		case_face_draw(cr, v, &f[i], g, note);
	}
}

/* how far a turned case's middle is from straight ahead of the eye, across:
 * the further, the more the one beside it hides of it (drawn first) */
static int turned_far_first(const void *a, const void *b)
{
	double da = fabs(g_place[*(const int *)a].pose.at[2] - GS_EYE_Z);
	double db = fabs(g_place[*(const int *)b].pose.at[2] - GS_EYE_Z);
	return da < db ? 1 : da > db ? -1 : 0;
}

/* The turned cases as they were rendered where they stand (2026-12-15 -- they were solids lit by sums): first all their shadows,
 * on the room only (none over a case: the rest is cleared out of them), then
 * the cases, the far ones first -- each its picture, its cover and its spine
 * dyed into it as the spines are, its top the case's plastic, its shine.
 * False if their pictures are not there (the art from before: solids, as
 * before); those past what was rendered are left to the solids too. */
static bool turned_baked(cairo_t *cr, const struct desk_game *games, int n)
{
	int idx[DESK_GAMES_MAX], m = 0;
	for (int k = 0; k < n && k < DESK_GAMES_MAX; k++) {
		const struct place *p = place_of(k);
		if (p && p->turned && turned_at(p->row, p->turn)) {
			idx[m++] = k;
		}
	}
	if (!m) {
		return true;
	}
	if (!turned_art()) {
		return false;
	}
	const struct xf same = { 1.0, 0.0, 0.0 };
	/* the shadows, in a group as big as they are, the cases cleared out of it */
	double x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9;
	for (int i = 0; i < m; i++) {
		const struct gs_turned *t = turned_of(place_of(idx[i]));
		x0 = fmin(x0, t->x);
		y0 = fmin(y0, t->y);
		x1 = fmax(x1, t->x + t->w);
		y1 = fmax(y1, t->y + t->h);
	}
	cairo_save(cr);
	cairo_rectangle(cr, x0, y0, x1 - x0, y1 - y0);
	cairo_clip(cr);
	cairo_push_group(cr);
	for (int i = 0; i < m; i++) {
		const struct gs_turned *t = turned_of(place_of(idx[i]));
		cairo_save(cr);
		cairo_rectangle(cr, t->x, t->y, t->w, t->h);
		cairo_clip(cr);
		cairo_translate(cr, t->x, t->y);
		cairo_scale(cr, (double)t->w / t->sw, (double)t->h / t->sh);
		cairo_set_source_surface(cr, A.turned_shadow, -t->sx, -t->sy);
		cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
		cairo_pattern_set_extend(cairo_get_source(cr), CAIRO_EXTEND_PAD);
		cairo_paint(cr);
		cairo_restore(cr);
	}
	cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
	cairo_set_fill_rule(cr, CAIRO_FILL_RULE_WINDING);
	for (int i = 0; i < m; i++) {
		turned_outline(cr, &same, turned_of(place_of(idx[i])));
	}
	cairo_fill(cr);
	cairo_pop_group_to_source(cr);
	cairo_paint(cr);
	cairo_restore(cr);
	/* the cases */
	qsort(idx, (size_t)m, sizeof idx[0], turned_far_first);
	struct case_view v;
	memset(&v, 0, sizeof v);
	v.wall = true;
	v.wx = same;
	double T = GS_CASE_THICK, s = T * 0.5, W = GS_CASE_HALF_W, H = GS_CASE_TALL;
	for (int i = 0; i < m; i++) {
		const struct place *p = place_of(idx[i]);
		const struct gs_turned *t = turned_of(p);
		const struct desk_game *g = &games[idx[i]];
		cairo_save(cr);
		turned_outline(cr, &same, t);
		cairo_set_fill_rule(cr, CAIRO_FILL_RULE_WINDING);
		cairo_clip(cr);
		cairo_set_source_surface(cr, A.turned, t->cx - t->ax, t->cy - t->ay);
		cairo_paint(cr);
		/* its cover and its spine, as case_solid has them shut */
		struct case_face cover, spine;
		double clo[3] = { T * 0.5, -s * 1.5, -H * 0.5 }, chi[3] = { T * 0.5 + W, -s * 0.5, H * 0.5 };
		static const int CK[6] = { CF_COVER, -1, -1, -1, -1, -1 };
		case_box(&p->pose, clo, chi, true, CK, &cover);
		double a0[3] = { T * 0.5, s * 0.5, H * 0.5 }, a1[3] = { T * 0.5, s * 0.5, -H * 0.5 }, b0[3], b1[3];
		cover_pt(p->pose.open, T * 0.5, -s * 1.5, H * 0.5, b0);
		cover_pt(p->pose.open, T * 0.5, -s * 1.5, -H * 0.5, b1);
		case_world(&p->pose, a0, spine.r[0]);
		case_world(&p->pose, b0, spine.r[1]);
		case_world(&p->pose, b1, spine.r[2]);
		case_world(&p->pose, a1, spine.r[3]);
		spine.kind = CF_SPINE;
		face_tex(cr, &v, &cover, case_tex(g, NULL, CF_COVER), CAIRO_OPERATOR_MULTIPLY);
		face_tex(cr, &v, &spine, case_tex(g, NULL, CF_SPINE), CAIRO_OPERATOR_MULTIPLY);
		/* its top: the case's plastic */
		const struct from_style *st = style_of(g->from);
		cairo_save(cr);
		quad_path(cr, t->top);
		cairo_clip(cr);
		cairo_set_operator(cr, CAIRO_OPERATOR_MULTIPLY);
		cairo_set_source_rgb(cr, st->plastic[0], st->plastic[1], st->plastic[2]);
		cairo_paint(cr);
		cairo_restore(cr);
		/* the shine of its plastic, over the dye */
		if (A.turned_gloss) {
			cairo_set_operator(cr, CAIRO_OPERATOR_ADD);
			cairo_set_source_surface(cr, A.turned_gloss, t->cx - t->ax, t->cy - t->ay);
			cairo_paint(cr);
		}
		cairo_restore(cr);
	}
	return true;
}

/* Where the case is at t (0 in its place, 1 open where the picture has it):
 * drawn out towards the eye spine first (to 0.30), turned round to its
 * cover and brought up in front of the eye (0.18 .. 0.62), opened (0.52 ..
 * 0.90), each easing in and out and running into the next; still from
 * there, while the picture of it open comes up over it. */
static void case_pose_at(int w, int h, int slot, double t, const struct case_view *v, struct case_pose *p)
{
	double T = GS_CASE_THICK, s = T * 0.5, W = GS_CASE_HALF_W, H = GS_CASE_TALL;
	double tip1 = GS_CASE_TIP_DEG * M_PI / 180.0;
	/* in its place: the spine's middle on the place's, as tall as it is;
	 * or, turned on the shelf, its middle on the middle of where it stands */
	double sx = w * 0.30, sy = h * 0.65, sh = h * 0.15, yaw0 = M_PI * 0.5;
	double anchor[3] = { T * 0.5, -s * 0.5, 0.0 };
	const struct place *pl = place_of(slot);
	if (pl) {
		struct xf x;
		view_xf(w, h, &x);
		if (pl->turned) {
			double bx[4];
			turned_box(&x, &pl->pose, bx);
			sx = (bx[0] + bx[2]) * 0.5;
			sy = (bx[1] + bx[3]) * 0.5;
			/* (where the hand had it: out of its place a little) */
			sh = (bx[3] - bx[1]) * 1.06;
			sy -= sh * 0.03;
			yaw0 = pl->pose.yaw;
			anchor[0] = T * 0.5 + W * 0.5;
		} else {
			double q[4][2];
			slot_screen(&x, pl->slot, q);
			sx = (q[0][0] + q[1][0] + q[2][0] + q[3][0]) * 0.25;
			sy = (q[0][1] + q[1][1] + q[2][1] + q[3][1]) * 0.25;
			sh = fabs(q[3][1] - q[0][1]);
			/* where the hand had it: out of its place a little (desk_gs_draw_hover) */
			sy -= sh * 0.06;
			sh *= 1.12;
		}
	}
	double ppx = (sx - v->xf.ox) / v->xf.s, ppy = (sy - v->xf.oy) / v->xf.s;
	double d0 = H * v->f / fmax(4.0, sh / v->xf.s);
	/* the anchor (the spine's middle, or the case's) in the case's frame,
	 * and where it goes turned as it stood (yaw pi/2: spine to the eye) */
	double at0[3] = { (ppx - v->cx) / v->f * d0, d0 - GS_CASE_EYE, -(ppy - v->cy) / v->f * d0 };
	at0[0] -= anchor[0] * cos(yaw0) - anchor[1] * sin(yaw0);
	at0[1] -= anchor[0] * sin(yaw0) + anchor[1] * cos(yaw0);
	/* drawn out: nearer, and lifted off the shelf */
	double a = smooth(0.0, 0.30, t), b = smooth(0.18, 0.62, t), c = smooth(0.52, 0.90, t);
	double d1 = d0 * 0.78;
	double at1[3] = { at0[0] * (d1 + 0.0) / d0, at0[1] - (d0 - d1), at0[2] * d1 / d0 + H * 0.05 };
	/* in front of the eye, shut: its own middle (the shut case's) where the
	 * open one's will be */
	double at2[3] = { -(T * 0.5 + W * 0.5), 0.0, 0.0 };
	double at3[3] = { 0.0, 0.0, 0.0 };
	for (int i = 0; i < 3; i++) {
		double x = at0[i] + (at1[i] - at0[i]) * a;
		x += (at2[i] - at1[i]) * b;
		x += (at3[i] - at2[i]) * c;
		p->at[i] = x;
	}
	p->yaw = yaw0 * (1.0 - b);
	p->tip = tip1 * b;
	p->open = c;
	p->wall = false;
}

void desk_gs_draw_case(cairo_t *cr, int w, int h, const struct desk_game *g, int slot, double t,
	double disc, bool disc_hot, const char *note, int note_caret, double low, const char *shelf_text,
	int shelf_caret)
{
	if (!desk_gs_ready() || !g) {
		return;
	}
	struct case_xf c;
	case_xf_at(w, h, slot, 1.0, &c);
	/* the room goes back behind it (and comes forward again while it is
	 * lowered: the eye on the console) */
	cairo_set_source_rgba(cr, 0.02, 0.015, 0.01, 0.55 * smooth(0.0, 0.7, t) * (1.0 - low));
	cairo_paint(cr);
	if (low >= 0.999) {
		return;
	}
	/* lowered: down out of the bottom of the screen, as a hand holding it
	 * would let it go down */
	cairo_save(cr);
	if (low > 0.0) {
		cairo_translate(cr, -w * 0.06 * low, h * 1.05 * low);
	}
	/* while it moves: its place empty, the case itself taken out, turned
	 * and opened; the picture of it open comes up over the last of it */
	double a = smooth(0.90, 1.0, t);
	if (low <= 0.0 && t > 0.0) {
		/* its place empty (lowered, the eye is elsewhere:
		 * desk_gs_draw_fly_view empties it), dimmed with the room */
		cairo_save(cr);
		cairo_identity_matrix(cr);
		cairo_push_group(cr);
		hole_paint(cr, w, h, slot);
		cairo_set_source_rgba(cr, 0.02, 0.015, 0.01, 0.55 * smooth(0.0, 0.7, t));
		cairo_set_operator(cr, CAIRO_OPERATOR_ATOP);
		cairo_paint(cr);
		cairo_pop_group_to_source(cr);
		cairo_paint(cr);
		cairo_restore(cr);
	}
	if (t < 0.9999) {
		struct case_view v;
		case_view_init(w, h, &v);
		struct case_pose p;
		case_pose_at(w, h, slot, fmax(0.0, t), &v, &p);
		/* the faces it will show, made one a frame while it is still small
		 * and cheap to draw, rather than all at once as each comes round */
		if (t < 0.45) {
			static const enum case_face_kind ORDER[4] = { CF_SPINE, CF_COVER, CF_CARD, CF_TRAY };
			for (int i = 0; i < 4; i++) {
				if (!case_tex_made(g, note, ORDER[i])) {
					case_tex(g, note, ORDER[i]);
					break;
				}
			}
		}
		if (a <= 0.0) {
			case_solid(cr, &v, &p, g, note, disc > 0.5, NULL);
			cairo_restore(cr);
			return;
		}
		/* (fading: a group, no bigger than the case) */
		double bb[4];
		case_solid(cr, &v, &p, g, note, disc > 0.5, bb);
		cairo_save(cr);
		cairo_rectangle(cr, floor(bb[0]) - 2, floor(bb[1]) - 2, ceil(bb[2] - bb[0]) + 4, ceil(bb[3] - bb[1]) + 4);
		cairo_clip(cr);
		cairo_push_group(cr);
		case_solid(cr, &v, &p, g, note, disc > 0.5, NULL);
		cairo_pop_group_to_source(cr);
		cairo_paint_with_alpha(cr, 1.0 - a);
		cairo_restore(cr);
	}
	cairo_save(cr);
	/* (a group to fade it in by, only while it fades, and no bigger than
	 * the picture) */
	bool fading = a < 0.999;
	if (fading) {
		cairo_rectangle(cr, floor(c.ox), floor(c.oy), ceil(GS_CASE_W * c.s) + 2, ceil(GS_CASE_H * c.s) + 2);
		cairo_clip(cr);
		cairo_push_group(cr);
	}
	/* the card (made again only when what is on it changes: the game, the
	 * note, where the caret is, the minute its dates are told from), and
	 * the case put together with it (open_sheet) */
	static cairo_surface_t *card;
	static uint64_t card_key;
	const char *nt = note ? note : g->note;
	long minute = (long)(time(NULL) / 60);
	uint64_t key = fnv(14695981039346656037ull, g->name, strlen(g->name) + 1);
	key = fnv(key, nt, strlen(nt) + 1);
	key = fnv(key, &note_caret, sizeof note_caret);
	key = fnv(key, &minute, sizeof minute);
	key = fnv(key, &g->played, sizeof g->played);
	key = fnv(key, g->shelf, strlen(g->shelf) + 1);
	key = fnv(key, &g->added, sizeof g->added);
	key = fnv(key, &shelf_caret, sizeof shelf_caret);
	if (shelf_text) {
		key = fnv(key, shelf_text, strlen(shelf_text) + 1);
	}
	if (!card || key != card_key) {
		if (!card) {
			card = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 500, 712);
		}
		card_fill(card, g, note, note_caret, shelf_text, shelf_caret);
		card_key = key;
	}
	cairo_save(cr);
	cairo_translate(cr, c.ox, c.oy);
	cairo_scale(cr, c.s, c.s);
	cairo_set_source_surface(cr, open_sheet(g, card, key), 0, 0);
	/* (it is shown at most a little smaller than it was made: no need of
	 * the dearer filter, which cost most of a frame) */
	cairo_pattern_set_filter(cairo_get_source(cr), c.s > 0.6 ? CAIRO_FILTER_BILINEAR : CAIRO_FILTER_GOOD);
	cairo_paint(cr);
	/* the disc on its hub (taken: the empty tray of the picture shows) */
	cairo_surface_t *ds = disc > 0.001 ? disc_sheet(g) : NULL;
	if (ds) {
		cairo_set_source_surface(cr, ds, GS_DISC_BOX[0], GS_DISC_BOX[1]);
		cairo_pattern_set_filter(cairo_get_source(cr), c.s > 0.6 ? CAIRO_FILTER_BILINEAR : CAIRO_FILTER_GOOD);
		cairo_paint_with_alpha(cr, disc);
	} else if (disc > 0.001) {
		/* (the art from before: a silver disc, its label on it) */
		cairo_matrix_t dm;
		disc_unit(&dm, 0.0, 0.0);
		cairo_transform(cr, &dm);
		cairo_push_group(cr);
		disc_plain(cr, g);
		cairo_pop_group_to_source(cr);
		cairo_paint_with_alpha(cr, disc);
	}
	cairo_restore(cr);
	if (disc > 0.001 && disc_hot) {
		cairo_matrix_t dm;
		disc_frame(&c, &dm);
		cairo_save(cr);
		cairo_transform(cr, &dm);
		cairo_arc(cr, 0, 0, 1.03, 0, 2 * M_PI);
		cairo_restore(cr);
		cairo_set_source_rgba(cr, 1, 0.95, 0.8, 0.55);
		cairo_set_line_width(cr, fmax(2.0, c.s * 3.0));
		cairo_stroke(cr);
	}
	if (fading) {
		cairo_pop_group_to_source(cr);
		cairo_paint_with_alpha(cr, a);
	}
	cairo_restore(cr);
	cairo_restore(cr);
}

static bool case_hit(int w, int h, const double p[2], double px, double py, double r)
{
	struct case_xf c;
	case_xf_at(w, h, -1, 1.0, &c);
	double o[2];
	case_pt(&c, p, o);
	return hypot(px - o[0], py - o[1]) <= r * c.s;
}

bool desk_gs_disc_at(int w, int h, double px, double py)
{
	double rr = hypot(GS_DISC[2][0] - GS_DISC[0][0], GS_DISC[2][1] - GS_DISC[0][1]);
	return case_hit(w, h, GS_DISC[0], px, py, rr);
}

/* a point of the card (its own 500 x 712) on the screen */
static void card_pt(int w, int h, double cx, double cy, double o[2])
{
	double q[4][2];
	card_quad(w, h, q);
	double u = cx / 500.0, v = cy / 712.0;
	o[0] = q[0][0] + (q[1][0] - q[0][0]) * u + (q[3][0] - q[0][0]) * v;
	o[1] = q[0][1] + (q[1][1] - q[0][1]) * u + (q[3][1] - q[0][1]) * v;
}

int desk_gs_shelf_at(int w, int h, bool added, double px, double py)
{
	double a[2], b[2];
	card_pt(w, h, 190, CARD_ROW0 + CARD_ROW * 3 - 4, a);
	card_pt(w, h, 480, CARD_ROW0 + CARD_ROW * 3 + 40, b);
	if (px >= a[0] && px <= b[0] && py >= a[1] && py <= b[1]) {
		return 1;
	}
	if (added) {
		card_pt(w, h, 300, 712 - 44, a);
		card_pt(w, h, 490, 712 - 4, b);
		if (px >= a[0] && px <= b[0] && py >= a[1] && py <= b[1]) {
			return 2;
		}
	}
	return 0;
}

bool desk_gs_note_at(int w, int h, double px, double py)
{
	double q[4][2];
	card_quad(w, h, q);
	/* the card's lower part */
	double y0 = q[0][1] + (q[3][1] - q[0][1]) * (NOTE_Y0 - 0.06), y1 = q[0][1] + (q[3][1] - q[0][1]) * NOTE_Y1;
	return px >= fmin(q[0][0], q[3][0]) && px <= fmax(q[1][0], q[2][0]) && py >= y0 && py <= y1;
}

bool desk_gs_case_at(int w, int h, double px, double py)
{
	struct case_xf c;
	case_xf_at(w, h, -1, 1.0, &c);
	/* the case's outline: the card's top and bottom, out to the disc's side */
	double q[4][2];
	card_quad(w, h, q);
	double rx = GS_DISC[2][0] * c.s + c.ox + (GS_DISC[2][0] - GS_DISC[0][0]) * c.s * 0.25;
	return px >= fmin(q[0][0], q[3][0]) - 20 * c.s && px <= rx && py >= q[0][1] - 20 * c.s
		&& py <= q[3][1] + 20 * c.s;
}

/* ---- the disc into the console ----
 *
 * t in seconds from
 * the click on the disc:
 * 0.00 .. 0.45 the disc taken up off its hub, out of the case
 * 0.30 .. 1.30 the eye goes up to the console (the case lowered out of
 * sight, the disc held over the slot, tipped towards flat)
 * 1.30 .. 1.95 the disc laid flat on the slot and pushed in; the light
 * goes green, the game is started (DESK_GS_FLY_IN_S)
 * 2.05 .. 2.85 the eye back where it was, the case up again, empty
 * then (wm.c) the case shut and put back on its shelf
 * Going up is the wall's picture made bigger about the slot -- the same as
 * the eye going along the line to it, for what is as far out as the slot --
 * and, near enough, the console's own picture up close (art/gamespace
 * near_eye), which is that line's end. */

static double ease_in_out(double e0, double e1, double t)
{
	return smooth(e0, e1, t);
}

/* how far up to the console the eye is at t: 0 .. 1 */
static double fly_near(double t)
{
	return ease_in_out(0.30, 1.30, t) * (1.0 - ease_in_out(2.05, 2.85, t));
}

double desk_gs_fly_low(double t)
{
	return ease_in_out(0.35, 0.95, t) * (1.0 - ease_in_out(2.30, 2.85, t));
}

/* The part of the wall's picture a screen w x h shows with the eye z of
 * the way up to the console: the slot drawn from where it is in the wall to
 * the middle, the part shown shrinking evenly in scale towards the part the
 * near picture shows in the middle of itself. */
static void fly_crop(int w, int h, double z, double c[4])
{
	bool was = g_crop_on;
	g_crop_on = false;
	double c0[4];
	view_crop(w, h, c0);
	g_crop_on = was;
	double a = (double)w / (h > 0 ? h : 1);
	double w1 = GS_NEAR_W / 1.4 / GS_NEAR_ZS[g_look];
	if (w1 / a * GS_NEAR_ZS[g_look] > GS_NEAR_H / 1.05) {
		w1 = GS_NEAR_H / 1.05 / GS_NEAR_ZS[g_look] * a;
	}
	double cw = exp(log(c0[2]) * (1.0 - z) + log(w1) * z), ch = cw / a;
	double f0x = (GS_NEAR_SB[g_look][0] - c0[0]) / c0[2], f0y = (GS_NEAR_SB[g_look][1] - c0[1]) / c0[3];
	double fx = f0x + (0.5 - f0x) * z, fy = f0y + (0.5 - f0y) * z;
	c[0] = GS_NEAR_SB[g_look][0] - fx * cw;
	c[1] = GS_NEAR_SB[g_look][1] - fy * ch;
	c[2] = cw;
	c[3] = ch;
}

/* the near picture's pixels to the screen's, for the wall's part c on it */
static void near_xf(int w, const double c[4], struct xf *x)
{
	double nx = (c[0] - GS_NEAR_SB[g_look][0]) * GS_NEAR_ZS[g_look] + GS_NEAR_S[g_look][0];
	double ny = (c[1] - GS_NEAR_SB[g_look][1]) * GS_NEAR_ZS[g_look] + GS_NEAR_S[g_look][1];
	x->s = w / (c[2] * GS_NEAR_ZS[g_look]);
	x->ox = -nx * x->s;
	x->oy = -ny * x->s;
}

void desk_gs_draw_fly_view(cairo_t *cr, int w, int h, const struct desk_game *games, int n, int tv,
	const struct desk_game *g, int slot, double t)
{
	tv = look_of(tv);
	g_look = tv;
	if (!desk_gs_ready()) {
		return;
	}
	double z = fly_near(t);
	double c[4];
	fly_crop(w, h, z, c);
	int lit = t >= DESK_GS_FLY_IN_S;
	double on = clamp01((t - DESK_GS_FLY_IN_S) / 0.6);
	/* the wall, made bigger */
	g_crop_on = true;
	memcpy(g_crop, c, sizeof g_crop);
	desk_gs_draw_wall(cr, w, h, games, n, tv);
	desk_gs_draw_clock(cr, w, h, time(NULL));
	desk_gs_draw_light(cr, w, h, lit);
	desk_gs_draw_screen(cr, w, h, tv, g, on, false);
	if (slot >= 0) {
		/* its case is out of it (the crop is the one going up: hole_paint
		 * reads it) */
		hole_paint(cr, w, h, slot);
	}
	g_crop_on = false;
	if (!A.near) {
		return;
	}
	/* the console's own picture over it, once the part shown is well
	 * inside it */
	struct xf x;
	near_xf(w, c, &x);
	double nx = -x.ox / x.s, ny = -x.oy / x.s, nw = w / x.s, nh = h / x.s;
	double margin = fmin(fmin(nx, ny), fmin(GS_NEAR_W - (nx + nw), GS_NEAR_H - (ny + nh)));
	double an = clamp01(margin / (GS_NEAR_W * 0.08));
	if (an <= 0.0) {
		return;
	}
	cairo_save(cr);
	cairo_push_group(cr);
	cairo_save(cr);
	cairo_translate(cr, x.ox, x.oy);
	cairo_scale(cr, x.s, x.s);
	cairo_set_source_surface(cr, A.near, 0, 0);
	cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_BILINEAR);
	cairo_paint(cr);
	cairo_restore(cr);
	/* what changes, where it is up close */
	double cc[3][2], q[4][2];
	for (int i = 0; i < 3; i++) {
		at(&x, GS_NEAR_CLOCK[g_look][i], &cc[i][0], &cc[i][1]);
	}
	clock_paint(cr, cc[0], cc[1], cc[2], time(NULL));
	/* (the light made bigger with the wall: the screen's pixels to a pixel
	 * of the wall's picture, as there) */
	{
		double l[2], r[2];
		at(&x, GS_NEAR_SLOT_L[g_look], &l[0], &l[1]);
		at(&x, GS_NEAR_SLOT_R[g_look], &r[0], &r[1]);
		light_paint(cr, l, r, x.s * GS_NEAR_ZS[g_look], lit);
	}
	for (int i = 0; i < 4; i++) {
		at(&x, GS_NEAR_TV_QUAD[tv][i], &q[i][0], &q[i][1]);
	}
	screen_paint(cr, q, g, on, false);
	cairo_pop_group_to_source(cr);
	cairo_paint_with_alpha(cr, an);
	cairo_restore(cr);
}

/* the slot on the screen at t: its ends, as the eye is then */
static void fly_slot(int w, int h, double t, double l[2], double r[2])
{
	double c[4];
	fly_crop(w, h, fly_near(t), c);
	double s = w / c[2];
	l[0] = (GS_SLOT_L[g_look][0] - c[0]) * s;
	l[1] = (GS_SLOT_L[g_look][1] - c[1]) * s;
	r[0] = (GS_SLOT_R[g_look][0] - c[0]) * s;
	r[1] = (GS_SLOT_R[g_look][1] - c[1]) * s;
}

void desk_gs_draw_flight(cairo_t *cr, int w, int h, const struct desk_game *g, double t)
{
	if (!desk_gs_ready() || !g || t >= DESK_GS_FLY_IN_S) {
		return;
	}
	/* where it lay in the open case (the case going down with it, later) */
	struct case_xf c;
	case_xf_at(w, h, -1, 1.0, &c);
	double c0[2], tp[2], rt[2];
	case_pt(&c, GS_DISC[0], c0);
	case_pt(&c, GS_DISC[1], tp);
	case_pt(&c, GS_DISC[2], rt);
	double r0 = hypot(rt[0] - c0[0], rt[1] - c0[1]);
	/* taken up: towards the eye, up off the hub */
	double up = ease_in_out(0.0, 0.45, t);
	double cl[2] = { c0[0] + (w * 0.5 - c0[0]) * 0.25 * up, c0[1] - h * 0.10 * up };
	double rl = r0 * (1.0 + 0.10 * up);
	/* the slot as it is now, and the disc's size there */
	double sl[2], sr[2];
	fly_slot(w, h, t, sl, sr);
	double sm[2] = { (sl[0] + sr[0]) * 0.5, (sl[1] + sr[1]) * 0.5 };
	double slen = fmax(1.0, hypot(sr[0] - sl[0], sr[1] - sl[1]));
	double rs = slen * GS_DISC_R / GS_SLOT_LEN;
	/* along the slot, and across it towards the eye (what goes in recedes
	 * towards the middle of the picture: the eye's side is away from it) */
	double ax[2] = { (sr[0] - sl[0]) / slen, (sr[1] - sl[1]) / slen };
	double u[2] = { -ax[1], ax[0] };
	if ((sm[0] - w * 0.5) * u[0] + (sm[1] - h * 0.5) * u[1] < 0.0) {
		u[0] = -u[0];
		u[1] = -u[1];
	}
	/* held in front of it, nearer the eye than it: a little out from the
	 * slot on the eye's side, and bigger */
	double go = ease_in_out(0.30, 1.30, t);
	double hold[2] = { sm[0] + u[0] * rs * 0.30, sm[1] + u[1] * rs * 0.30 };
	double px = cl[0] + (hold[0] - cl[0]) * go, py = cl[1] + (hold[1] - cl[1]) * go;
	double r = rl + (rs * 1.25 - rl) * go;
	/* how much of its round shows across: face on, turned edge to the slot
	 * as it is carried, lined up with it (as the eye sees it) to go in */
	double sq = 1.0 - 0.08 * up;
	sq += (0.50 - sq) * go;
	double lay = ease_in_out(1.30, 1.60, t), push = ease_in_out(1.60, 1.95, t);
	double flat = GS_SLOT_ELEV[g_look];
	sq += (flat - sq) * lay;
	/* lined up on the slot (its far edge in it), then pushed in */
	double on[2] = { sm[0] + u[0] * rs * flat, sm[1] + u[1] * rs * flat };
	px += (on[0] - px) * lay;
	py += (on[1] - py) * lay;
	r += (rs - r) * lay;
	px -= u[0] * 2.0 * rs * flat * push;
	py -= u[1] * 2.0 * rs * flat * push;
	r *= 1.0 - 0.10 * push;
	/* its round turned: across first face on, along the slot as it lines up */
	double ang = atan2(ax[1], ax[0]) * go + 0.0 * (1.0 - go);
	double spin = 5.0 * up * (1.0 - lay) + 2.0 * go;
	cairo_save(cr);
	if (push > 0.0) {
		/* the part past the slot's line is in the console: only the eye's
		 * side of the line shows */
		double big = (double)(w + h) * 2.0;
		cairo_move_to(cr, sm[0] - ax[0] * big, sm[1] - ax[1] * big);
		cairo_line_to(cr, sm[0] + ax[0] * big, sm[1] + ax[1] * big);
		cairo_line_to(cr, sm[0] + ax[0] * big + u[0] * big, sm[1] + ax[1] * big + u[1] * big);
		cairo_line_to(cr, sm[0] - ax[0] * big + u[0] * big, sm[1] - ax[1] * big + u[1] * big);
		cairo_close_path(cr);
		cairo_clip(cr);
	}
	cairo_translate(cr, px, py);
	cairo_rotate(cr, ang);
	cairo_scale(cr, r, r * sq);
	/* its shadow while it is held up */
	double held = up * (1.0 - lay);
	if (held > 0.01) {
		cairo_save(cr);
		cairo_translate(cr, 0.08, 0.10 / fmax(sq, 0.1));
		cairo_arc(cr, 0, 0, 1.0, 0, 2 * M_PI);
		cairo_set_source_rgba(cr, 0, 0, 0, 0.25 * held);
		cairo_fill(cr);
		cairo_restore(cr);
	}
	cairo_rotate(cr, spin);
	cairo_surface_t *ds = disc_sheet(g);
	if (ds) {
		/* the disc as it lay in the case, printed (2026-12-15): its picture
		 * with its middle on the unit circle's, its shadow on the tray left
		 * behind; clear at its middle and rim, what it passes shows through */
		cairo_arc(cr, 0, 0, 1.0, 0, 2 * M_PI);
		cairo_clip(cr);
		double rx = hypot(GS_DISC[2][0] - GS_DISC[0][0], GS_DISC[2][1] - GS_DISC[0][1]);
		double ry = hypot(GS_DISC[1][0] - GS_DISC[0][0], GS_DISC[1][1] - GS_DISC[0][1]);
		cairo_scale(cr, 1.0 / rx, 1.0 / ry);
		cairo_translate(cr, -(GS_DISC[0][0] - GS_DISC_BOX[0]), -(GS_DISC[0][1] - GS_DISC_BOX[1]));
		cairo_set_source_surface(cr, ds, 0, 0);
		cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
		cairo_paint(cr);
	} else {
		disc_plain(cr, g);
	}
	cairo_restore(cr);
}

/* ---- into the TV ---- */

/* the wall's frame at t: from the wall as it is seen to its screen filling
 * the screen */
static void into_xf(int w, int h, int tv, double t, struct xf *x)
{
	view_xf(w, h, x);
	tv = look_of(tv);
	g_look = tv;
	const double (*q)[2] = GS_TV_QUAD[tv];
	double cx = (q[0][0] + q[1][0] + q[2][0] + q[3][0]) * 0.25;
	double cy = (q[0][1] + q[1][1] + q[2][1] + q[3][1]) * 0.25;
	double qw = fmax(fabs(q[1][0] - q[0][0]), fabs(q[2][0] - q[3][0]));
	double qh = fmax(fabs(q[3][1] - q[0][1]), fabs(q[2][1] - q[1][1]));
	/* covered: the screen's glass a little past the edges */
	double s1 = fmax(w / qw, h / qh) * 1.03;
	double e = t * t * (3.0 - 2.0 * t);
	/* the scale goes as a camera moving in: evenly in its log */
	double s = exp(log(x->s) + (log(s1) - log(x->s)) * e);
	/* and the point looked at goes from the middle of the frame to the
	 * screen's middle */
	double vx0 = (w * 0.5 - x->ox) / x->s, vy0 = (h * 0.5 - x->oy) / x->s;
	double vx = vx0 + (cx - vx0) * e, vy = vy0 + (cy - vy0) * e;
	x->s = s;
	x->ox = w * 0.5 - vx * s;
	x->oy = h * 0.5 - vy * s;
}

void desk_gs_screen_quad(int w, int h, int tv, double t, double q[4][2])
{
	struct xf x;
	into_xf(w, h, tv, t, &x);
	tv = look_of(tv);
	g_look = tv;
	for (int i = 0; i < 4; i++) {
		at(&x, GS_TV_QUAD[tv][i], &q[i][0], &q[i][1]);
	}
}

void desk_gs_draw_into(cairo_t *cr, int w, int h, int tv, const struct desk_game *g, cairo_surface_t *wall,
	double t)
{
	(void)wall;
	if (!g_sheet) {
		return;
	}
	struct xf x;
	into_xf(w, h, tv, t, &x);
	cairo_save(cr);
	cairo_translate(cr, x.ox, x.oy);
	cairo_scale(cr, x.s, x.s);
	cairo_set_source_surface(cr, g_sheet, 0, 0);
	cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
	cairo_paint(cr);
	cairo_restore(cr);
	double q[4][2];
	desk_gs_screen_quad(w, h, tv, t, q);
	if (g && g_snap) {
		/* the game put aside: brighter as the eye goes in, its logo going */
		aside_on(cr, q, g, 1.0 - smooth(0.0, 1.0, t));
	} else if (g) {
		card_on(cr, q, g, 1.0);
	}
	if (g && A.base) {
		/* the room in the glass (glass_paint), going as the eye goes
		 * through it */
		double a = 1.0 - smooth(0.0, 0.6, t);
		if (a > 0.001) {
			cairo_save(cr);
			quad_path(cr, q);
			cairo_clip(cr);
			cairo_translate(cr, x.ox, x.oy);
			cairo_scale(cr, x.s, x.s);
			cairo_set_source_surface(cr, A.base, 0, 0);
			cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_BILINEAR);
			cairo_set_operator(cr, CAIRO_OPERATOR_ADD);
			cairo_paint_with_alpha(cr, a);
			cairo_restore(cr);
		}
	}
}

/* ---- the turn ---- */

struct pic {
	const unsigned char *px;
	int w, h, stride;
};

static struct pic pic_of_surface(cairo_surface_t *s)
{
	struct pic p = { 0 };
	if (!s) {
		return p;
	}
	cairo_surface_flush(s);
	p.px = cairo_image_surface_get_data(s);
	p.w = cairo_image_surface_get_width(s);
	p.h = cairo_image_surface_get_height(s);
	p.stride = cairo_image_surface_get_stride(s);
	return p;
}

/* bilinear, in 0..255 a channel */
static void sample(const struct pic *p, double x, double y, double out[3])
{
	x -= 0.5;
	y -= 0.5;
	int x0 = (int)floor(x), y0 = (int)floor(y);
	double fx = x - x0, fy = y - y0;
	double acc[3] = { 0, 0, 0 };
	for (int j = 0; j < 2; j++) {
		int yy = y0 + j < 0 ? 0 : y0 + j >= p->h ? p->h - 1 : y0 + j;
		const uint32_t *row = (const uint32_t *)(p->px + (size_t)yy * p->stride);
		for (int i = 0; i < 2; i++) {
			int xx = x0 + i < 0 ? 0 : x0 + i >= p->w ? p->w - 1 : x0 + i;
			double wgt = (i ? fx : 1 - fx) * (j ? fy : 1 - fy);
			uint32_t v = row[xx];
			acc[0] += ((v >> 16) & 255) * wgt;
			acc[1] += ((v >> 8) & 255) * wgt;
			acc[2] += (v & 255) * wgt;
		}
	}
	out[0] = acc[0];
	out[1] = acc[1];
	out[2] = acc[2];
}

/* a direction seen through a camera: where in its frame (0..1), and how far
 * in from its edges (for a soft seam) */
static bool through(const struct desk_gs_cam *c, const double d[3], double *u, double *v, double *edge)
{
	double dw = v_dot(d, c->ww);
	if (dw <= 1e-4) {
		return false;
	}
	*u = 0.5 + (v_dot(d, c->uu) / dw - c->off_x) / c->fov_x;
	*v = 0.5 - (v_dot(d, c->vv) / dw - c->off_y) / c->fov_y;
	if (*u < 0 || *u > 1 || *v < 0 || *v > 1) {
		return false;
	}
	double m = fmin(fmin(*u, 1 - *u), fmin(*v, 1 - *v));
	*edge = smooth(0.0, 0.03, m);
	return true;
}

/* the mean colour of a picture's strip (x0..x1, y0..y1 of 1) */
static void strip_mean(const struct pic *p, double x0, double x1, double y0, double y1, double out[3])
{
	double acc[3] = { 0, 0, 0 };
	int n = 0;
	for (int y = (int)(y0 * p->h); y < (int)(y1 * p->h); y += 3) {
		const uint32_t *row = (const uint32_t *)(p->px + (size_t)y * p->stride);
		for (int x = (int)(x0 * p->w); x < (int)(x1 * p->w); x += 3) {
			uint32_t v = row[x];
			acc[0] += (v >> 16) & 255;
			acc[1] += (v >> 8) & 255;
			acc[2] += v & 255;
			n++;
		}
	}
	for (int i = 0; i < 3; i++) {
		out[i] = n ? acc[i] / n : 40.0;
	}
}

/* What the pictures are taken to stand on while the eye is between the two
 * places it saw them from: each a flat picture, the wall's things a little
 * in front of the wall (the bookcase's front is 11 out, the TV's glass 5),
 * the bookcase's against the back wall. Exact at either end, where the eye
 * is the one the picture was seen through; between, the depth inside each
 * is flattened, which the blur of the move carries. */
#define GS_WALL_PLANE (GS_WALL_X - 6.5)
#define GS_SHELF_PLANE 6.0

double desk_gs_turn_curve(double s, double bounce)
{
	if (s <= 0.0) {
		return 0.0;
	}
	if (s >= DESK_GS_TURN_S) {
		return 1.0;
	}
	/* a mark that sets off slowly and gathers speed (as t^1.7) until it
	 * is there at 0.85 s, and the eye on a spring after it (a swing of
	 * 0.8 s): it lags, then runs a little past and comes back. With the
	 * camera bounce off, damped just enough not to pass it. */
	const double TR = 0.85, P = 1.7, WN = 2.0 * M_PI / 0.80, DT = 1.0 / 1000.0;
	double z = bounce <= 0.0 ? 1.0 : 0.60 + (1.0 - fmin(bounce, 1.0)) * 0.40;
	double x = 0.0, v = 0.0;
	int n = (int)(s / DT);
	for (int i = 0; i < n; i++) {
		double t = i * DT;
		double r = t < TR ? pow(t / TR, P) : 1.0;
		v += (WN * WN * (r - x) - 2.0 * z * WN * v) * DT;
		x += v * DT;
	}
	/* what is left of the spring by the end (well under a percent), run
	 * out over its last tenth of a second rather than dropped */
	return x + (1.0 - x) * smooth(DESK_GS_TURN_S - 0.15, DESK_GS_TURN_S, s);
}

void desk_gs_turn(cairo_surface_t *dst, double turn, double walk, const struct desk_gs_cam *shelf,
	cairo_surface_t *shelf_pic, cairo_surface_t *wall)
{
	int W = cairo_image_surface_get_width(dst), H = cairo_image_surface_get_height(dst);
	cairo_surface_flush(dst);
	unsigned char *out = cairo_image_surface_get_data(dst);
	int ostride = cairo_image_surface_get_stride(dst);
	struct pic sp = pic_of_surface(shelf_pic), wp = pic_of_surface(wall);
	struct desk_gs_cam end, pic;
	desk_gs_wall_cam(W, H, shelf, &end);
	/* (the wall's picture is wider than the end: desk_gs_draw_turn_wall) */
	g_wide = GS_TURN_WIDE;
	desk_gs_wall_cam(W, H, shelf, &pic);
	g_wide = 1.0;
	/* where the eye is turned: round and up from the bookcase's to the
	 * wall's; and where it is: on the way from the bookcase's eye to the
	 * wall's, the frame widening between them */
	double yaw1, pitch1;
	wall_angles(&yaw1, &pitch1);
	double pitch0 = acos(fmax(-1.0, fmin(1.0, -shelf->ww[1])));
	struct desk_gs_cam c = *shelf;
	double yaw = yaw1 * turn, pitch = pitch0 + (pitch1 - pitch0) * turn;
	cam_turned(yaw, pitch, c.ww, c.uu, c.vv);
	for (int k = 0; k < 3; k++) {
		c.eye[k] = shelf->eye[k] + (end.eye[k] - shelf->eye[k]) * walk;
	}
	c.fov_x = shelf->fov_x + (end.fov_x - shelf->fov_x) * walk;
	c.fov_y = c.fov_x * H / (W > 0 ? W : 1);
	c.off_x = shelf->off_x + (end.off_x - shelf->off_x) * walk;
	c.off_y = shelf->off_y + (end.off_y - shelf->off_y) * walk;
	/* the room where neither picture is: the colours of the bookcase view's
	 * wall beside the case and of its floor */
	double wall_rgb[3] = { 52, 46, 38 }, floor_rgb[3] = { 34, 27, 21 };
	if (sp.px) {
		strip_mean(&sp, 0.92, 0.995, 0.15, 0.55, wall_rgb);
		strip_mean(&sp, 0.93, 0.995, 0.90, 0.99, floor_rgb);
	}
	double skirt_rgb[3] = { 46, 30, 18 };
	for (int y = 0; y < H; y++) {
		uint32_t *row = (uint32_t *)(out + (size_t)y * ostride);
		double v = (y + 0.5) / H;
		for (int x = 0; x < W; x++) {
			double u = (x + 0.5) / W;
			double d[3];
			for (int k = 0; k < 3; k++) {
				d[k] = c.ww[k] + c.uu[k] * (c.off_x + (u - 0.5) * c.fov_x)
					+ c.vv[k] * (c.off_y + (0.5 - v) * c.fov_y);
			}
			/* the room: the nearest of the walls and the floor */
			double best = 1e30, col[3] = { wall_rgb[0], wall_rgb[1], wall_rgb[2] };
			double hit[3];
			int what = 0;
			if (d[1] < 0) {
				double tt = (GS_FLOOR - c.eye[1]) / d[1];
				if (tt > 0 && tt < best) {
					best = tt;
					what = 1;
				}
			} else if (d[1] > 0) {
				double tt = (GS_CEILING - c.eye[1]) / d[1];
				if (tt > 0 && tt < best) {
					best = tt;
					what = 3;
				}
			}
			if (d[2] < 0) {
				double tt = (shelf->back_z - c.eye[2]) / d[2];
				if (tt > 0 && tt < best) {
					best = tt;
					what = 2;
				}
			}
			if (d[0] > 0) {
				double tt = (GS_WALL_X - c.eye[0]) / d[0];
				if (tt > 0 && tt < best) {
					best = tt;
					what = 2;
				}
			}
			for (int k = 0; k < 3; k++) {
				hit[k] = c.eye[k] + d[k] * best;
			}
			if (what == 1) {
				col[0] = floor_rgb[0];
				col[1] = floor_rgb[1];
				col[2] = floor_rgb[2];
			} else if (what == 3) {
				col[0] = wall_rgb[0] * 0.55;
				col[1] = wall_rgb[1] * 0.55;
				col[2] = wall_rgb[2] * 0.55;
			} else if (what == 2) {
				/* the skirting, and the wall a little darker up high */
				double k = 1.0 - 0.25 * clamp01((hit[1] - 10.0) / 35.0);
				if (hit[1] < GS_FLOOR + 2.4) {
					col[0] = skirt_rgb[0];
					col[1] = skirt_rgb[1];
					col[2] = skirt_rgb[2];
				} else {
					col[0] *= k;
					col[1] *= k;
					col[2] *= k;
				}
			}
			double uu2, vv2, e, dp[3];
			if (wp.px && d[0] > 1e-6) {
				/* the wall's picture: where the ray meets the plane
				 * it is taken to be on, seen from where it was taken */
				double tt = (GS_WALL_PLANE - c.eye[0]) / d[0];
				for (int k = 0; k < 3; k++) {
					dp[k] = c.eye[k] + d[k] * tt - end.eye[k];
				}
				if (tt > 0 && through(&pic, dp, &uu2, &vv2, &e)) {
					double s[3];
					sample(&wp, uu2 * wp.w, vv2 * wp.h, s);
					for (int k = 0; k < 3; k++) {
						col[k] += (s[k] - col[k]) * e;
					}
				}
			}
			if (sp.px && d[2] < -1e-6) {
				/* and the bookcase's, the same way */
				double tt = (shelf->back_z + GS_SHELF_PLANE - c.eye[2]) / d[2];
				for (int k = 0; k < 3; k++) {
					dp[k] = c.eye[k] + d[k] * tt - shelf->eye[k];
				}
				if (tt > 0 && through(shelf, dp, &uu2, &vv2, &e)) {
					double s[3];
					sample(&sp, uu2 * sp.w, vv2 * sp.h, s);
					for (int k = 0; k < 3; k++) {
						col[k] += (s[k] - col[k]) * e;
					}
				}
			}
			uint32_t r = (uint32_t)fmin(255, fmax(0, col[0] + 0.5));
			uint32_t g = (uint32_t)fmin(255, fmax(0, col[1] + 0.5));
			uint32_t b = (uint32_t)fmin(255, fmax(0, col[2] + 0.5));
			row[x] = 0xff000000u | r << 16 | g << 8 | b;
		}
	}
	cairo_surface_mark_dirty(dst);
}

void desk_gs_blur_across(cairo_surface_t *dst, int radius)
{
	if (radius < 1) {
		return;
	}
	int W = cairo_image_surface_get_width(dst), H = cairo_image_surface_get_height(dst);
	cairo_surface_flush(dst);
	unsigned char *px = cairo_image_surface_get_data(dst);
	int stride = cairo_image_surface_get_stride(dst);
	uint32_t *tmp = malloc((size_t)W * sizeof *tmp);
	if (!tmp) {
		return;
	}
	for (int y = 0; y < H; y++) {
		uint32_t *row = (uint32_t *)(px + (size_t)y * stride);
		memcpy(tmp, row, (size_t)W * sizeof *tmp);
		long sr = 0, sg = 0, sb = 0;
		int n = 0;
		for (int x = -radius; x <= radius; x++) {
			int xx = x < 0 ? 0 : x >= W ? W - 1 : x;
			sr += (tmp[xx] >> 16) & 255;
			sg += (tmp[xx] >> 8) & 255;
			sb += tmp[xx] & 255;
			n++;
		}
		for (int x = 0; x < W; x++) {
			row[x] = 0xff000000u | (uint32_t)(sr / n) << 16 | (uint32_t)(sg / n) << 8 | (uint32_t)(sb / n);
			int xo = x - radius < 0 ? 0 : x - radius, xi = x + radius + 1 >= W ? W - 1 : x + radius + 1;
			/* (signed: one less than the other is not a wrap round) */
			sr += (long)((tmp[xi] >> 16) & 255) - (long)((tmp[xo] >> 16) & 255);
			sg += (long)((tmp[xi] >> 8) & 255) - (long)((tmp[xo] >> 8) & 255);
			sb += (long)(tmp[xi] & 255) - (long)(tmp[xo] & 255);
		}
	}
	free(tmp);
	cairo_surface_mark_dirty(dst);
}
