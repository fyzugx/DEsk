/* What a touchpad's fingers are taken to have done (src/pad.c). */

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "pad.h"

static int failed;

#define SAYS(call, want) do { \
	struct desk_touch_said said_ = (call); \
	if (said_.what != (want)) { \
		printf("line %d: said %d, not %d\n", __LINE__, said_.what, (want)); \
		failed++; \
	} \
} while (0)

int main(void)
{
	struct desk_pad p;
	memset(&p, 0, sizeof p);

	/* nothing begun: nothing said */
	SAYS(desk_pad_update(&p, 30, 0, 1.0, 0.5, 1.0), DESK_TOUCH_NOTHING);
	SAYS(desk_pad_end(&p, false, 0.6), DESK_TOUCH_NOTHING);

	/* three fingers to the right: set off once they have gone far enough, then going on, and
	 * where they began is where the pointer was */
	SAYS(desk_pad_begin(&p, DESK_PAD_SWIPE, 3, 400, 300, 1.0), DESK_TOUCH_NOTHING);
	SAYS(desk_pad_update(&p, 5, 1, 1.0, 1.01, 1.0), DESK_TOUCH_NOTHING);
	struct desk_touch_said s = desk_pad_update(&p, 12, -1, 1.0, 1.02, 1.0);
	if (s.what != DESK_TOUCH_HAND_SWIPE || s.x != 400 || s.y != 300 || s.dx != 17 || s.dy != 0
		|| s.spread != 1.0) {
		printf("set off: %d at %.0f,%.0f gone %.0f,%.0f spread %.2f\n", s.what, s.x, s.y, s.dx,
			s.dy, s.spread);
		failed++;
	}
	SAYS(desk_pad_update(&p, 20, 0, 1.0, 1.03, 1.0), DESK_TOUCH_HAND_MOVES);
	SAYS(desk_pad_update(&p, 20, 0, 1.0, 1.04, 1.0), DESK_TOUCH_HAND_MOVES);
	s = desk_pad_end(&p, false, 1.045);
	if (s.what != DESK_TOUCH_HAND_LIFTED || s.dx != 57 || s.vx < 1000.0 || fabs(s.vy) > 200.0) {
		printf("lifted on the move: %d gone %.0f going %.0f,%.0f\n", s.what, s.dx, s.vx, s.vy);
		failed++;
	}
	/* and it is over */
	SAYS(desk_pad_update(&p, 20, 0, 1.0, 1.05, 1.0), DESK_TOUCH_NOTHING);

	/* held still before they were lifted: going nowhere */
	desk_pad_begin(&p, DESK_PAD_SWIPE, 3, 0, 0, 2.0);
	desk_pad_update(&p, 0, 30, 1.0, 2.02, 1.0);
	desk_pad_update(&p, 0, 30, 1.0, 2.04, 1.0);
	s = desk_pad_end(&p, false, 2.5);
	if (s.what != DESK_TOUCH_HAND_LIFTED || s.vy != 0.0 || s.dy != 60) {
		printf("still, then lifted: %d going %.0f gone %.0f\n", s.what, s.vy, s.dy);
		failed++;
	}

	/* taken for something else on the move (another finger came): lifted, going nowhere */
	desk_pad_begin(&p, DESK_PAD_SWIPE, 3, 0, 0, 3.0);
	desk_pad_update(&p, -40, 0, 1.0, 3.01, 1.0);
	desk_pad_update(&p, -40, 0, 1.0, 3.02, 1.0);
	s = desk_pad_end(&p, true, 3.025);
	if (s.what != DESK_TOUCH_HAND_LIFTED || s.vx != 0.0) {
		printf("cancelled: %d going %.0f\n", s.what, s.vx);
		failed++;
	}

	/* not far enough to have set off: nothing, lifted or not */
	desk_pad_begin(&p, DESK_PAD_SWIPE, 4, 0, 0, 4.0);
	SAYS(desk_pad_update(&p, 3, 3, 1.0, 4.01, 1.0), DESK_TOUCH_NOTHING);
	SAYS(desk_pad_end(&p, false, 4.02), DESK_TOUCH_NOTHING);

	/* points are bigger on a bigger screen */
	desk_pad_begin(&p, DESK_PAD_SWIPE, 3, 0, 0, 5.0);
	SAYS(desk_pad_update(&p, 20, 0, 1.0, 5.01, 2.0), DESK_TOUCH_NOTHING);
	SAYS(desk_pad_update(&p, 10, 0, 1.0, 5.02, 2.0), DESK_TOUCH_HAND_SWIPE);
	desk_pad_end(&p, false, 5.03);

	/* a pinch closing up: how open it is, against as it began; and closing as it was lifted */
	desk_pad_begin(&p, DESK_PAD_PINCH, 3, 200, 200, 6.0);
	SAYS(desk_pad_update(&p, 0, 0, 0.96, 6.01, 1.0), DESK_TOUCH_NOTHING);
	s = desk_pad_update(&p, 1, 0, 0.85, 6.02, 1.0);
	if (s.what != DESK_TOUCH_HAND_GATHER || fabs(s.spread - 0.85) > 1e-9) {
		printf("closing up: %d open %.2f\n", s.what, s.spread);
		failed++;
	}
	SAYS(desk_pad_update(&p, 0, 0, 0.70, 6.03, 1.0), DESK_TOUCH_HAND_MOVES);
	s = desk_pad_end(&p, false, 6.035);
	if (s.what != DESK_TOUCH_HAND_LIFTED || fabs(s.spread - 0.70) > 1e-9 || s.vspread > -2.0) {
		printf("closed and lifted: %d open %.2f closing %.2f\n", s.what, s.spread, s.vspread);
		failed++;
	}

	/* and opening out */
	desk_pad_begin(&p, DESK_PAD_PINCH, 4, 200, 200, 7.0);
	SAYS(desk_pad_update(&p, 0, 0, 1.15, 7.02, 1.0), DESK_TOUCH_HAND_SPREAD);
	desk_pad_end(&p, false, 7.03);

	/* a swipe is never anything but as open as it began, whatever it is told */
	desk_pad_begin(&p, DESK_PAD_SWIPE, 3, 0, 0, 8.0);
	s = desk_pad_update(&p, 0, 40, 0.2, 8.01, 1.0);
	if (s.what != DESK_TOUCH_HAND_SWIPE || s.spread != 1.0) {
		printf("a swipe told it closed: %d open %.2f\n", s.what, s.spread);
		failed++;
	}
	desk_pad_end(&p, false, 8.02);

	/* a pinch told nothing of how open (or nonsense) keeps what it had */
	desk_pad_begin(&p, DESK_PAD_PINCH, 3, 0, 0, 9.0);
	desk_pad_update(&p, 0, 0, 1.3, 9.01, 1.0);
	s = desk_pad_update(&p, 0, 0, 0.0, 9.02, 1.0);
	if (s.what != DESK_TOUCH_HAND_MOVES || fabs(s.spread - 1.3) > 1e-9) {
		printf("a pinch told 0: %d open %.2f\n", s.what, s.spread);
		failed++;
	}
	desk_pad_end(&p, false, 9.03);

	if (failed) {
		printf("%d wrong\n", failed);
	}
	return failed ? 1 : 0;
}
