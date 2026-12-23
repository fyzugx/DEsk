/* shelf-row.h -- the row along the bookcase's upper board (2026-12-13): ten things -- the eight binders in their order, the
 * favourites' slimmer one and the book of every program, the two of them wherever they are put --
 * each bay's five packed out from the centre stile as they were made: a breath between a binder
 * and the next, less against one of the two slim ones, and the first two from the left leaning
 * on each other unless the first is the book. One rule for the desk (draw.c, which lays the row
 * as made from its own table) and the blueprint (which draws it). Header-only. */
#ifndef DESK_SHELF_ROW_H
#define DESK_SHELF_ROW_H

#define DESK_ROW_N 10
/* what stands at a place in the row: one of the binders (their places 0..7 in their own order), or
 * one of these */
#define DESK_ROW_FAV 8
#define DESK_ROW_BOOK 9
#define DESK_ROW_FAV_MADE 0
#define DESK_ROW_BOOK_MADE 9
/* half widths: a binder, the favourites', the book */
#define DESK_ROW_BINDER_HW 1.65
#define DESK_ROW_FAV_HW 1.10
#define DESK_ROW_BOOK_HW 1.05
#define DESK_ROW_STILE 0.75      /* where the first either side of the centre stile starts */
#define DESK_ROW_GAP 0.30        /* between two binders */
#define DESK_ROW_GAP_SLIM 0.12   /* against a slim one */
#define DESK_ROW_LEAN (-0.055)   /* the first two from the left, leaning left */

/* what stands at each place in the row, the favourites at fav_at and the book at book_at (0..9,
 * not the same) */
static inline void desk_row_what(int fav_at, int book_at, int what[DESK_ROW_N])
{
	for (int p = 0, r = 0; p < DESK_ROW_N; p++) {
		what[p] = p == fav_at ? DESK_ROW_FAV : p == book_at ? DESK_ROW_BOOK : r++;
	}
}

static inline double desk_row_hw(int what)
{
	return what == DESK_ROW_FAV ? DESK_ROW_FAV_HW : what == DESK_ROW_BOOK ? DESK_ROW_BOOK_HW
		: DESK_ROW_BINDER_HW;
}

static inline double desk_row_gap(int a, int b)
{
	return a < DESK_ROW_FAV && b < DESK_ROW_FAV ? DESK_ROW_GAP : DESK_ROW_GAP_SLIM;
}

/* each place's middle across (x, room units) and its lean (radians, + to the right); the outer
 * sides of the two ends, left and right (ends[2]) */
static inline void desk_row_lay(int fav_at, int book_at, double x[DESK_ROW_N], double lean[DESK_ROW_N],
	double ends[2])
{
	int what[DESK_ROW_N];
	desk_row_what(fav_at, book_at, what);
	double edge = -DESK_ROW_STILE;
	for (int p = DESK_ROW_N / 2 - 1; p >= 0; p--) {
		double hw = desk_row_hw(what[p]);
		x[p] = edge - hw;
		edge = x[p] - hw - (p > 0 ? desk_row_gap(what[p], what[p - 1]) : 0.0);
	}
	ends[0] = edge;
	edge = DESK_ROW_STILE;
	for (int p = DESK_ROW_N / 2; p < DESK_ROW_N; p++) {
		double hw = desk_row_hw(what[p]);
		x[p] = edge + hw;
		edge = x[p] + hw + (p < DESK_ROW_N - 1 ? desk_row_gap(what[p], what[p + 1]) : 0.0);
	}
	ends[1] = edge;
	for (int p = 0; p < DESK_ROW_N; p++) {
		lean[p] = 0.0;
	}
	if (what[0] != DESK_ROW_BOOK) {
		lean[0] = DESK_ROW_LEAN;
		if (what[1] != DESK_ROW_BOOK) {
			lean[1] = DESK_ROW_LEAN;
		}
	}
}

/* a row as shell.conf writes it (shelf_order) is the eight binders' order and, when either slim one
 * is not where it was made, where each is: these read and write the two as one number */
static inline unsigned desk_row_ends(int fav_at, int book_at)
{
	return (unsigned)fav_at | (unsigned)book_at << 4;
}

#endif
