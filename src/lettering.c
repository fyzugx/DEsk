/* A draftsman's lettering (lettering.h).
 *
 * (2026-12-14) What is written on a drawing was lettered by
 * hand: upright capitals of single strokes, made with the same pen as the lines, each letter a little
 * different from the last -- leaning a hair more or less, a little bigger or smaller, off the line, its strokes
 * not quite straight, running on past where they meet or stopping short. So here: each letter is a few
 * strokes on a square a hundred high (the top of a capital at 0, its foot at 100), drawn along points and
 * round arcs, and made each time through a hand's small unsteadiness, worked out from the line it is in (the
 * same line, the same letters: it is drawn again every frame) and where in it it is.
 *
 * A stroke is points "x,y" and arcs "@cx,cy,rx,ry,from,to" (degrees, 0 to the right, 90 down), one after
 * another along the pen's way; strokes are split by ';'. Small letters are the capitals smaller, as a
 * draftsman letters them; a letter with a mark over or under it is its letter and its mark. What is not
 * here (Japanese, and the rest) is set in a face by whoever asks (blueprint.c text). */

#include "lettering.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define GAP 24.0        /* from one letter to the next, of the hundred */
#define SPACE 46.0      /* a space */
#define SMALL 0.76      /* a small letter, as big as a capital is */
#define MAXP 64         /* the most points a stroke has, arcs worked out */
#define MAXS 6          /* the most strokes a letter has */

static const struct {
	uint32_t c;
	double w;
	const char *strokes;
} GLYPHS[] = {
	{ 'A', 68, "0,100 34,0 68,100;12,66 56,66" },
	{ 'B', 66, "0,100 0,0 38,0 @38,24,24,24,-90,90 0,48;0,48 40,48 @40,74,26,26,-90,90 0,100" },
	{ 'C', 72, "@40,50,40,50,-38,-322" },
	{ 'D', 70, "0,0 0,100 24,100 @24,50,46,50,90,-90 0,0" },
	{ 'E', 60, "60,0 0,0 0,100 62,100;0,48 46,48" },
	{ 'F', 58, "60,0 0,0 0,100;0,48 46,48" },
	{ 'G', 76, "@40,50,40,50,-38,-340 78,56 48,56" },
	{ 'H', 66, "0,0 0,100;66,0 66,100;0,48 66,48" },
	{ 'I', 0, "0,0 0,100" },
	{ 'J', 50, "50,0 50,72 @26,72,24,28,0,180" },
	{ 'K', 64, "0,0 0,100;64,0 0,64;20,44 66,100" },
	{ 'L', 56, "0,0 0,100 58,100" },
	{ 'M', 80, "0,100 0,0 40,78 80,0 80,100" },
	{ 'N', 66, "0,100 0,0 66,100 66,0" },
	{ 'O', 80, "@40,50,40,50,-90,272" },
	{ 'P', 62, "0,100 0,0 38,0 @38,26,24,26,-90,90 0,52" },
	{ 'Q', 82, "@40,50,40,50,-90,272;48,70 84,104" },
	{ 'R', 64, "0,100 0,0 38,0 @38,26,24,26,-90,90 0,52;30,52 66,100" },
	{ 'S', 64, "@34,25,28,25,-25,-270 @34,75,30,25,-90,155" },
	{ 'T', 68, "0,0 68,0;34,0 34,100" },
	{ 'U', 64, "0,0 0,66 @32,66,32,34,180,0 64,0" },
	{ 'V', 68, "0,0 34,100 68,0" },
	{ 'W', 90, "0,0 20,100 45,22 70,100 90,0" },
	{ 'X', 66, "0,0 66,100;66,0 0,100" },
	{ 'Y', 68, "0,0 34,50 68,0;34,50 34,100" },
	{ 'Z', 64, "0,0 64,0 0,100 66,100" },
	{ 0x152, 94, "@34,50,34,50,-90,-270 94,100;34,0 92,0;64,0 64,100;64,48 86,48" },   /* Œ */
	{ 0xC6, 96, "0,100 46,0 94,0;46,0 46,100 96,100;46,48 84,48;18,62 46,62" },        /* Æ */
	{ '0', 60, "@30,50,30,50,-90,272" },
	{ '1', 30, "8,20 30,0 30,100" },
	{ '2', 62, "@31,28,29,28,-160,12 0,100 64,100" },
	{ '3', 60, "@29,25,27,25,-155,90 @31,74,29,26,-90,150" },
	{ '4', 64, "46,100 46,0 0,70 66,70" },
	{ '5', 60, "58,0 10,0 6,44 @31,68,29,32,-125,150" },
	{ '6', 62, "@33,50,31,50,-58,-180 @32,70,30,30,180,-180" },
	{ '7', 60, "0,0 62,0 22,100" },
	{ '8', 60, "@30,24,25,24,90,450 @30,72,30,28,-90,270" },
	{ '9', 62, "@32,30,30,30,0,-360 62,30 52,100" },
	{ '.', 0, "0,97 0,100" },
	{ ',', 4, "4,94 0,110" },
	{ ':', 0, "0,40 0,43;0,97 0,100" },
	{ ';', 4, "4,40 4,43;4,94 0,110" },
	{ '!', 0, "0,0 0,72;0,97 0,100" },
	{ '?', 54, "@27,26,27,26,-165,40 28,62 28,74;28,97 28,100" },
	{ 0xBF, 54, "@27,94,27,26,15,-220 26,58 26,46;26,23 26,20" },                           /* ¿ */
	{ 0xA1, 0, "0,28 0,100;0,0 0,3" },                                                       /* ¡ */
	{ '\'', 0, "0,0 0,22" },
	{ 0x2019, 4, "4,0 0,22" },                                                                /* ’ */
	{ 0x2018, 4, "0,0 4,22" },                                                                /* ‘ */
	{ '"', 12, "0,0 0,22;12,0 12,22" },
	{ 0x201C, 14, "0,0 4,22;10,0 14,22" },                                                    /* “ */
	{ 0x201D, 14, "4,0 0,22;14,0 10,22" },                                                    /* ” */
	{ 0xAB, 34, "16,42 0,62 16,82;34,42 18,62 34,82" },                                       /* « */
	{ 0xBB, 34, "0,42 16,62 0,82;18,42 34,62 18,82" },                                        /* » */
	{ '-', 32, "0,60 32,60" },
	{ 0x2013, 48, "0,60 48,60" },                                                             /* – */
	{ 0x2014, 80, "0,60 80,60" },                                                             /* — */
	{ 0x2212, 44, "0,60 44,60" },                                                             /* − */
	{ '_', 60, "0,106 60,106" },
	{ '/', 46, "46,-2 0,102" },
	{ '\\', 46, "0,-2 46,102" },
	{ '|', 0, "0,-6 0,106" },
	{ '(', 22, "@34,50,32,58,-115,-245" },
	{ ')', 22, "@-12,50,32,58,-65,65" },
	{ '[', 20, "20,-4 0,-4 0,104 20,104" },
	{ ']', 20, "0,-4 20,-4 20,104 0,104" },
	{ '%', 64, "0,100 62,0;@12,16,12,16,-90,272;@52,84,12,16,-90,272" },
	{ 0xD7, 42, "2,42 40,82;40,42 2,82" },                                                    /* × */
	{ 0xB7, 0, "0,59 0,62" },                                                                 /* · */
	{ 0x2022, 0, "0,59 0,62" },                                                               /* • */
	{ '+', 44, "0,62 44,62;22,40 22,84" },
	{ '=', 44, "0,52 44,52;0,72 44,72" },
	{ '#', 54, "18,8 10,100;42,8 34,100;0,36 54,36;0,72 50,72" },
	{ '*', 40, "20,8 20,48;2,18 38,38;38,18 2,38" },
	{ '<', 40, "40,40 0,62 40,84" },
	{ '>', 40, "0,40 40,62 0,84" },
	{ 0xB0, 22, "@11,11,11,11,-90,272" },                                                     /* ° */
	{ 0x2026, 32, "0,97 0,100;16,97 16,100;32,97 32,100" },                                   /* … */
	{ 0x25B8, 36, "0,30 36,56 0,82 0,30" },                                                   /* ▸ */
	{ 0x25C2, 36, "36,30 0,56 36,82 36,30" },                                                 /* ◂ */
	{ 0x25B6, 40, "0,24 40,56 0,88 0,24" },                                                   /* ▶ */
	{ 0x25C0, 40, "40,24 0,56 40,88 40,24" },                                                 /* ◀ */
	{ 0x2192, 62, "0,62 62,62;46,48 62,62 46,76" },                                           /* → */
	{ 0x2190, 62, "62,62 0,62;16,48 0,62 16,76" },                                            /* ← */
	{ 0x2191, 36, "18,100 18,4;4,20 18,4 32,20" },                                            /* ↑ */
	{ 0x2193, 36, "18,0 18,96;4,80 18,96 32,80" },                                            /* ↓ */
	{ 0x2195, 36, "18,4 18,96;4,20 18,4 32,20;4,80 18,96 32,80" },                            /* ↕ */
	{ 0x2194, 70, "0,62 70,62;14,48 0,62 14,76;56,48 70,62 56,76" },                          /* ↔ */
};

/* letters with a mark: the letter, and the mark (` acute ' ^ ~ : diaeresis, o ring, , cedilla, / slash) */
static const struct {
	uint32_t c, base;
	char mark;
} MARKED[] = {
	{ 0xC0, 'A', '`' }, { 0xC1, 'A', '\'' }, { 0xC2, 'A', '^' }, { 0xC3, 'A', '~' }, { 0xC4, 'A', ':' },
	{ 0xC5, 'A', 'o' }, { 0xC7, 'C', ',' }, { 0xC8, 'E', '`' }, { 0xC9, 'E', '\'' }, { 0xCA, 'E', '^' },
	{ 0xCB, 'E', ':' }, { 0xCC, 'I', '`' }, { 0xCD, 'I', '\'' }, { 0xCE, 'I', '^' }, { 0xCF, 'I', ':' },
	{ 0xD1, 'N', '~' }, { 0xD2, 'O', '`' }, { 0xD3, 'O', '\'' }, { 0xD4, 'O', '^' }, { 0xD5, 'O', '~' },
	{ 0xD6, 'O', ':' }, { 0xD8, 'O', '/' }, { 0xD9, 'U', '`' }, { 0xDA, 'U', '\'' }, { 0xDB, 'U', '^' },
	{ 0xDC, 'U', ':' }, { 0xDD, 'Y', '\'' }, { 0x178, 'Y', ':' },
};

/* the strokes worked out: each letter's, once */
struct stroke {
	int n;
	float x[MAXP], y[MAXP];
};
struct shape {
	uint32_t c;
	double w;
	int ns;
	struct stroke s[MAXS];
};
static struct shape *g_shapes;
static int g_nshapes;

static void add_point(struct stroke *st, double x, double y)
{
	if (st->n < MAXP) {
		st->x[st->n] = (float)x;
		st->y[st->n] = (float)y;
		st->n++;
	}
}

static void parse(struct shape *sh, const char *p)
{
	sh->ns = 0;
	struct stroke *st = NULL;
	while (*p) {
		if (!st) {
			if (sh->ns == MAXS) {
				return;
			}
			st = &sh->s[sh->ns++];
			st->n = 0;
		}
		while (*p == ' ') {
			p++;
		}
		if (*p == ';') {
			st = NULL;
			p++;
			continue;
		}
		if (!*p) {
			break;
		}
		char *e;
		if (*p == '@') {
			double v[6];
			p++;
			for (int i = 0; i < 6; i++) {
				v[i] = strtod(p, &e);
				p = *e == ',' ? e + 1 : e;
			}
			/* (a point every twelve degrees or so) */
			double a0 = v[4] * M_PI / 180.0, a1 = v[5] * M_PI / 180.0;
			int k = (int)ceil(fabs(v[5] - v[4]) / 12.0);
			if (k < 2) {
				k = 2;
			}
			for (int i = 0; i <= k; i++) {
				double a = a0 + (a1 - a0) * i / k;
				add_point(st, v[0] + v[2] * cos(a), v[1] + v[3] * sin(a));
			}
		} else {
			double x = strtod(p, &e);
			p = *e == ',' ? e + 1 : e;
			double y = strtod(p, &e);
			p = e;
			add_point(st, x, y);
		}
	}
}

static void shapes_make(void)
{
	if (g_shapes) {
		return;
	}
	size_t n = sizeof GLYPHS / sizeof GLYPHS[0];
	g_shapes = calloc(n, sizeof *g_shapes);
	if (!g_shapes) {
		return;
	}
	for (size_t i = 0; i < n; i++) {
		g_shapes[i].c = GLYPHS[i].c;
		g_shapes[i].w = GLYPHS[i].w;
		parse(&g_shapes[i], GLYPHS[i].strokes);
	}
	g_nshapes = (int)n;
}

static const struct shape *shape_of(uint32_t c)
{
	shapes_make();
	for (int i = 0; i < g_nshapes; i++) {
		if (g_shapes[i].c == c) {
			return &g_shapes[i];
		}
	}
	return NULL;
}

/* What c is lettered as: its letter's shape, the mark on it (0 none), how big (a small letter smaller) */
static const struct shape *letter_of(uint32_t c, char *mark, double *scale)
{
	*mark = 0;
	*scale = 1.0;
	if (c >= 'a' && c <= 'z') {
		*scale = SMALL;
		c -= 'a' - 'A';
	} else if ((c >= 0xE0 && c <= 0xFE && c != 0xF7) || c == 0x153 || c == 0xFF) {
		*scale = SMALL;
		c = c == 0x153 ? 0x152 : c == 0xFF ? 0x178 : c - 0x20;
	}
	for (size_t i = 0; i < sizeof MARKED / sizeof MARKED[0]; i++) {
		if (MARKED[i].c == c) {
			*mark = MARKED[i].mark;
			c = MARKED[i].base;
			break;
		}
	}
	return shape_of(c);
}

bool desk_letter_has(uint32_t c)
{
	char mark;
	double scale;
	return c == ' ' || c == 0xA0 || letter_of(c, &mark, &scale) != NULL;
}

/* (a mark's strokes over or under a letter w across, as a stroke list) */
static void mark_shape(struct shape *m, char mark, double w)
{
	char buf[160];
	double cx = w * 0.5;
	switch (mark) {
	case '`':
		snprintf(buf, sizeof buf, "%g,-12 %g,-28", cx + 5, cx - 8);
		break;
	case '\'':
		snprintf(buf, sizeof buf, "%g,-12 %g,-28", cx - 5, cx + 8);
		break;
	case '^':
		snprintf(buf, sizeof buf, "%g,-12 %g,-27 %g,-12", cx - 13, cx, cx + 13);
		break;
	case '~':
		snprintf(buf, sizeof buf, "%g,-16 %g,-23 %g,-18 %g,-14 %g,-21", cx - 14, cx - 7, cx, cx + 7, cx + 14);
		break;
	case ':':
		snprintf(buf, sizeof buf, "%g,-21 %g,-18;%g,-21 %g,-18", cx - 11, cx - 11, cx + 11, cx + 11);
		break;
	case 'o':
		snprintf(buf, sizeof buf, "@%g,-21,7,7,-90,272", cx);
		break;
	case ',':
		snprintf(buf, sizeof buf, "%g,100 %g,108 %g,114 %g,114", cx + 2, cx + 8, cx + 2, cx - 6);
		break;
	case '/':
		snprintf(buf, sizeof buf, "-4,104 %g,-4", w + 4);
		break;
	default:
		m->ns = 0;
		return;
	}
	parse(m, buf);
}

/* ---- a hand's unsteadiness ---- */

static uint32_t mix(uint32_t h)
{
	h ^= h >> 16;
	h *= 0x7feb352du;
	h ^= h >> 15;
	h *= 0x846ca68bu;
	h ^= h >> 16;
	return h;
}

/* the next of h's numbers, -1 .. 1 */
static double rnd(uint32_t *h)
{
	*h = mix(*h + 0x9e3779b9u);
	return (double)(*h & 0xffffffu) / (double)0x7fffffu - 1.0;
}

/* one UTF-8 character of s at *i (below n), and on past it; a broken one as what its byte is */
static uint32_t next_char(const char *s, size_t n, size_t *i)
{
	const unsigned char *p = (const unsigned char *)s + *i;
	uint32_t c = p[0];
	int len = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
	if (*i + (size_t)len > n || len == 1) {
		(*i)++;
		return c;
	}
	c &= len == 2 ? 0x1F : len == 3 ? 0x0F : 0x07;
	for (int k = 1; k < len; k++) {
		if ((p[k] & 0xC0) != 0x80) {
			(*i)++;
			return p[0];
		}
		c = (c << 6) | (p[k] & 0x3F);
	}
	*i += (size_t)len;
	return c;
}

/* the strokes of sh, as the hand made them this time: placed at (gx, gy) the foot of its line, k to the
 * hundred, sx and sy as much wider and taller, leaning, each stroke a little off its way and run on or short */
static void strokes_draw(cairo_t *cr, const struct shape *sh, double gx, double gy, double k, double sx, double sy,
	double lean, double pen, double cap, uint32_t *h)
{
	for (int s = 0; s < sh->ns; s++) {
		const struct stroke *st = &sh->s[s];
		if (st->n < 1) {
			continue;
		}
		double f1 = 0.6 + 0.5 * fabs(rnd(h)), f2 = 0.6 + 0.5 * fabs(rnd(h));
		double p1 = rnd(h) * M_PI, p2 = rnd(h) * M_PI;
		double wob = 0.028 * cap;
		double over0 = rnd(h) * 0.035 * cap, over1 = rnd(h) * 0.045 * cap;
		double lw = pen * (1.0 + rnd(h) * 0.12);
		double xs[MAXP + 2], ys[MAXP + 2];
		int n = st->n;
		double len = 0.0;
		for (int i = 0; i < n; i++) {
			double hgt = (100.0 - st->y[i]) * sy;
			xs[i] = gx + (st->x[i] * sx + hgt * lean) * k;
			ys[i] = gy - hgt * k;
			if (i) {
				len += hypot(xs[i] - xs[i - 1], ys[i] - ys[i - 1]);
			}
		}
		/* a dot: a short dab */
		if (n == 1 || len < 0.6 * lw) {
			cairo_set_line_width(cr, lw * 1.15);
			cairo_move_to(cr, xs[0], ys[0]);
			cairo_line_to(cr, xs[n - 1] + 0.01, ys[n - 1] + 0.3 * lw);
			cairo_stroke(cr);
			continue;
		}
		double run = 0.0;
		for (int i = 0; i < n; i++) {
			if (i) {
				run += hypot(xs[i] - xs[i - 1], ys[i] - ys[i - 1]);
			}
			double u = run / len;
			double jx = wob * sin(2.0 * M_PI * u * f1 + p1), jy = wob * sin(2.0 * M_PI * u * f2 + p2);
			double ox = xs[i] + jx, oy = ys[i] + jy;
			/* (the ends: on past where they were to stop, or short of it) */
			if (i == 0 && n > 1) {
				double dx = xs[0] - xs[1], dy = ys[0] - ys[1], d = hypot(dx, dy);
				if (d > 1e-6) {
					ox += dx / d * over0;
					oy += dy / d * over0;
				}
			} else if (i == n - 1 && n > 1) {
				double dx = xs[n - 1] - xs[n - 2], dy = ys[n - 1] - ys[n - 2], d = hypot(dx, dy);
				if (d > 1e-6) {
					ox += dx / d * over1;
					oy += dy / d * over1;
				}
			}
			if (i) {
				cairo_line_to(cr, ox, oy);
			} else {
				cairo_move_to(cr, ox, oy);
			}
		}
		cairo_set_line_width(cr, lw);
		cairo_stroke(cr);
	}
}

double desk_letter_run(cairo_t *cr, const char *s, size_t n, double x, double y, double size, double spacing,
	double pen, unsigned seed)
{
	double cap = 0.70 * size, k = cap / 100.0;
	uint32_t h0 = mix(seed * 2654435761u + 0x51u);
	/* the line's own: a little forward, as hands go, or upright; how its foot wanders along it */
	double lean0 = 0.03 + rnd(&h0) * 0.035;
	double drift = rnd(&h0) * 0.035 * cap, phase = rnd(&h0) * M_PI, wide = 1.0 + rnd(&h0) * 0.035;
	if (cr) {
		cairo_save(cr);
		cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
		cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
		cairo_set_dash(cr, NULL, 0, 0.0);
		cairo_new_path(cr);
	}
	double xx = x, right = x;
	size_t i = 0;
	int idx = 0;
	while (i < n) {
		uint32_t c = next_char(s, n, &i);
		uint32_t h = mix(seed ^ ((uint32_t)idx * 0x9E3779B1u) ^ (c * 0x85ebca6bu));
		idx++;
		if (c == ' ' || c == 0xA0) {
			xx += (SPACE + rnd(&h) * 6.0) * k + spacing;
			continue;
		}
		char mark;
		double scale;
		const struct shape *sh = letter_of(c, &mark, &scale);
		if (!sh) {
			continue;
		}
		double sx = (1.0 + rnd(&h) * 0.08) * wide * scale, sy = (1.0 + rnd(&h) * 0.07) * scale;
		double lean = lean0 + rnd(&h) * 0.06;
		double gx = xx + rnd(&h) * 0.03 * cap;
		double gy = y + drift * sin((xx - x) / (3.5 * cap) + phase) + rnd(&h) * 0.045 * cap;
		if (cr) {
			strokes_draw(cr, sh, gx, gy, k, sx, sy, lean, pen, cap, &h);
			if (mark) {
				struct shape m;
				mark_shape(&m, mark, sh->w);
				strokes_draw(cr, &m, gx, gy, k, sx, sy, lean, pen, cap, &h);
			}
		}
		right = gx + sh->w * sx * k;
		xx += (sh->w * sx + GAP) * k + spacing + rnd(&h) * 0.025 * cap;
	}
	if (cr) {
		cairo_restore(cr);
	}
	return fmax(right, xx - GAP * k - spacing) - x;
}
