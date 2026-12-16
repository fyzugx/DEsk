/* ================================================================
 * The pointer across screens by their real size (docs/CONFIGURATION.md,
 * pointer_by_size).
 *
 * Screens side by side seldom have pixels of the same size: a 4K panel of
 * 31.5" beside an ultrawide of 38" has pixels a fifth smaller. Moved pixel
 * by pixel, the pointer slows down on the finer screen, and where it goes
 * over the edge it comes out at another height than the one it left. Here
 * each screen is laid out again in millimetres, as it stands on the table:
 * the pointer goes the same distance on every screen for the same move of
 * the hand, and over an edge it comes out where the other screen really is.
 *
 * This knows nothing of the desk or of wlroots: it is told where the
 * screens are in the layout, in pixels, and how big their pixels are.
 * What to do with what it says is for src/wm.c.
 * ================================================================ */

#ifndef DESK_PHYSMOUSE_H
#define DESK_PHYSMOUSE_H

#include <stdbool.h>

#define DESK_PM_SCREENS 16

/* Where the pointer goes where no screen stands across the edge. */
enum desk_pm_edge {
	DESK_PM_STOP,    /* it stops at the edge, as at the end of the screens */
	DESK_PM_SLIDE,   /* it goes onto the nearest place of the screen beyond */
};

struct desk_pm_screen {
	/* told */
	double x, y, w, h;     /* in the layout, in pixels (turned as the screen is) */
	double mmpp;           /* millimetres a pixel; 0 or less: not known */
	double offset_mm;      /* moved this much further along the edge it is laid
	                        * against (down or right) than the layout has it */
	/* worked out (desk_pm_place) */
	double mx, my, mw, mh; /* where it is on the table, in millimetres */
	bool placed;
};

/* Lays the screens out in millimetres: the one at home (the desk's) at
 * 0,0; each other against the screen it touches in the layout, on that
 * side, the row of pixels at the middle of the edge they share going
 * straight on from one to the other as it does in the layout (and
 * offset_mm on top). A screen touching none is put where its
 * pixels are, taken at the home screen's size. False if a screen's size is
 * not known: then the pointer is to go by pixels, as without this. */
bool desk_pm_place(struct desk_pm_screen *s, int n, int home);

/* The pointer at (x, y), in the layout, moved by (dx, dy) of the hand:
 * where it is to be, in (nx, ny). The move is taken at the home screen's
 * size: on a screen of finer pixels it goes over more of them. False if
 * (x, y) is on none of the screens; the move is then the layout's own. */
bool desk_pm_move(const struct desk_pm_screen *s, int n, int home, enum desk_pm_edge edge,
	double x, double y, double dx, double dy, double *nx, double *ny);

#endif
