/* The pointer across screens by their real size (include/physmouse.h). */

#include <math.h>

#include "physmouse.h"

/* a pixel's worth of nothing, for "inside" on the far edges */
#define PM_EPS 1e-3
/* how near, in pixels of the layout, two edges are to be touching */
#define PM_TOUCH 1.0
/* and in millimetres, on the table */
#define PM_TOUCH_MM 0.5

static double clampd(double v, double lo, double hi)
{
	return v < lo ? lo : v > hi ? hi : v;
}

static bool px_inside(const struct desk_pm_screen *s, double x, double y)
{
	return x >= s->x && x < s->x + s->w && y >= s->y && y < s->y + s->h;
}

static bool mm_inside(const struct desk_pm_screen *s, double mx, double my)
{
	return mx >= s->mx && mx < s->mx + s->mw && my >= s->my && my < s->my + s->mh;
}

static bool overlap(double a0, double a1, double b0, double b1)
{
	return a0 < b1 && b0 < a1;
}

/* b laid against p, which is on the table, if they touch in the layout:
 * so that the row (or column) of pixels at the middle of the edge they
 * share goes straight on from one to the other on the table, as it does in
 * the layout -- a window lying over both is then whole there, and where the
 * screens stand is said once, by the layout -- and offset_mm on top */
static bool place_against(struct desk_pm_screen *b, const struct desk_pm_screen *p)
{
	bool rows = overlap(b->y, b->y + b->h, p->y, p->y + p->h);
	bool cols = overlap(b->x, b->x + b->w, p->x, p->x + p->w);
	/* the middle of the shared edge, in the layout */
	double ym = (fmax(b->y, p->y) + fmin(b->y + b->h, p->y + p->h)) / 2.0;
	double xm = (fmax(b->x, p->x) + fmin(b->x + b->w, p->x + p->w)) / 2.0;
	double along_y = p->my + (ym - p->y) * p->mmpp - (ym - b->y) * b->mmpp + b->offset_mm;
	double along_x = p->mx + (xm - p->x) * p->mmpp - (xm - b->x) * b->mmpp + b->offset_mm;
	if (rows && fabs(b->x - (p->x + p->w)) < PM_TOUCH) {
		b->mx = p->mx + p->mw;   /* to its right */
		b->my = along_y;
	} else if (rows && fabs((b->x + b->w) - p->x) < PM_TOUCH) {
		b->mx = p->mx - b->mw;   /* to its left */
		b->my = along_y;
	} else if (cols && fabs(b->y - (p->y + p->h)) < PM_TOUCH) {
		b->my = p->my + p->mh;   /* under it */
		b->mx = along_x;
	} else if (cols && fabs((b->y + b->h) - p->y) < PM_TOUCH) {
		b->my = p->my - b->mh;   /* over it */
		b->mx = along_x;
	} else {
		return false;
	}
	b->placed = true;
	return true;
}

bool desk_pm_place(struct desk_pm_screen *s, int n, int home)
{
	if (n <= 0 || n > DESK_PM_SCREENS || home < 0 || home >= n) {
		return false;
	}
	for (int i = 0; i < n; i++) {
		if (!(s[i].mmpp > 0.0) || !(s[i].w > 0.0) || !(s[i].h > 0.0)) {
			return false;
		}
		s[i].placed = false;
		s[i].mw = s[i].w * s[i].mmpp;
		s[i].mh = s[i].h * s[i].mmpp;
	}
	s[home].mx = 0.0;
	s[home].my = 0.0;
	s[home].placed = true;
	/* outward from home, each against one already on the table */
	bool more = true;
	while (more) {
		more = false;
		for (int i = 0; i < n; i++) {
			if (s[i].placed) {
				continue;
			}
			for (int j = 0; j < n && !s[i].placed; j++) {
				if (j != i && s[j].placed && place_against(&s[i], &s[j])) {
					more = true;
				}
			}
		}
	}
	/* touching none: where its pixels are, at home's size */
	for (int i = 0; i < n; i++) {
		if (!s[i].placed) {
			s[i].mx = (s[i].x - s[home].x) * s[home].mmpp;
			s[i].my = (s[i].y - s[home].y) * s[home].mmpp;
			s[i].placed = true;
		}
	}
	return true;
}

/* the place (mx, my) on the table, in t's pixels and inside it */
static void to_px(const struct desk_pm_screen *t, double mx, double my, double *nx, double *ny)
{
	*nx = clampd(t->x + (mx - t->mx) / t->mmpp, t->x, t->x + t->w - PM_EPS);
	*ny = clampd(t->y + (my - t->my) / t->mmpp, t->y, t->y + t->h - PM_EPS);
}

bool desk_pm_move(const struct desk_pm_screen *s, int n, int home, enum desk_pm_edge edge,
	double x, double y, double dx, double dy, double *nx, double *ny)
{
	if (n <= 0 || n > DESK_PM_SCREENS || home < 0 || home >= n) {
		return false;
	}
	int c = -1;
	for (int i = 0; i < n && c < 0; i++) {
		if (px_inside(&s[i], x, y)) {
			c = i;
		}
	}
	if (c < 0) {
		return false;
	}
	const struct desk_pm_screen *cur = &s[c];
	/* the same distance on the table as on the home screen */
	double k = s[home].mmpp / cur->mmpp;
	double tx = x + dx * k, ty = y + dy * k;
	if (px_inside(cur, tx, ty)) {
		*nx = tx;
		*ny = ty;
		return true;
	}
	/* over the edge: where that is on the table, and the screen there */
	double mx = cur->mx + (tx - cur->x) * cur->mmpp;
	double my = cur->my + (ty - cur->y) * cur->mmpp;
	for (int i = 0; i < n; i++) {
		if (i != c && mm_inside(&s[i], mx, my)) {
			to_px(&s[i], mx, my, nx, ny);
			return true;
		}
	}
	if (edge == DESK_PM_SLIDE) {
		/* the nearest screen against the edge it went over */
		bool left = tx < cur->x, right = tx >= cur->x + cur->w;
		bool up = ty < cur->y, down = ty >= cur->y + cur->h;
		int best = -1;
		double best_d = INFINITY;
		for (int i = 0; i < n; i++) {
			const struct desk_pm_screen *t = &s[i];
			if (i == c) {
				continue;
			}
			bool against = (right && fabs(t->mx - (cur->mx + cur->mw)) < PM_TOUCH_MM)
				|| (left && fabs((t->mx + t->mw) - cur->mx) < PM_TOUCH_MM)
				|| (down && fabs(t->my - (cur->my + cur->mh)) < PM_TOUCH_MM)
				|| (up && fabs((t->my + t->mh) - cur->my) < PM_TOUCH_MM);
			if (!against) {
				continue;
			}
			double ex = mx - clampd(mx, t->mx, t->mx + t->mw);
			double ey = my - clampd(my, t->my, t->my + t->mh);
			double d = hypot(ex, ey);
			if (d < best_d) {
				best_d = d;
				best = i;
			}
		}
		if (best >= 0) {
			const struct desk_pm_screen *t = &s[best];
			to_px(t, clampd(mx, t->mx, t->mx + t->mw), clampd(my, t->my, t->my + t->mh), nx, ny);
			return true;
		}
	}
	/* nothing there: it stops at the edge, and may still go along it */
	*nx = clampd(tx, cur->x, cur->x + cur->w - PM_EPS);
	*ny = clampd(ty, cur->y, cur->y + cur->h - PM_EPS);
	return true;
}
