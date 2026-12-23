/* ================================================================
 * A touchpad's fingers: what they have done.
 *
 * A touchpad does not say where each finger is, only what libinput made of
 * them together: so many going one way (a swipe), or closing up and opening
 * out (a pinch). This says that as touch.h says a whole hand on a screen --
 * set off one way, closing up or opening out, going on, lifted, and how fast
 * -- so the desk does with it what it does with a hand. Where the hand is,
 * the pointer says. It knows nothing of the desk.
 * ================================================================ */

#ifndef DESK_PAD_H
#define DESK_PAD_H

#include <stdbool.h>

#include "touch.h"

enum desk_pad_kind {
	DESK_PAD_NONE,
	DESK_PAD_SWIPE,    /* so many fingers, all one way */
	DESK_PAD_PINCH,    /* closing up or opening out */
};

struct desk_pad {
	enum desk_pad_kind kind;
	int fingers;
	bool off;          /* it has set off, and said so */
	double x, y;       /* where the pointer was as they began */
	double dx, dy;     /* how far they have gone since, in pixels */
	double scale;      /* a pinch: how open, against as they began */
	double vx, vy;     /* how fast they are going, in pixels a second */
	double vscale;     /* and opening, a second */
	double t;          /* when they were last heard of, in seconds */
};

/* Fingers come down together, the pointer at x, y. Nothing is said yet. */
struct desk_touch_said desk_pad_begin(struct desk_pad *p, enum desk_pad_kind kind, int fingers,
	double x, double y, double now);
/* They have gone dx, dy further (and, a pinch, are scale as open as they began): once far enough,
 * HAND_SWIPE, HAND_GATHER or HAND_SPREAD, and HAND_MOVES after. pt is pixels to a point. */
struct desk_touch_said desk_pad_update(struct desk_pad *p, double dx, double dy, double scale,
	double now, double pt);
/* Lifted, or taken for something else (cancelled: going nowhere): HAND_LIFTED, if they had set off. */
struct desk_touch_said desk_pad_end(struct desk_pad *p, bool cancelled, double now);

#endif
