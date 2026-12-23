/* A touchpad's fingers: what they have done (include/pad.h). */

#include <math.h>
#include <stddef.h>

#include "pad.h"

/* This far together is where a hand on the pad is going (as on a screen, touch.c HAND_OFF_PT). */
#define PAD_OFF_PT 14.0
/* This much closer together or further apart is a pinch going somewhere. libinput has taken it for
 * a pinch already, the fingers' own wobble aside, so it need not be much. */
#define PAD_OFF_SCALE 0.10
/* Still for this long before they are lifted, they were not going anywhere (touch.c STILL_SEC). */
#define PAD_STILL_SEC 0.08

static struct desk_touch_said said_of(const struct desk_pad *p, enum desk_touch_what what)
{
	return (struct desk_touch_said){
		.what = what, .id = -1, .x = p->x, .y = p->y, .dx = p->dx, .dy = p->dy,
		.spread = p->kind == DESK_PAD_PINCH ? p->scale : 1.0,
	};
}

struct desk_touch_said desk_pad_begin(struct desk_pad *p, enum desk_pad_kind kind, int fingers,
	double x, double y, double now)
{
	*p = (struct desk_pad){
		.kind = kind, .fingers = fingers, .x = x, .y = y, .scale = 1.0, .t = now,
	};
	return said_of(p, DESK_TOUCH_NOTHING);
}

struct desk_touch_said desk_pad_update(struct desk_pad *p, double dx, double dy, double scale,
	double now, double pt)
{
	if (p->kind == DESK_PAD_NONE) {
		return said_of(p, DESK_TOUCH_NOTHING);
	}
	if (p->kind != DESK_PAD_PINCH || !(scale > 0.0)) {
		scale = p->kind == DESK_PAD_PINCH ? p->scale : 1.0;
	}
	double dt = now - p->t;
	if (dt > 0.0005) {
		double vx = dx / dt, vy = dy / dt, vs = (scale - p->scale) / dt;
		/* (after a while still, it set off again from nothing) */
		bool fresh = dt > PAD_STILL_SEC;
		p->vx = fresh ? vx : 0.6 * p->vx + 0.4 * vx;
		p->vy = fresh ? vy : 0.6 * p->vy + 0.4 * vy;
		p->vscale = fresh ? vs : 0.6 * p->vscale + 0.4 * vs;
		p->t = now;
	}
	p->dx += dx;
	p->dy += dy;
	p->scale = scale;
	if (p->off) {
		return said_of(p, DESK_TOUCH_HAND_MOVES);
	}
	enum desk_touch_what what = DESK_TOUCH_NOTHING;
	if (p->kind == DESK_PAD_SWIPE && hypot(p->dx, p->dy) >= PAD_OFF_PT * pt) {
		what = DESK_TOUCH_HAND_SWIPE;
	} else if (p->kind == DESK_PAD_PINCH && fabs(p->scale - 1.0) >= PAD_OFF_SCALE) {
		what = p->scale < 1.0 ? DESK_TOUCH_HAND_GATHER : DESK_TOUCH_HAND_SPREAD;
	}
	p->off = what != DESK_TOUCH_NOTHING;
	return said_of(p, what);
}

struct desk_touch_said desk_pad_end(struct desk_pad *p, bool cancelled, double now)
{
	struct desk_touch_said said = said_of(p, DESK_TOUCH_NOTHING);
	if (p->kind != DESK_PAD_NONE && p->off) {
		said.what = DESK_TOUCH_HAND_LIFTED;
		/* the way they were going, if they still were; taken for something else, nowhere */
		if (!cancelled && now - p->t <= PAD_STILL_SEC) {
			said.vx = p->vx;
			said.vy = p->vy;
			said.vspread = p->kind == DESK_PAD_PINCH ? p->vscale : 0.0;
		}
	}
	p->kind = DESK_PAD_NONE;
	p->off = false;
	return said;
}
