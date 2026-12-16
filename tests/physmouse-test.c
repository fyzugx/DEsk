/* The pointer across screens by their real size (src/physmouse.c).
 *
 * The screens are two that stand side by side on a real table: an EIZO
 * EV3895, 3840x1600 in 880x370 mm, with the desk on it, and to its right
 * an EIZO EV3285, 3840x2160 in 700x400 mm, turned on its side (270). */

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "physmouse.h"

static int failed;

#define NEAR(got, want, tol) do { \
	double g_ = (got), w_ = (want); \
	if (!(fabs(g_ - w_) <= (tol))) { \
		printf("line %d: %s is %.4f, not %.4f\n", __LINE__, #got, g_, w_); \
		failed++; \
	} \
} while (0)

#define TRUE(cond) do { \
	if (!(cond)) { \
		printf("line %d: not so: %s\n", __LINE__, #cond); \
		failed++; \
	} \
} while (0)

/* the two screens, in the layout DEsk keeps for them (displays.conf) */
static void two(struct desk_pm_screen s[2])
{
	memset(s, 0, 2 * sizeof s[0]);
	/* EV3895, at 0,0: the desk's */
	s[0].x = 0, s[0].y = 0, s[0].w = 3840, s[0].h = 1600;
	s[0].mmpp = (880.0 / 3840 + 370.0 / 1600) / 2;
	/* EV3285 on its side, to the right, its middle level with the other's */
	s[1].x = 3840, s[1].y = -1120, s[1].w = 2160, s[1].h = 3840;
	s[1].mmpp = (700.0 / 3840 + 400.0 / 2160) / 2;
}

int main(void)
{
	struct desk_pm_screen s[4];
	double x, y;

	two(s);
	TRUE(desk_pm_place(s, 2, 0));
	/* home at 0,0; the other against its right edge, the middles level */
	NEAR(s[0].mx, 0, 1e-9);
	NEAR(s[0].my, 0, 1e-9);
	NEAR(s[1].mx, s[0].mw, 1e-9);
	NEAR(s[1].my + s[1].mh / 2, s[0].my + s[0].mh / 2, 1e-9);

	/* on the home screen the pointer goes as it always has */
	TRUE(desk_pm_move(s, 2, 0, DESK_PM_STOP, 100, 100, 10, -5, &x, &y));
	NEAR(x, 110, 1e-9);
	NEAR(y, 95, 1e-9);

	/* on the finer screen, over more pixels for the same distance */
	double k = s[0].mmpp / s[1].mmpp;
	NEAR(k, 1.2529, 1e-3);
	TRUE(desk_pm_move(s, 2, 0, DESK_PM_STOP, 4000, 800, 10, 10, &x, &y));
	NEAR(x, 4000 + 10 * k, 1e-9);
	NEAR(y, 800 + 10 * k, 1e-9);

	/* over the edge at the middle: out level, as far in as on the table */
	TRUE(desk_pm_move(s, 2, 0, DESK_PM_STOP, 3839.5, 800, 10, 0, &x, &y));
	NEAR(x, 3840 + 9.5 * k, 1e-6);
	NEAR(y, 800, 1e-6);

	/* over the edge at the top of the home screen: lower on the other
	 * than the pixels would have it, where that height is on the table */
	TRUE(desk_pm_move(s, 2, 0, DESK_PM_STOP, 3839.5, 0, 1, 0, &x, &y));
	NEAR(y, -1120 + (s[0].my - s[1].my) / s[1].mmpp, 1e-6);
	TRUE(y > -1120 + 900 && y < -1120 + 940);
	double top = y;

	/* and back from there: onto the home screen's top row */
	TRUE(desk_pm_move(s, 2, 0, DESK_PM_STOP, 3840.2, top + 0.5, -1, 0, &x, &y));
	TRUE(x < 3840 && x > 3838);
	NEAR(y, 0, 0.5);

	/* from the part of the other that has nothing beside it: it stops ... */
	TRUE(desk_pm_move(s, 2, 0, DESK_PM_STOP, 3841, -1000, -10, 0, &x, &y));
	NEAR(x, 3840, 1e-9);
	NEAR(y, -1000, 1e-9);
	/* ... and goes on along the edge */
	TRUE(desk_pm_move(s, 2, 0, DESK_PM_STOP, 3841, -1000, -10, 7, &x, &y));
	NEAR(x, 3840, 1e-9);
	NEAR(y, -1000 + 7 * k, 1e-9);
	/* or slides onto the nearest of the home screen */
	TRUE(desk_pm_move(s, 2, 0, DESK_PM_SLIDE, 3841, -1000, -10, 0, &x, &y));
	TRUE(x < 3840 && x > 3830);
	NEAR(y, 0, 1e-9);
	TRUE(desk_pm_move(s, 2, 0, DESK_PM_SLIDE, 3841, 2700, -10, 0, &x, &y));
	TRUE(x < 3840 && x > 3830);
	NEAR(y, 1600, 1e-2);

	/* at the end of all the screens it stops, slide or not */
	TRUE(desk_pm_move(s, 2, 0, DESK_PM_SLIDE, 5, 100, -20, 0, &x, &y));
	NEAR(x, 0, 1e-9);
	NEAR(y, 100, 1e-9);
	TRUE(desk_pm_move(s, 2, 0, DESK_PM_STOP, 5999.5, 100, 20, 0, &x, &y));
	NEAR(x, 6000, 1e-2);

	/* the layout says where they stand: the other set 294 px higher there,
	 * as it is on the table here, and the rows at the middle of the edge
	 * (800) go straight on -- a window over both is whole there */
	two(s);
	s[1].y = -1414;
	TRUE(desk_pm_place(s, 2, 0));
	NEAR(s[0].my + 800 * s[0].mmpp, s[1].my + (800 + 1414) * s[1].mmpp, 1e-9);
	NEAR(s[1].my, -222.6, 0.1);      /* its middle 54 mm over the other's */
	NEAR(s[1].my + s[1].mh / 2, s[0].mh / 2 - 54, 0.1);
	TRUE(desk_pm_move(s, 2, 0, DESK_PM_STOP, 3839.5, 800, 1, 0, &x, &y));
	NEAR(y, 800, 1e-6);              /* the pointer goes on in the same row there */
	TRUE(desk_pm_move(s, 2, 0, DESK_PM_STOP, 3839.5, 0, 1, 0, &x, &y));
	NEAR(y, -1414 + (s[0].my - s[1].my) / s[1].mmpp, 1e-6);

	/* measured on the table: 10 mm lower than the layout has it */
	two(s);
	s[1].offset_mm = 10;
	TRUE(desk_pm_place(s, 2, 0));
	NEAR(s[1].my + s[1].mh / 2, s[0].mh / 2 + 10, 1e-9);   /* (middles level in the layout) */

	/* a screen that does not say its size: by pixels, as without this */
	two(s);
	s[1].mmpp = 0;
	TRUE(!desk_pm_place(s, 2, 0));

	/* a point on no screen: the layout's own move */
	two(s);
	TRUE(desk_pm_place(s, 2, 0));
	TRUE(!desk_pm_move(s, 2, 0, DESK_PM_STOP, 100, 2000, 1, 1, &x, &y));

	/* to the left, under, and one against another rather than home */
	memset(s, 0, sizeof s);
	s[0] = (struct desk_pm_screen){ .x = 0, .y = 0, .w = 1000, .h = 500, .mmpp = 0.2 };
	s[1] = (struct desk_pm_screen){ .x = -2000, .y = -250, .w = 2000, .h = 1000, .mmpp = 0.1 };
	s[2] = (struct desk_pm_screen){ .x = 0, .y = 500, .w = 1000, .h = 500, .mmpp = 0.4 };
	s[3] = (struct desk_pm_screen){ .x = 1000, .y = 500, .w = 500, .h = 500, .mmpp = 0.2 };
	TRUE(desk_pm_place(s, 4, 0));
	NEAR(s[1].mx, -200, 1e-9);   /* 2000 px of 0.1 mm, its right edge at 0 */
	NEAR(s[1].my, 0, 1e-9);      /* middles level: 50 mm, 50 mm */
	NEAR(s[2].my, 100, 1e-9);    /* under home's 100 mm */
	NEAR(s[2].mx, -100, 1e-9);   /* 400 mm wide, its middle under home's */
	NEAR(s[3].mx, 300, 1e-9);    /* right of s[2], not of home */

	if (failed) {
		printf("%d wrong\n", failed);
		return 1;
	}
	printf("physmouse: all right\n");
	return 0;
}
