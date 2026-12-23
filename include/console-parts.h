#ifndef DESK_CONSOLE_PARTS_H
#define DESK_CONSOLE_PARTS_H

/* The Control Panel's tower, its parts put where you like (2026-12-13).
 *
 * The six on the tower -- the tube, the battery's meter and the line's, the volume knob, the lamp's
 * fader and the screen's -- each stand where shell.conf puts them (console_at.<name> = across up),
 * in the tower's own measure: across from its middle, and up it from its middle, as draw.c's
 * cc_build lays the set out. Shared by the desk (draw.c, which builds the set and will not build
 * one whose parts run into each other) and the blueprint (which shows where one will not go), so
 * the two agree to the hundredth. Header only. */

#include <math.h>
#include <stdbool.h>

enum {
	DESK_CCT_TUBE = 0,
	DESK_CCT_BATTERY,
	DESK_CCT_LINE,
	DESK_CCT_VOLUME,
	DESK_CCT_LAMP,
	DESK_CCT_SCREEN,
	DESK_CCT_COUNT,
};

static const char *const DESK_CCT_NAMES[DESK_CCT_COUNT] = { "tube", "battery", "line", "volume",
	"lamp", "screen" };

/* where each was made, with the guarded set at the right (draw.c CC_MADE) */
static const double DESK_CCT_MADE[DESK_CCT_COUNT][2] = {
	{ -2.95, 0.00 }, { -0.66, 0.70 }, { -0.66, -0.70 }, { 1.40, 0.00 }, { 3.32, 0.66 },
	{ 3.32, -0.66 },
};

/* What each covers of the tower, about its middle: across, from u0 to u1, and up, from s0 to s1;
 * or, r > 0, a ring that wide (the tube's brass bezel). The words under the knob and the faders
 * are theirs too. */
struct desk_cct_box {
	double u0, u1, s0, s1, r;
};
static const struct desk_cct_box DESK_CCT_BOX[DESK_CCT_COUNT] = {
	{ -1.35, 1.35, -1.35, 1.35, 1.35 },   /* the tube, in its bezel */
	{ -0.76, 0.76, -0.53, 0.53, 0.0 },    /* the meters, in their brass boxes */
	{ -0.76, 0.76, -0.53, 0.53, 0.0 },
	{ -0.92, 0.92, -1.18, 0.95, 0.0 },    /* the knob's skirt and scale, VOLUME under it */
	{ -0.94, 0.94, -0.62, 0.32, 0.0 },    /* a fader's plate, its word under it */
	{ -0.94, 0.94, -0.62, 0.32, 0.0 },
};

/* the tower: as far across and up as a part may come (the tube's bezel, made, comes to 4.30 of the
 * cheek's 4.33); what one may not come nearer than to another, and to the aerial's foot. The brass
 * strip between the halves is no bar: where something has been put across its line, the tower has
 * none (desk_cct_strip_clear) -- the tube would go into the narrower half with nothing else
 * otherwise. */
#define DESK_CCT_ACROSS 4.31
#define DESK_CCT_UP 1.41
#define DESK_CCT_GAP 0.04
#define DESK_CCT_STRIP 0.30        /* the strip's place, right of the middle as made */
#define DESK_CCT_ANT_U 4.10        /* the aerial's foot, over the lamp's fader as made */
#define DESK_CCT_ANT_S 1.22
#define DESK_CCT_ANT_R 0.18
#define DESK_CCT_STEP 0.05         /* the blueprint puts them down to this */

/* Where each stands with the guarded set at the left, and nobody having moved them: what was made at
 * the right as in a glass, what was made at the left moved across (draw.c cc_build). */
static inline void desk_cct_home(int part, bool lid_left, double *u, double *s)
{
	double mu = DESK_CCT_MADE[part][0];
	*u = lid_left ? (mu > DESK_CCT_STRIP ? -mu : mu + 4.03) : mu;
	*s = DESK_CCT_MADE[part][1];
}

/* (2026-12-13)
 * A part made another size covers its box that many times over, about its middle: z is how big, in
 * the set's own measure (draw.c cc_build: what it is made, over the set's own size when that is
 * bigger than it was made). NULL for all of them as made. */
static inline struct desk_cct_box desk_cct_sized(struct desk_cct_box b, double z)
{
	b.u0 *= z;
	b.u1 *= z;
	b.s0 *= z;
	b.s1 *= z;
	b.r *= z;
	return b;
}

static inline double desk_cct_z(const double *z, int i)
{
	return z ? z[i] : 1.0;
}

/* how near a point is to a part's box (0 inside it) */
static inline double desk_cct_dist(const struct desk_cct_box *b, double cu, double cs, double u,
	double s)
{
	if (b->r > 0.0) {
		return fmax(0.0, hypot(u - cu, s - cs) - b->r);
	}
	double du = fmax(fmax(cu + b->u0 - u, u - (cu + b->u1)), 0.0);
	double ds = fmax(fmax(cs + b->s0 - s, s - (cs + b->s1)), 0.0);
	return hypot(du, ds);
}

/* how near two parts come (0 or less: they overlap) */
static inline double desk_cct_between_box(const struct desk_cct_box *A, double au, double as,
	const struct desk_cct_box *B, double bu, double bs)
{
	if (A->r > 0.0 && B->r > 0.0) {
		return hypot(au - bu, as - bs) - A->r - B->r;
	}
	if (A->r > 0.0 || B->r > 0.0) {
		/* the ring against the box: the nearest point of the box to its middle */
		const struct desk_cct_box *R = A->r > 0.0 ? A : B, *X = A->r > 0.0 ? B : A;
		double ru = A->r > 0.0 ? au : bu, rs = A->r > 0.0 ? as : bs;
		double xu = A->r > 0.0 ? bu : au, xs = A->r > 0.0 ? bs : as;
		double nu = fmin(fmax(ru, xu + X->u0), xu + X->u1);
		double ns = fmin(fmax(rs, xs + X->s0), xs + X->s1);
		double d = hypot(ru - nu, rs - ns);
		return d - R->r;
	}
	double du = fmax(au + A->u0 - (bu + B->u1), bu + B->u0 - (au + A->u1));
	double ds = fmax(as + A->s0 - (bs + B->s1), bs + B->s0 - (as + A->s1));
	if (du < 0.0 && ds < 0.0) {
		return fmax(du, ds);
	}
	return hypot(fmax(du, 0.0), fmax(ds, 0.0));
}

/* Does part i fit where it is, with the others where they are, each as big as z has it: on the
 * tower, clear of the aerial's foot (as in a glass with the guarded set at the left), and of each
 * other part. */
static inline bool desk_cct_fits_one(int i, const double u[DESK_CCT_COUNT],
	const double s[DESK_CCT_COUNT], const double *z, bool lid_left)
{
	struct desk_cct_box b = desk_cct_sized(DESK_CCT_BOX[i], desk_cct_z(z, i));
	if (u[i] + b.u0 < -DESK_CCT_ACROSS || u[i] + b.u1 > DESK_CCT_ACROSS
		|| s[i] + b.s0 < -DESK_CCT_UP || s[i] + b.s1 > DESK_CCT_UP) {
		return false;
	}
	double au = lid_left ? -DESK_CCT_ANT_U : DESK_CCT_ANT_U;
	if (desk_cct_dist(&b, u[i], s[i], au, DESK_CCT_ANT_S) < DESK_CCT_ANT_R + DESK_CCT_GAP) {
		return false;
	}
	for (int k = 0; k < DESK_CCT_COUNT; k++) {
		struct desk_cct_box o = desk_cct_sized(DESK_CCT_BOX[k], desk_cct_z(z, k));
		if (k != i && desk_cct_between_box(&b, u[i], s[i], &o, u[k], s[k]) < DESK_CCT_GAP) {
			return false;
		}
	}
	return true;
}

/* Is the strip's line (at the left of the middle with the guarded set at the left) clear of every
 * part: if not, the tower is made without it. (The tube, as made with the guarded set at the left,
 * stands proud just over its edge, as it always did: the line itself is what counts.) */
static inline bool desk_cct_strip_clear(const double u[DESK_CCT_COUNT],
	const double s[DESK_CCT_COUNT], const double *z, bool lid_left)
{
	double strip = lid_left ? -DESK_CCT_STRIP : DESK_CCT_STRIP;
	(void)s;
	for (int i = 0; i < DESK_CCT_COUNT; i++) {
		struct desk_cct_box b = desk_cct_sized(DESK_CCT_BOX[i], desk_cct_z(z, i));
		if (b.r > 0.0 ? fabs(u[i] - strip) < b.r : u[i] + b.u1 > strip && u[i] + b.u0 < strip) {
			return false;
		}
	}
	return true;
}

static inline bool desk_cct_fits(const double u[DESK_CCT_COUNT], const double s[DESK_CCT_COUNT],
	const double *z, bool lid_left)
{
	for (int i = 0; i < DESK_CCT_COUNT; i++) {
		if (!desk_cct_fits_one(i, u, s, z, lid_left)) {
			return false;
		}
	}
	return true;
}

/* ---- the panel ----
 *
 * And the five on the panel below the tower (2026-12-13): the guarded set -- the lid, and the lock beside it with its key and the
 * set's lamp under that -- across the panel only, for the lid runs its height; the two switches'
 * places, with whatever is in them; LOCK; SLEEP. Each where shell.conf puts it (console_at.<name> =
 * across up, the lid's across alone), in the panel's own measure: across from its middle, up it
 * from its middle -- the guarded set by the lid's middle. */
enum {
	DESK_CCN_LID = 0,
	DESK_CCN_LEFT,     /* the left switch's place (console_left), and the right's */
	DESK_CCN_RIGHT,
	DESK_CCN_LOCK,
	DESK_CCN_SLEEP,
	DESK_CCN_COUNT,
};

static const char *const DESK_CCN_NAMES[DESK_CCN_COUNT] = { "lid", "left", "right", "lock",
	"sleep" };

/* where each was made, with the guarded set at the right (draw.c CC_MADE) */
static const double DESK_CCN_MADE[DESK_CCN_COUNT][2] = {
	{ 1.89, 0.135 }, { -3.05, 0.74 }, { -1.15, 0.74 }, { -3.05, -1.00 }, { -1.15, -1.00 },
};

/* What each covers of the panel, about its middle: a switch's place, the widest and tallest of the
 * parts that go in one (the wireless lever's), from the word printed under it to its pilot lamp's
 * ring; LOCK's and SLEEP's rings, the word cut in round the bottom of each. The guarded set, from
 * the lid's edge (the well it shuts into) to the lock's barrel, at the right of it -- the left,
 * with the set put the other way round -- and the height of the panel, which it runs. */
static const struct desk_cct_box DESK_CCN_BOX[DESK_CCN_COUNT] = {
	{ -1.55, 2.21, -1.90, 1.90, 0.0 },
	{ -0.74, 0.74, -0.80, 0.73, 0.0 },
	{ -0.74, 0.74, -0.80, 0.73, 0.0 },
	{ -0.40, 0.40, -0.40, 0.40, 0.0 },
	{ -0.40, 0.40, -0.40, 0.40, 0.0 },
};

/* and of that, what stands up off the panel: a switch's plate, its lever and its lamp (the word is
 * only printed); a ring and its cap */
static const double DESK_CCN_STANDS[DESK_CCN_COUNT][2] = {
	{ 0.0, 0.0 }, { -0.60, 0.73 }, { -0.60, 0.73 }, { -0.40, 0.40 }, { -0.40, 0.40 },
};

/* The panel: as far across as a part may come (the cheeks), down it (the pilot lenses along the
 * lip) and up it (the brass bar along the top). And where the desk's far edge cuts it, the set put
 * away (draw.c cc_stow_for): it comes up the panel as the screen gets squarer, and a fitting it
 * went through would stand half of itself on the edge -- the volume knob's skirt did once, like a
 * rising sun -- so what stands up is either all in front of it, where the desk sees it (LOCK and
 * SLEEP are), up to SEEN, or all behind it on any screen, from HID (the switches are); what is
 * printed is flat, and may go anywhere. The brass strip between the halves goes down the panel to
 * STRIP_S0: where something stands across its line, the panel has none either. */
#define DESK_CCN_ACROSS 4.31
#define DESK_CCN_LIP (-1.41)
#define DESK_CCN_TOP 1.62
#define DESK_CCN_SEEN (-0.60)
#define DESK_CCN_HID 0.14
#define DESK_CCN_STRIP_S0 (-0.45)
#define DESK_CCN_STRIP_S1 1.66

/* Where each stands nobody having moved it: with the guarded set at the left, what was made at the
 * right as in a glass, what was made at the left moved across (draw.c cc_build) */
static inline void desk_ccn_home(int part, bool lid_left, double *u, double *s)
{
	double mu = DESK_CCN_MADE[part][0];
	*u = lid_left ? (mu > DESK_CCT_STRIP ? -mu : mu + 4.03) : mu;
	*s = DESK_CCN_MADE[part][1];
}

/* what one covers, where it is (the guarded set's lock at its left, put the other way round), as big
 * as z has it (the guarded set is the set's own, as big as the set) */
static inline struct desk_cct_box desk_ccn_box(int part, bool lid_left, const double *z)
{
	struct desk_cct_box b = DESK_CCN_BOX[part];
	if (part == DESK_CCN_LID && lid_left) {
		double u0 = b.u0;
		b.u0 = -b.u1;
		b.u1 = -u0;
	}
	return part == DESK_CCN_LID ? b : desk_cct_sized(b, desk_cct_z(z, part));
}

/* how near two of the panel's come (0 or less: they overlap) */
static inline double desk_ccn_between(int a, double au, double as, int b, double bu, double bs,
	const double *z, bool lid_left)
{
	struct desk_cct_box A = desk_ccn_box(a, lid_left, z), B = desk_ccn_box(b, lid_left, z);
	double du = fmax(au + A.u0 - (bu + B.u1), bu + B.u0 - (au + A.u1));
	double ds = fmax(as + A.s0 - (bs + B.s1), bs + B.s0 - (as + A.s1));
	if (du < 0.0 && ds < 0.0) {
		return fmax(du, ds);
	}
	return hypot(fmax(du, 0.0), fmax(ds, 0.0));
}

/* Does part i fit where it is, with the others where they are: on the panel; what stands of it in
 * front of the desk's edge or behind it; clear of the rest. (The guarded set goes across only: its
 * height is the panel's, and it is not asked about.) */
static inline bool desk_ccn_fits_one(int i, const double u[DESK_CCN_COUNT],
	const double s[DESK_CCN_COUNT], const double *z, bool lid_left)
{
	struct desk_cct_box b = desk_ccn_box(i, lid_left, z);
	if (u[i] + b.u0 < -DESK_CCN_ACROSS || u[i] + b.u1 > DESK_CCN_ACROSS) {
		return false;
	}
	if (i == DESK_CCN_LID) {
		if (fabs(s[i] - DESK_CCN_MADE[DESK_CCN_LID][1]) > 1e-6) {
			return false;
		}
	} else {
		if (s[i] + b.s0 < DESK_CCN_LIP - 1e-6 || s[i] + b.s1 > DESK_CCN_TOP + 1e-6) {
			return false;
		}
		double zi = desk_cct_z(z, i);
		double a0 = s[i] + DESK_CCN_STANDS[i][0] * zi, a1 = s[i] + DESK_CCN_STANDS[i][1] * zi;
		if (a1 > DESK_CCN_SEEN + 1e-6 && a0 < DESK_CCN_HID - 1e-6) {
			return false;
		}
	}
	for (int k = 0; k < DESK_CCN_COUNT; k++) {
		if (k != i && desk_ccn_between(i, u[i], s[i], k, u[k], s[k], z, lid_left) < DESK_CCT_GAP) {
			return false;
		}
	}
	return true;
}

static inline bool desk_ccn_fits(const double u[DESK_CCN_COUNT], const double s[DESK_CCN_COUNT],
	const double *z, bool lid_left)
{
	for (int i = 0; i < DESK_CCN_COUNT; i++) {
		if (!desk_ccn_fits_one(i, u, s, z, lid_left)) {
			return false;
		}
	}
	return true;
}

/* Is the strip's line on the panel clear of all five: if not, the panel is made without it. */
static inline bool desk_ccn_strip_clear(const double u[DESK_CCN_COUNT],
	const double s[DESK_CCN_COUNT], const double *z, bool lid_left)
{
	double strip = lid_left ? -DESK_CCT_STRIP : DESK_CCT_STRIP;
	for (int i = 0; i < DESK_CCN_COUNT; i++) {
		struct desk_cct_box b = desk_ccn_box(i, lid_left, z);
		if (u[i] + b.u1 > strip && u[i] + b.u0 < strip
			&& (i == DESK_CCN_LID || (s[i] + b.s1 > DESK_CCN_STRIP_S0 && s[i] + b.s0 < DESK_CCN_STRIP_S1))) {
			return false;
		}
	}
	return true;
}

/* ---- the tower's parts on the panel ----
 *
 * (2026-12-13) Any of the tower's six may be put
 * on the panel instead (draw.c builds it on the panel's face; console_at.<name> = across up panel):
 * on, those that are (1 << DESK_CCT_*). One there keeps to the panel's bounds, stands wholly in front
 * of the desk's edge or wholly behind it -- all of it stands up off the panel: the bezel, the meters'
 * boxes, the knob, a fader's plate (their words with them, near enough) -- and clear of the panel's
 * five and of the others put there; on the tower, the rest keep clear only of each other. */

/* the tower's fit, but for those put on the panel */
static inline bool desk_cct_fits_on(const double u[DESK_CCT_COUNT], const double s[DESK_CCT_COUNT],
	const double *z, bool lid_left, unsigned on)
{
	if (!on) {
		return desk_cct_fits(u, s, z, lid_left);
	}
	/* (those on the panel moved well out of the tower's way, and out of each other's) */
	double tu[DESK_CCT_COUNT], ts[DESK_CCT_COUNT];
	for (int k = 0; k < DESK_CCT_COUNT; k++) {
		tu[k] = (on >> k) & 1u ? 100.0 + 10.0 * k : u[k];
		ts[k] = (on >> k) & 1u ? 100.0 : s[k];
	}
	for (int i = 0; i < DESK_CCT_COUNT; i++) {
		if (!((on >> i) & 1u) && !desk_cct_fits_one(i, tu, ts, z, lid_left)) {
			return false;
		}
	}
	return true;
}

/* does tower part i, put on the panel (pu, ps the panel's five; on the others put there too), fit
 * there */
static inline bool desk_cct_fits_panel_one(int i, const double u[DESK_CCT_COUNT],
	const double s[DESK_CCT_COUNT], const double *z, unsigned on, const double pu[5],
	const double ps[5], const double *pz, bool lid_left)
{
	struct desk_cct_box b = desk_cct_sized(DESK_CCT_BOX[i], desk_cct_z(z, i));
	if (u[i] + b.u0 < -DESK_CCN_ACROSS - 1e-6 || u[i] + b.u1 > DESK_CCN_ACROSS + 1e-6
		|| s[i] + b.s0 < DESK_CCN_LIP - 1e-6 || s[i] + b.s1 > DESK_CCN_TOP + 1e-6) {
		return false;
	}
	double r = b.r > 0.0 ? b.r : 0.0;
	double a0 = r > 0.0 ? s[i] - r : s[i] + b.s0, a1 = r > 0.0 ? s[i] + r : s[i] + b.s1;
	if (a1 > DESK_CCN_SEEN + 1e-6 && a0 < DESK_CCN_HID - 1e-6) {
		return false;
	}
	for (int k = 0; k < DESK_CCN_COUNT; k++) {
		struct desk_cct_box o = desk_ccn_box(k, lid_left, pz);
		if (desk_cct_between_box(&b, u[i], s[i], &o, pu[k], ps[k]) < DESK_CCT_GAP) {
			return false;
		}
	}
	for (int k = 0; k < DESK_CCT_COUNT; k++) {
		if (k == i || !((on >> k) & 1u)) {
			continue;
		}
		struct desk_cct_box o = desk_cct_sized(DESK_CCT_BOX[k], desk_cct_z(z, k));
		if (desk_cct_between_box(&b, u[i], s[i], &o, u[k], s[k]) < DESK_CCT_GAP) {
			return false;
		}
	}
	return true;
}

static inline bool desk_cct_fits_panel(const double u[DESK_CCT_COUNT], const double s[DESK_CCT_COUNT],
	const double *z, unsigned on, const double pu[5], const double ps[5], const double *pz, bool lid_left)
{
	for (int i = 0; i < DESK_CCT_COUNT; i++) {
		if ((on >> i) & 1u && !desk_cct_fits_panel_one(i, u, s, z, on, pu, ps, pz, lid_left)) {
			return false;
		}
	}
	return true;
}

/* the strips' lines with the tower's parts where they are: the tower's clear of those on it, the
 * panel's of those put on it (down to where it stops) */
static inline bool desk_cct_strip_clear_on(const double u[DESK_CCT_COUNT], const double s[DESK_CCT_COUNT],
	const double *z, bool lid_left, unsigned on, bool panel)
{
	double strip = lid_left ? -DESK_CCT_STRIP : DESK_CCT_STRIP;
	for (int i = 0; i < DESK_CCT_COUNT; i++) {
		if ((((on >> i) & 1u) != 0) != panel) {
			continue;
		}
		struct desk_cct_box b = desk_cct_sized(DESK_CCT_BOX[i], desk_cct_z(z, i));
		bool across = b.r > 0.0 ? fabs(u[i] - strip) < b.r : u[i] + b.u1 > strip && u[i] + b.u0 < strip;
		double lo = b.r > 0.0 ? s[i] - b.r : s[i] + b.s0, hi = b.r > 0.0 ? s[i] + b.r : s[i] + b.s1;
		if (across && (!panel || (hi > DESK_CCN_STRIP_S0 && lo < DESK_CCN_STRIP_S1))) {
			return false;
		}
	}
	return true;
}

/* ---- how big each is made ----
 *
 * Each of these as big as shell.conf has it (console_scale.<name> = how many times): the tower's six,
 * the panel's but the guarded set (the switches' places, with whatever is in them, LOCK, SLEEP), and
 * the twelve buttons that go in and on the lid, each with its own wherever it is put. The set made
 * bigger is that much more room for them, as big as they were (draw.c cc_build); made smaller, all
 * of it is smaller, for they would not go in it else. */
enum {
	DESK_CCZ_TOWER = 0,                         /* DESK_CCT_* */
	DESK_CCZ_PANEL = DESK_CCT_COUNT,            /* DESK_CCN_LEFT .. DESK_CCN_SLEEP */
	DESK_CCZ_BUTTONS = DESK_CCZ_PANEL + 4,      /* draw.c CC_BUTTONS' order */
	DESK_CCZ_COUNT = DESK_CCZ_BUTTONS + 12,
};

static const char *const DESK_CCZ_NAMES[DESK_CCZ_COUNT] = { "tube", "battery", "line", "volume",
	"lamp", "screen", "left", "right", "lock", "sleep", "airplane", "power_save", "night", "display",
	"shut_down", "restart", "log_out", "suspend", "custom1", "custom2", "custom3", "custom4" };

#define DESK_CCZ_MIN 0.60
#define DESK_CCZ_MAX 1.60
#define DESK_CCZ_STEP 0.05

/* A button in and on the lid is in one of its eight places -- two rows of two on it, and the same
 * under it -- and as big as its row has room for. The front row is where it was made, as far down the
 * lid as it goes, and its rings no wider than they were made: any wider and they would stand across
 * the desk's far edge with the set put away (as LOCK's and SLEEP's would). The back row, behind that
 * edge on any screen, comes down the lid as far as its widest ring needs from the lid's back edge,
 * and takes rings as wide as its column has room for, to the lid's side. In the set's own measure. */
#define DESK_CCZ_LID_RING 0.45      /* draw.c CC_LB_RING: a button's ring as made */
#define DESK_CCZ_LID_BACK 1.07      /* the back row as made: its rings' tops at 1.52 */
#define DESK_CCZ_LID_TOP 1.52       /* (the lid's back edge, 1.57, less a little) */
#define DESK_CCZ_LID_SIDE 0.685     /* a column is 0.735 in from the lid's side */

/* where the back row is, its widest ring that: as made, where it was made */
static inline double desk_ccz_back_row(double ring)
{
	return ring > DESK_CCZ_LID_RING + 1e-9 ? DESK_CCZ_LID_TOP - ring : DESK_CCZ_LID_BACK;
}

/* does a ring that wide go in one of the places of the back row, or of the front */
static inline bool desk_ccz_lid_fits(double ring, bool back)
{
	return ring <= (back ? DESK_CCZ_LID_SIDE : DESK_CCZ_LID_RING) + 1e-6;
}

#endif
