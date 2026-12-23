/* desk-blueprint: the room's layout on a blueprint (2026-12-11).
 *
 * Opened from Shell Settings (LAYOUT, Open the blueprint), its sheets of
 * blueprint paper are put down over the desk, one on another, a tab standing
 * up from each: the back of the
 * desk seen from in front, the wall to the right with the game space's TV,
 * the desk top from above. On the right, the parts: the TV, the mat and its
 * size, how many desks. What is changed is marked in red pencil; signed in
 * its title block, it is written to shell.conf and the desk is made so
 * (the desk reads shell.conf again when it changes). Esc takes it up with
 * nothing changed -- rolled up toward the hand, and taken (2026-12-15).
 *
 * A program of its own, on libwayland's client half; the desk lays it on
 * the desk as a thing of its own (thing-blueprint.c), not on paper. */
#define _GNU_SOURCE
#include "compat.h"
#include "desk.h"
#include "fonts.h"
#include "i18n.h"
#include "lettering.h"
#include "lock.h"
#include "sound.h"
#include "console-parts.h"
#include "clock-parts.h"
#include "shelf-row.h"

#include <cairo.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <linux/input-event-codes.h>
#include <math.h>
#include <pango/pangocairo.h>
#include <poll.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <wayland-client.h>
#include <xkbcommon/xkbcommon.h>
#include <xkbcommon/xkbcommon-compose.h>

#include "xdg-shell-client-protocol.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* the sheet's own measure: everything is drawn in it and scaled to the window */
#define VW 1360.0
#define VH 836.0
#define SHEET_M 26.0         /* above and below the sheet, together (the sheet's top edge half of it down) */
/* (the sheet in the middle of the window, with room round it for the pile's edges, its shadows, the
 * sheet lifted) */
#define PAD 26.0

static const char *const TV_VALS[] = { "flat", "tube", "cabinet" };
static const char *const TV_WORDS[] = { "Flat", "Tube", "Cabinet" };
#define N_TV 3
static const char *const MAT_VALS[] = { "none", "green", "navy", "burgundy", "charcoal", "cream", "leather",
	"linoleum", "photo", "clear" };
static const char *const MAT_WORDS[] = { "None", "Green", "Navy", "Burgundy", "Charcoal", "Cream", "Leather",
	"Linoleum", "Photo", "Clear" };
#define N_MAT 10
static const char *const MATSZ_VALS[] = { "small", "medium", "large", "full" };
static const char *const MATSZ_WORDS[] = { "Small", "Medium", "Large", "Full" };
#define N_MATSZ 4

/* The bookcase (2026-12-13): the eight binders in their order along the row and what
 * each (and the favourites) is bound in; the lower board's three, left to right. As shell.conf says
 * them (shelf_order, shelf_cover.<shelf>, shelf_things) and draw.c lays them (SHELF_BINDERS). */
#define N_SHELF 8
static const char *const SHELF_VALS[N_SHELF + 1] = { "development", "internet", "office", "graphics", "media",
	"games", "utilities", "system", "favourites" };
static const char *const SHELF_WORDS[N_SHELF + 1] = { "shelf|Development", "shelf|Internet", "shelf|Office",
	"shelf|Graphics", "shelf|Media", "shelf|Games", "shelf|Utilities", "shelf|System", "shelf|Favorites" };
#define N_COVER 10
static const char *const COVER_VALS[N_COVER] = { "oxblood", "green", "mustard", "navy", "black", "tan", "grey",
	"plum", "blue", "red" };
static const char *const COVER_WORDS[N_COVER] = { "cover|Oxblood", "cover|Green", "cover|Mustard", "cover|Navy",
	"cover|Black", "cover|Tan", "cover|Grey", "cover|Plum", "cover|Blue", "cover|Red" };
/* (as the binders look held up to the light: a chip of each on the sheet) */
static const double COVER_RGB[N_COVER][3] = { { 0.34, 0.12, 0.095 }, { 0.13, 0.19, 0.13 }, { 0.55, 0.39, 0.12 },
	{ 0.09, 0.11, 0.21 }, { 0.08, 0.075, 0.07 }, { 0.58, 0.36, 0.18 }, { 0.27, 0.27, 0.26 }, { 0.31, 0.12, 0.20 },
	{ 0.11, 0.20, 0.40 }, { 0.58, 0.12, 0.08 } };
/* each binder's cover as it was made: the A places oxblood, the B green, the favourites mustard */
static int cover_made(int shelf)
{
	return shelf == N_SHELF ? 2 : shelf & 1;
}
/* each binder's size by its place among the binders (draw.c SHELF_BINDERS: half widths, heights,
 * room units), the favourites' slimmer one last; where they stand along the row: shelf-row.h */
static const double BOOK_HW[N_SHELF + 1] = { 1.65, 1.65, 1.65, 1.65, 1.65, 1.65, 1.65, 1.65, 1.10 };
static const double BOOK_H[N_SHELF + 1] = { 9.40, 9.05, 9.55, 9.20, 9.45, 9.10, 9.50, 9.25, 9.30 };
/* what can stand on the lower board (draw.c DESK_LOWER_*), and its six places, left to right: the
 * left end of the left bay, where the memo pad, the calendar and the clock were made to stand, the
 * right bay's middle and its right end */
/* (and since 12/17, three photo frames, each with a photo of its own: desk.h DESK_FRAMES) */
enum { THING_MEMO, THING_CAL, THING_CLOCK, THING_PLANT, THING_FRAME, THING_GLASS, THING_FRAME2, THING_FRAME3,
	THING_N };
static const char *const THING_VALS[THING_N] = { "memo", "calendar", "clock", "plant", "frame", "hourglass",
	"frame2", "frame3" };
static const char *const THING_WORDS[THING_N] = { "Memo pad", "Calendar", "Clock", "Pot plant", "Photo frame",
	"Hourglass", "Photo frame 2", "Photo frame 3" };
static const double THING_HW[THING_N] = { 2.30, 2.95, 2.35, 1.95, 1.90, 1.30, 1.90, 1.90 };   /* each one's half width */
#define N_PLACE 6
/* (and since 12/13, the right bay's middle and its right
 * end: draw.c shelf_place_x) */
static const double PLACE_X[N_PLACE] = { -16.6, -11.40, -4.40, 4.60, 11.60, 16.6 };

/* The Control Panel (2026-12-13): which side its lid is, what is in its two switches'
 * places, the four on the lid and the four under it read left to right with the top row first, and
 * how big it is made. As shell.conf says them (console_*) and draw.c builds it (cc_build). */
#define N_CCPART 8
static const char *const CCPART_VALS[N_CCPART] = { "none", "wireless", "bluetooth", "keep_awake", "performance",
	"switchboard", "custom1", "custom2" };
static const char *const CCPART_WORDS[N_CCPART] = { "Nothing", "WIRELESS", "BLUETOOTH", "KEEP AWAKE", "PERFORMANCE",
	"SWITCHBOARD", "Your switch 1", "Your switch 2" };
#define CCPART_OWN 6   /* the first of the user's own toggles */
/* (2026-12-13) The buttons that go in the guarded set's eight places, the four on the lid and the four under it:
 * the four made on it, the four made under it, and the user's own four -- any of them anywhere, but the
 * three that end the session, which the lid and its key are there to guard, under it only. */
#define N_CCBTN 12
#define CCBTN_OWN 8
#define CCBTN_GUARDED(b) ((b) >= 4 && (b) <= 6)
static const char *const CCBTN_VALS[N_CCBTN] = { "airplane", "power_save", "night", "display", "shut_down", "restart",
	"log_out", "suspend", "custom1", "custom2", "custom3", "custom4" };
static const char *const CCBTN_WORDS[N_CCBTN] = { "AIRPLANE", "POWER SAVE", "NIGHT", "DISPLAY", "SHUT DOWN", "RESTART",
	"LOG OUT", "SUSPEND", "Your button 1", "Your button 2", "Your button 3", "Your button 4" };
/* (the colour each cap is cast in: draw.c cc_btn_mid) */
static const double CC_AMBER[3] = { 1.0, 0.70, 0.25 }, CC_GREEN[3] = { 0.40, 1.0, 0.50 },
	CC_BLUE[3] = { 0.40, 0.62, 1.0 }, CC_WHITE[3] = { 0.94, 0.94, 0.90 }, CC_REDCAP[3] = { 1.0, 0.32, 0.22 };
static const double *const CCBTN_RGB[CCBTN_OWN] = { CC_AMBER, CC_GREEN, CC_BLUE, CC_WHITE, CC_REDCAP, CC_AMBER,
	CC_GREEN, CC_BLUE };
/* the glass the user's own are cast in (desk.h DESK_CCL_*) */
static const double *const CCL_RGB[DESK_CCL_COUNT] = { CC_WHITE, CC_AMBER, CC_GREEN, CC_BLUE, CC_REDCAP };
static const char *const CCL_WORDS[DESK_CCL_COUNT] = { "Opal", "Amber", "Green", "Blue", "Red" };
/* what one of the user's own buttons may be: one of the desk's own keys (as shell.conf names them,
 * shortcuts.c), or a command */
#define N_DESKKEY 17
static const char *const DESKKEY_VALS[N_DESKKEY] = { "terminal", "bookcase", "drawer", "post_box", "clipboard",
	"camera", "settings", "screens", "lock", "game_space", "desk_1", "desk_2", "desk_3", "desk_4", "desk_previous",
	"desk_next", "quiet" };
static const char *const DESKKEY_WORDS[N_DESKKEY] = { "Terminal", "ALL APPS", "Drawer", "Post box", "Clipboard",
	"Camera", "Shell Settings", "Screens", "Lock the desk", "Game space", "Desk 1", "Desk 2", "Desk 3", "Desk 4",
	"The desk before", "The desk after", "Do not disturb" };
#define CC_RUN 512    /* a command, as long as shell.conf has room for */
static const char *const CCSIZE_VALS[3] = { "compact", "standard", "large" };
static const char *const CCSIZE_WORDS[3] = { "Compact", "Standard", "Large" };
#define N_CCFIN 5
static const char *const CCFIN_VALS[N_CCFIN] = { "black", "green", "navy", "grey", "oxblood" };
static const char *const CCFIN_WORDS[N_CCFIN] = { "Black", "Green", "Navy", "Grey", "cover|Oxblood" };
static const double CCFIN_RGB[N_CCFIN][3] = { { 0.05, 0.05, 0.055 }, { 0.05, 0.11, 0.075 },
	{ 0.04, 0.06, 0.14 }, { 0.12, 0.125, 0.135 }, { 0.16, 0.045, 0.035 } };
static const char *const CCWOOD_VALS[2] = { "walnut", "desk" };
static const char *const CCWOOD_WORDS[2] = { "Walnut", "As the desk" };

/* what the layout is: as the desk has it, and as it is drawn */
struct layout {
	int desks;   /* 1..4 */
	int mat;     /* MAT_VALS */
	int matsz;   /* MATSZ_VALS */
	int tv;      /* TV_VALS */
	int gsign;   /* where the board back to ALL APPS hangs on the game space's wall (GSIGN_VALS) */
	int back[3]; /* what stands at the back's left, middle and right (BACK_*) */
	int plate;   /* before which of the three the ALL APPS plate lies -- how many of them stand left of it:
	              * 3 as made (shell.conf back, all_apps among them; draw.c BACK_CODE) */
	int books[N_SHELF];         /* the shelf at each binder's place along the row */
	int row_fav, row_book;      /* where the favourites and the book of every program stand among
	                             * the row's ten (shelf-row.h: 0 and 9 as made) */
	int covers[N_SHELF + 1];    /* what each shelf is bound in (the favourites last) */
	int things[N_PLACE];        /* what stands at the lower board's six places (THING_*, -1 nothing) */
	double drawer_len, drawer_deep;   /* the drawer, against how it was made (1 as made) */
	/* the Control Panel: its lid at the left; what is in the left and right switches' places
	 * (CCPART_*); what is in the four places on the lid and the four under it, each read left to
	 * right, the top row first (CCBTN_*); its size (CCSIZE_*) */
	int cc_left;
	int cc_place[2];
	int cc_lid[4], cc_under[4];   /* CCBTN_*, or -1 for none */
	int cc_size;
	int cc_finish, cc_wood;   /* the case's enamel (CCFIN_*); its cheeks and lid (CCWOOD_*) */
	/* the tower's parts put somewhere (console-parts.h): which (1 << DESK_CCT_*), and where, in
	 * hundredths across and up the tower */
	int cc_at_set;
	int cc_at_u[DESK_CCT_COUNT], cc_at_s[DESK_CCT_COUNT];
	int cc_at_panel;   /* (2026-12-13) which of those are put on the panel instead */
	/* and the panel's five (2026-12-13: the lid, across only; the switches' two places,
	 * LOCK, SLEEP): which (1 << DESK_CCN_*), and where, in hundredths across and up the panel */
	int cc_pat_set;
	int cc_pat_u[DESK_CCN_COUNT], cc_pat_s[DESK_CCN_COUNT];
	/* (2026-12-13) and how big each part is made, in hundredths, 0 as made (DESK_CCZ_*) */
	int cc_scale[DESK_CCZ_COUNT];
	/* the user's own, as their tags have them (2026-12-13): a button's glass (DESK_CCL_*), sign
	 * (DESK_CCI_*), word and what it does -- one of the desk's keys (DESKKEY_*), or, -1, a command; a
	 * toggle's glass, word, and commands thrown on and off */
	int cc_cap[DESK_CC_CUSTOMS], cc_sign[DESK_CC_CUSTOMS], cc_desk[DESK_CC_CUSTOMS];
	char cc_word[DESK_CC_CUSTOMS][DESK_CC_WORD], cc_run[DESK_CC_CUSTOMS][CC_RUN];
	int cc_lamp[DESK_CC_CUSTOM_SWS];
	char cc_sword[DESK_CC_CUSTOM_SWS][DESK_CC_WORD];
	char cc_on[DESK_CC_CUSTOM_SWS][CC_RUN], cc_off[DESK_CC_CUSTOM_SWS][CC_RUN];
	/* (2026-12-16) the clock (clock-parts.h): what its case is made of, its display's light, what each of its
	 * four keys is (row by row from the top left), twelve hours or twenty-four, the seconds shown, the colon
	 * beating; and the WORLD page's towns, each one of the list or (-1) a zone of the system's own, as written */
	int ck_case, ck_display;
	int ck_keys[4];
	bool ck_12h, ck_seconds, ck_colon;
	int ck_town[DESK_CK_TOWNS];
	char ck_zone[DESK_CK_TOWNS][96];
};

/* the row along the upper board, left to right: at each of its ten places a shelf (0..7), the
 * favourites (N_SHELF) or the book of every program (N_SHELF + 1) -- shelf-row.h's DESK_ROW_FAV and
 * DESK_ROW_BOOK -- and back */
static void row_of(const struct layout *l, int row[DESK_ROW_N])
{
	int what[DESK_ROW_N];
	desk_row_what(l->row_fav, l->row_book, what);
	for (int p = 0; p < DESK_ROW_N; p++) {
		row[p] = what[p] < N_SHELF ? l->books[what[p]] : what[p];
	}
}

static void row_set(struct layout *l, const int row[DESK_ROW_N])
{
	int r = 0;
	for (int p = 0; p < DESK_ROW_N; p++) {
		if (row[p] == DESK_ROW_FAV) {
			l->row_fav = p;
		} else if (row[p] == DESK_ROW_BOOK) {
			l->row_book = p;
		} else if (r < N_SHELF) {
			l->books[r++] = row[p];
		}
	}
}
/* (draw.c desk_set_drawer's: how short and long, how shallow and deep it can be made) */
#define DR_LEN_LO (8.0 / 13.2)
#define DR_LEN_HI (15.2 / 13.2)
#define DR_DEEP_LO 0.80
#define DR_DEEP_HI 1.30

/* The three at the back of the desk and where they can stand (2026-12-11): the Control Panel, the clock, the post box, each
 * in one of three places. As draw.c lays them (desk_back_places), on the
 * narrowest desk (the room's units, x right of the middle): the one at the
 * left against the back left corner, the one at the right ending where the
 * post box does (short of ALL APPS), the middle one half way between; as
 * the desk was made, each where it always was. */
enum { BACK_CONSOLE, BACK_CLOCK, BACK_POST, BACK_N };
static const char *const BACK_VALS[BACK_N] = { "console", "clock", "post" };
static const char *const BACK_WORDS[BACK_N] = { "Control Panel", "Clock", "Post box" };
static const double BACK_W[BACK_N] = { 10.10, 10.32, 3.80 };
static const double BACK_HOME[BACK_N] = { -10.15, 0.50, 9.60 };

static bool back_home(const int back[3])
{
	return back[0] == BACK_CONSOLE && back[1] == BACK_CLOCK && back[2] == BACK_POST;
}

/* the middle of what stands at each place */
static void back_places(const int back[3], double centre[3])
{
	if (back_home(back)) {
		for (int i = 0; i < 3; i++) {
			centre[i] = BACK_HOME[back[i]];
		}
		return;
	}
	double a = -15.20, b = 11.50;
	centre[0] = a + BACK_W[back[0]] * 0.5;
	centre[2] = b - BACK_W[back[2]] * 0.5;
	centre[1] = (a + BACK_W[back[0]] + b - BACK_W[back[2]]) * 0.5;
	/* (the post box between has one place, whatever is either side of it:
	 * draw.c BK_PB_MID) */
	if (back[1] == BACK_POST) {
		centre[1] = -1.85;
	}
}

/* how deep each of the three is, as the desk top is drawn from above */
static const double BACK_DEEP[BACK_N] = { 40, 34, 38 };

/* The ALL APPS plate along the back (2026-12-19; 2026-12-22; that evening and): the fourth
 * along the back, last as made, in the right hand corner. Put before one of the three, that one and those right
 * of it move over by as much as it takes there (draw.c BK_OVER_X) and it lies in the room they leave: as long as
 * it was made wherever it is, and nothing stands on anything. How long it is, in the room's units at the back
 * of the narrowest desk; the room kept clear either side of it; where its middle was made to be; how far what
 * stands right of it moves over. */
#define PLATE_W 2.90
#define PLATE_GAP 0.30
#define PLATE_MADE 13.75
#define BACK_OVER_X 3.70

/* where each of the three stands (its middle, in their order) and where the plate's middle is, the plate
 * before the one at plate: in the left hand corner as it is in the right where it was made, or half way
 * between the two either side of it */
static void back_row(const int back[3], int plate, double centre[3], double *plate_cx)
{
	back_places(back, centre);
	for (int i = plate < 0 ? 0 : plate; i < 3; i++) {
		centre[i] += BACK_OVER_X;
	}
	if (plate <= 0) {
		*plate_cx = -PLATE_MADE;
	} else if (plate >= 3) {
		*plate_cx = PLATE_MADE;
	} else {
		*plate_cx = (centre[plate - 1] + BACK_W[back[plate - 1]] * 0.5 + centre[plate] - BACK_W[back[plate]] * 0.5)
			* 0.5;
	}
}

/* The four as a row, left to right: the three (BACK_*) and the plate (ROW_PLATE). */
#define ROW_PLATE BACK_N
static void row_from(const int back[3], int plate, int row[4])
{
	int k = 0;
	for (int i = 0; i < 3; i++) {
		if (i == plate) {
			row[k++] = ROW_PLATE;
		}
		row[k++] = back[i];
	}
	if (k < 4) {
		row[k++] = ROW_PLATE;
	}
}

static void row_to(const int row[4], int back[3], int *plate)
{
	int n = 0;
	*plate = 3;
	for (int i = 0; i < 4; i++) {
		if (row[i] == ROW_PLATE) {
			*plate = n;
		} else if (n < 3) {
			back[n++] = row[i];
		}
	}
}

/* where each of the four's middle is (by what it is: BACK_*, ROW_PLATE), in the room's units */
static void row_middles(const int back[3], int plate, double mid[4])
{
	double c[3], pc;
	back_row(back, plate, c, &pc);
	for (int i = 0; i < 3; i++) {
		mid[back[i]] = c[i];
	}
	mid[ROW_PLATE] = pc;
}

/* the room's units across the desk to the sheet's measure (the desk from L 60 to R 780), and back */
#define DESK_X(u) (60.0 + ((u) + 16.0) / 32.0 * 720.0)
#define DESK_U(x) (((x) - 60.0) / 720.0 * 32.0 - 16.0)

/* how long each of the four is along the back, in the room's units */
static double row_len(int m)
{
	return m == ROW_PLATE ? PLATE_W : BACK_W[m];
}

/* the plate's box on the desk top from above, its middle at cx (the sheet's measure), the desk's back edge at T */
static void plate_box(double cx, double T, double box[4])
{
	double len = PLATE_W / 32.0 * 720.0;
	box[0] = cx - len * 0.5;
	box[1] = T + 6;
	box[2] = len;
	box[3] = 12;
}

/* where the board back to ALL APPS hangs (2026-12-13), as
 * shell.conf games_sign says it (gamespace.h DESK_GS_SIGN_*) */
#define N_GSIGN 3
static const char *const GSIGN_VALS[N_GSIGN] = { "left", "lower_left", "lower_right" };
static const char *const GSIGN_WORDS[N_GSIGN] = { "Left of the TV", "Lower left", "Lower right" };

enum { HIT_NONE, HIT_TV, HIT_GSIGN, HIT_MAT, HIT_MATSZ, HIT_DESKS, HIT_SIGN, HIT_BACK, HIT_PAGE, HIT_BOOK, HIT_COVER,
	HIT_THING, HIT_DRAWER, HIT_PUT, HIT_CCPLACE, HIT_CCPART, HIT_CCLID, HIT_CCLIDBTN, HIT_CCUNDER, HIT_CCSIDE,
	HIT_CCSIZE, HIT_CCFIN, HIT_CCWOOD, HIT_CCTOWER, HIT_CCTOWER_HOME,
	/* (2026-12-13) the parts drawer: its handle, a switch's part and a button in it, the choice of
	 * nothing for a place chosen, the rest of it; one of the user's own's tag: a line to write on, a sign,
	 * a glass, what it does, one of the desk's keys, done, the rest of it */
	HIT_TRAY, HIT_TRAYPART, HIT_TRAYBTN, HIT_TRAYNONE, HIT_TRAYREST, HIT_TAGLINE, HIT_TAGSIGN, HIT_TAGGLASS,
	HIT_TAGDOES, HIT_TAGKEY, HIT_TAGDONE, HIT_TAGREST, HIT_CCPANEL, HIT_CCPANEL_HOME, HIT_CCGROW,
	HIT_CCSIZES_HOME,
	/* (2026-12-16) the clock's page: one of its keys on the drawing; in the column what a key is, what its case
	 * is made of, its display's light, twelve hours or twenty-four, the seconds, the colon, one of the WORLD
	 * page's towns (its tag of towns: a town, done), and the clock as it was made */
	HIT_CKKEY, HIT_CKKIND, HIT_CKCASE, HIT_CKDISP, HIT_CKHOURS, HIT_CKSEC, HIT_CKCOLON, HIT_CKTOWNROW,
	HIT_CKTOWN, HIT_CKTOWNDONE, HIT_CKHOME,
	/* (2026-12-19) the ALL APPS plate on the desk top, and the choice of where it was made */
	HIT_PLATE, HIT_PLATE_HOME };
struct hit {
	double x, y, w, h;
	int kind, value;
};
#define HITS_MAX 192

struct app;
struct buffer {
	struct wl_buffer *wl;
	void *data;
	size_t size;
	int w, h;
	cairo_surface_t *surface;
	bool busy;
	struct app *app;   /* (what to draw again once it is free, if a drawing waited for it) */
};

/* the set's sheets, a page each: the room, the bookcase, the Control Panel, and since 2026-12-16 the clock; the one on top of the pile is the last */
#define N_PAGE 4
#define PILE_TOP (N_PAGE - 1)
#define STILL_KEY (10 + 4 * (N_PAGE - 1))   /* (what a picture of the sheets lying still was made for: still_lay) */
#define STILL_N 4                            /* (and how many such pictures: still_lay) */
struct app {
	struct wl_display *dpy;
	struct wl_registry *reg;
	struct wl_compositor *comp;
	struct wl_shm *shm;
	struct xdg_wm_base *wm;
	struct wl_seat *seat;
	struct wl_pointer *ptr;
	struct wl_keyboard *kbd;
	struct wl_surface *surf;
	struct xdg_surface *xsurf;
	struct xdg_toplevel *top;
	struct wl_callback *frame;
	struct buffer buf[2];
	struct xkb_context *xkb;
	struct xkb_keymap *keymap;
	struct xkb_state *xkb_state;
	int w, h;
	bool configured, closed, dirty;
	double px, py;            /* the hand, in the window */
	int hot;                  /* the hit it is on, or -1 */
	int hot_kind, hot_value;  /* and what that is: kept as what, for the hits are made again each time
	                           * the sheet is drawn, in an order that changes with the drawer */
	struct hit hits[HITS_MAX];
	int nhits;
	char conf[PATH_MAX];
	struct layout was, now;
	double opened_at;         /* put down from then */
	bool down;                /* a frame of it all the way down drawn (a slow frame near the end of its
	                           * being put down must not be the last one asked for) */
	/* one of the four along the back in the hand (2026-12-22: the three -- BACK_* -- or the ALL APPS
	 * plate, ROW_PLATE; -1 none); the hand's x, in the sheet's measure, less where it took it (what is carried
	 * on the other pages too); where its middle is now (the sheet's measure); where each of the four's middle
	 * was as it was taken up, and where each is drawn now on its way to where it goes (the room's units), as
	 * of when */
	int carry;
	double carry_dx;
	double carry_x;
	double carry_mid0[4];
	double glide[4], glide_to[4], glide_at;
	bool glide_set;
	double sign_at;           /* signed then (0: not yet) */
	double sign_dur;          /* how long the name takes to write (a long name a little longer: sign_duration) */
	char signer[160];         /* the name it is signed with: the account's own (user.c), or its login */
	/* the sheet's pages (the room; the bookcase), and on the bookcase's: the binder chosen to be bound
	 * again, a binder or one of the lower board's things in the hand (its place, -1), where its
	 * middle is now, and where the hand went down (a press that does not move is a choice) */
	int page;
	int sel_book;
	int sel_place;            /* the lower board's place chosen (to be given something), or -1 */
	int carry_book, carry_thing;
	int drag_drawer;          /* the drawer's edge in the hand: 0 left, 1 right, 2 front; -1 none */
	/* on the Control Panel's: the switch's place chosen (to be given a part), or -1; what is in the hand
	 * -- a switch's place (0, 1), one of the four on the lid (10 + its place), under it (20 + its
	 * place), the lid with its set (30), or -1 -- and where its middle is now */
	int cc_sel;
	int carry_cc;
	double carry_cx, carry_cy, carry_dy;
	/* (2026-12-13) a part's corner in the hand, to make it bigger or smaller: which
	 * (DESK_CCZ_*, -1 none), how big it was, and how far from its middle the hand took the corner */
	int grow;
	double grow_z0, grow_d0;
	double carry_bx, press_x, press_y;
	bool written;
	double close_at;          /* squared up, rolled up and taken from then (0: not yet) */
	/* (2026-12-13) the parts drawer at the sheet's
	 * right edge: how far out (0 in .. 1 out), going from and to since when; opened to take what the hand
	 * carries off the set (in again after); its front in the hand, and where the hand took it */
	double tray, tray_from, tray_to, tray_at;
	bool tray_auto;
	bool tray_drag;
	double tray_dx;
	/* the tag of one of the user's own being written on (0 .. 3 their buttons, 4 and 5 their toggles; -1
	 * none), the line on it the keys write on (TAG_*; 0 none), where in it, and when the caret last moved
	 * (it shows steadily for a moment then) */
	int tag;
	int edit;
	size_t caret;
	double caret_at;
	/* a key held, to come again: which (evdev), and when next; how fast, as the desk says */
	uint32_t rep_key;
	double rep_next;
	int rep_rate, rep_delay;
	struct xkb_compose_table *compose_table;
	struct xkb_compose_state *compose;
	/* hits for what is drawn over the rest, worked out first and not again as it is drawn; and a
	 * surface to measure on for that */
	bool no_hits;
	cairo_t *measure;
	struct buffer *last;   /* the buffer drawn last */
	/* (2026-12-13) the pages are sheets of their own, in a pile: which lies where, from the bottom up; how
	 * each lies -- slid across and up or down, and turned about the middle of its top edge (2026-12-14, so more, and down too); pictures of them as they were
	 * last seen (those under the top one are laid from them),
	 * at what scale; one being pulled out and put on top: which (-1 none), since when, and from where */
	int pile[N_PAGE];
	double lie_dx[N_PAGE], lie_dy[N_PAGE], lie_th[N_PAGE];
	cairo_surface_t *pic[N_PAGE];
	double pic_s;
	cairo_surface_t *blank;   /* the top sheet's paper, nothing drawn on it, at pic_s */
	int blank_page;           /* (whose) */
	int move;
	double move_at, move_dx0, move_dy0, move_th0;
	unsigned lie_seed;
	/* (the sheets lying still laid once into pictures the buffer's size, as they lie, and laid from them
	 * each frame -- 0 under the one on its way, 1 over it while it comes out from under them, 2 under the
	 * top one with the top one's shadow -- and what each was made for; each sheet's soft shadow, small and
	 * blurred, near and wide, at shade_s) */
	cairo_surface_t *still[STILL_N];
	double still_key[STILL_N][STILL_KEY];
	cairo_surface_t *shade[N_PAGE][2];
	double shade_s;
	cairo_surface_t *bent;   /* (the one on its way, bent, before it is turned: see pic_bent) */
	cairo_surface_t *take_stack;   /* (the set squared up, as one: see take_draw) */
	/* (2026-12-15) closed, how each sheet lies squared up -- nearly as
	 * the top one does, never quite; the backs of the set as they go round the roll, at pic_s; the roll
	 * before it is turned as it lies; and how far askew it goes as it is rolled, and as it is taken up
	 * (see roll_draw) */
	double sq_dx[N_PAGE], sq_dy[N_PAGE], sq_th[N_PAGE];
	cairo_surface_t *roll_back;
	double roll_back_s;
	cairo_surface_t *roll_band;
	double roll_skew, roll_yaw;
	/* (and, as a roll rolled by hand is: the turns inside its outermost standing out of its ends, a little
	 * more each turn in, at either end -- [end][turn], when all of it is round --; and how it is fatter and
	 * thinner along its length: two waves' phases, and how much) */
	double roll_ring[2][3];
	double roll_wave[3];
	/* (2026-12-16) on the clock's page: the key chosen (to be told what it is), the one in the hand and where
	 * its middle is now, and the WORLD page's town whose tag of towns is up (-1 none) */
	int ck_sel, ck_carry;
	double ck_cx, ck_cy;
	int ck_tag;
};

static double now_s(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec + ts.tv_nsec / 1e9;
}

/* ---- shell.conf ---- */

static void conf_path(char *out, size_t n)
{
	const char *cfg = getenv("XDG_CONFIG_HOME"), *home = getenv("HOME");
	if (cfg && *cfg) {
		snprintf(out, n, "%s/desk/shell.conf", cfg);
	} else if (home && *home) {
		snprintf(out, n, "%s/.config/desk/shell.conf", home);
	} else {
		out[0] = '\0';
	}
}

/* the value of key in shell.conf, or "" */
static void conf_get(const char *path, const char *key, char *val, size_t n)
{
	val[0] = '\0';
	FILE *f = fopen(path, "re");
	if (!f) {
		return;
	}
	/* (a line as long as it is -- a command on a tag runs long; a '#' starts a note only at the
	 * front of one, as the desk reads them: one in a value, a colour or a command, is the value's) */
	char *line = NULL;
	size_t cap = 0;
	size_t kl = strlen(key);
	while (getline(&line, &cap, f) > 0) {
		char *s = line;
		while (*s == ' ' || *s == '\t') {
			s++;
		}
		if (strncmp(s, key, kl) || (s[kl] != ' ' && s[kl] != '\t' && s[kl] != '=')) {
			continue;
		}
		s += kl;
		while (*s == ' ' || *s == '\t' || *s == '=') {
			s++;
		}
		size_t m = strcspn(s, "\r\n");
		while (m > 0 && (s[m - 1] == ' ' || s[m - 1] == '\t')) {
			m--;
		}
		snprintf(val, n, "%.*s", (int)m, s);
	}
	free(line);
	fclose(f);
}

static bool conf_set(const char *path, const char *key, const char *value)
{
	if (!path[0]) {
		return false;
	}
	/* (the folders it goes in, as Shell Settings makes them: an account that has never saved a setting has
	 * no ~/.config/desk, and the layout signed was written nowhere, and nothing changed; found 2026-12-23) */
	{
		char dir[PATH_MAX];
		snprintf(dir, sizeof dir, "%s", path);
		for (char *p = dir + 1; *p; p++) {
			if (*p == '/') {
				*p = '\0';
				mkdir(dir, 0755);
				*p = '/';
			}
		}
	}
	char tmp[PATH_MAX + 8];
	snprintf(tmp, sizeof tmp, "%s.new", path);
	FILE *in = fopen(path, "re"), *out = fopen(tmp, "we");
	if (!out) {
		if (in) {
			fclose(in);
		}
		return false;
	}
	bool done = false;
	size_t kl = strlen(key);
	if (in) {
		char *line = NULL;
		size_t cap = 0;
		while (getline(&line, &cap, in) > 0) {
			const char *s = line;
			while (*s == ' ' || *s == '\t') {
				s++;
			}
			if (!strncmp(s, key, kl) && (s[kl] == ' ' || s[kl] == '\t' || s[kl] == '=')) {
				/* (value NULL: the key taken out) */
				if (!done && value) {
					fprintf(out, "%s = %s\n", key, value);
				}
				done = true;
				continue;
			}
			fputs(line, out);
		}
		free(line);
		fclose(in);
	}
	if (!done && value) {
		fprintf(out, "%s = %s\n", key, value);
	}
	if (fclose(out) != 0) {
		unlink(tmp);
		return false;
	}
	return rename(tmp, path) == 0;
}

static int index_of(const char *v, const char *const *vals, int n, int def)
{
	for (int i = 0; i < n; i++) {
		if (!strcasecmp(v, vals[i])) {
			return i;
		}
	}
	return def;
}

static void layout_read(struct app *a)
{
	char v[64];
	conf_get(a->conf, "desks", v, sizeof v);
	/* (one, as the desk has it when shell.conf says nothing: 2026-12-19) */
	a->was.desks = v[0] ? atoi(v) : 1;
	if (a->was.desks < 1 || a->was.desks > 4) {
		a->was.desks = 1;
	}
	conf_get(a->conf, "desk_mat", v, sizeof v);
	a->was.mat = index_of(v, MAT_VALS, N_MAT, 0);
	conf_get(a->conf, "desk_mat_size", v, sizeof v);
	a->was.matsz = index_of(v, MATSZ_VALS, N_MATSZ, 1);
	conf_get(a->conf, "games_tv", v, sizeof v);
	a->was.tv = index_of(v, TV_VALS, N_TV, 0);
	conf_get(a->conf, "games_sign", v, sizeof v);
	a->was.gsign = index_of(v, GSIGN_VALS, N_GSIGN, 0);
	/* back = console clock post: the three, left to right, and the ALL APPS plate among them where it is not
	 * last (all_apps: 2026-12-22); anything else, as made -- as wm.c reads it */
	char b[128];
	conf_get(a->conf, "back", b, sizeof b);
	int got[3] = { BACK_CONSOLE, BACK_CLOCK, BACK_POST }, n = 0, seen = 0, plate = -1;
	char *save = NULL;
	for (char *w = strtok_r(b, " \t,", &save); w; w = strtok_r(NULL, " \t,", &save)) {
		if (!strcasecmp(w, "all_apps") || !strcasecmp(w, "allapps")) {
			if (plate >= 0) {
				n = -1;
				break;
			}
			plate = n;
			continue;
		}
		int k = index_of(w, BACK_VALS, BACK_N, -1);
		if (k < 0 || n >= 3 || (seen >> k & 1)) {
			n = -1;
			break;
		}
		seen |= 1 << k;
		got[n++] = k;
	}
	for (int i = 0; i < 3; i++) {
		a->was.back[i] = n == 3 ? got[i] : i;
	}
	/* (and where a desk of 12/19 to 12/22 put the plate along the back -- allapps_at = made, or a number from
	 * -16 to 16 -- where back does not say: before the first of the three, as they were made to stand, whose
	 * middle is right of it, as wm.c reads it) */
	a->was.plate = n == 3 && plate >= 0 ? plate : 3;
	if (n != 3 || plate < 0) {
		conf_get(a->conf, "allapps_at", v, sizeof v);
		char *end = NULL;
		double at = strtod(v, &end);
		if (v[0] && strcasecmp(v, "made") && end != v && isfinite(at)) {
			double c[3];
			back_places(a->was.back, c);
			a->was.plate = 0;
			for (int i = 0; i < 3; i++) {
				a->was.plate += c[i] < fmin(fmax(at, -16.0), 16.0);
			}
		}
	}
	/* the binders: the eight in some order, each once; and what each is bound in */
	conf_get(a->conf, "shelf_order", b, sizeof b);
	int bo[N_SHELF], nb = 0, at = 0, fav = -1, book = -1;
	seen = 0;
	save = NULL;
	for (char *w = strtok_r(b, " \t,", &save); w && nb <= N_SHELF; w = strtok_r(NULL, " \t,", &save)) {
		/* (the favourites and the book among them where they are not at the ends, as wm.c reads it) */
		if (!strcasecmp(w, "favourites") || !strcasecmp(w, "favorites")) {
			nb = fav >= 0 ? -1 : nb;
			fav = at++;
			if (nb < 0) {
				break;
			}
			continue;
		}
		if (!strcasecmp(w, "all_apps") || !strcasecmp(w, "allapps") || !strcasecmp(w, "index")) {
			nb = book >= 0 ? -1 : nb;
			book = at++;
			if (nb < 0) {
				break;
			}
			continue;
		}
		int k = index_of(w, SHELF_VALS, N_SHELF, -1);
		if (k < 0 || (seen >> k & 1) || nb == N_SHELF) {
			nb = -1;
			break;
		}
		seen |= 1 << k;
		bo[nb++] = k;
		at++;
	}
	for (int i = 0; i < N_SHELF; i++) {
		a->was.books[i] = nb == N_SHELF ? bo[i] : i;
	}
	if (nb == N_SHELF && fav < 0) {
		fav = 0;
		book = book >= 0 ? book + 1 : -1;
	}
	a->was.row_fav = nb == N_SHELF ? fav : DESK_ROW_FAV_MADE;
	a->was.row_book = nb == N_SHELF && book >= 0 ? book : DESK_ROW_BOOK_MADE;
	for (int i = 0; i <= N_SHELF; i++) {
		char key[64];
		snprintf(key, sizeof key, "shelf_cover.%s", SHELF_VALS[i]);
		conf_get(a->conf, key, v, sizeof v);
		a->was.covers[i] = index_of(v, COVER_VALS, N_COVER, cover_made(i));
	}
	/* what stands on the lower board, left to right (three said: the last three places) */
	conf_get(a->conf, "shelf_things", b, sizeof b);
	int th[N_PLACE], nt = 0;
	seen = 0;
	save = NULL;
	for (char *w = strtok_r(b, " \t,", &save); w && nt <= N_PLACE; w = strtok_r(NULL, " \t,", &save)) {
		int k = !strcasecmp(w, "none") ? -1 : !strcasecmp(w, "photo") ? THING_FRAME : !strcasecmp(w, "photo2")
			? THING_FRAME2 : !strcasecmp(w, "photo3") ? THING_FRAME3 : index_of(w, THING_VALS, THING_N, -2);
		if (k == -2 || (k >= 0 && (seen >> k & 1)) || nt == N_PLACE) {
			nt = -1;
			break;
		}
		if (k >= 0) {
			seen |= 1 << k;
		}
		th[nt++] = k;
	}
	for (int i = 0; i < N_PLACE; i++) {
		/* (six said; four, as the board had before it had six; three, its second to fourth; none,
		 * as made: the memo pad, the calendar and the clock at the second to the fourth) */
		a->was.things[i] = nt == N_PLACE || (nt == 4 && i < 4) ? th[i] : nt == 3 && i >= 1 && i <= 3 ? th[i - 1]
			: nt != 3 && nt != 4 && i >= 1 && i <= 3 ? i - 1 : -1;
	}
	/* the drawer: a number (1 as made) or a percentage */
	for (int k = 0; k < 2; k++) {
		conf_get(a->conf, k ? "drawer_depth" : "drawer_length", v, sizeof v);
		char *end = NULL;
		double d = strtod(v, &end);
		if (end != v && end && *end == '%') {
			d /= 100.0;
		}
		double lo = k ? DR_DEEP_LO : DR_LEN_LO, hi = k ? DR_DEEP_HI : DR_LEN_HI;
		d = end == v || !(d > 0.0) ? 1.0 : fmax(lo, fmin(hi, d));
		if (k) {
			a->was.drawer_deep = d;
		} else {
			a->was.drawer_len = d;
		}
	}
	/* the Control Panel */
	conf_get(a->conf, "console_lid", v, sizeof v);
	a->was.cc_left = !strcasecmp(v, "left");
	conf_get(a->conf, "console_left", v, sizeof v);
	a->was.cc_place[0] = index_of(v, CCPART_VALS, N_CCPART, 1);
	conf_get(a->conf, "console_right", v, sizeof v);
	a->was.cc_place[1] = index_of(v, CCPART_VALS, N_CCPART, 2);
	if (a->was.cc_place[1] == a->was.cc_place[0] && a->was.cc_place[1] != 0) {
		a->was.cc_place[1] = 0;   /* (a part is in one place: draw.c) */
	}
	conf_get(a->conf, "console_size", v, sizeof v);
	a->was.cc_size = index_of(v, CCSIZE_VALS, 3, 1);
	conf_get(a->conf, "console_finish", v, sizeof v);
	a->was.cc_finish = !strcasecmp(v, "gray") ? 3 : index_of(v, CCFIN_VALS, N_CCFIN, 0);
	conf_get(a->conf, "console_wood", v, sizeof v);
	a->was.cc_wood = index_of(v, CCWOOD_VALS, 2, 0);
	a->was.cc_at_set = 0;
	a->was.cc_at_panel = 0;
	for (int k = 0; k < DESK_CCT_COUNT; k++) {
		char key[64];
		snprintf(key, sizeof key, "console_at.%s", DESK_CCT_NAMES[k]);
		conf_get(a->conf, key, v, sizeof v);
		double u, sv;
		if (sscanf(v, "%lf %lf", &u, &sv) == 2 && isfinite(u) && isfinite(sv)) {
			a->was.cc_at_set |= 1 << k;
			a->was.cc_at_u[k] = (int)lround(u * 100.0);
			a->was.cc_at_s[k] = (int)lround(sv * 100.0);
			if (strstr(v, "panel")) {
				a->was.cc_at_panel |= 1 << k;
			}
		} else {
			a->was.cc_at_u[k] = a->was.cc_at_s[k] = 0;
		}
	}
	/* and the panel's: the lid across, the rest across and up */
	a->was.cc_pat_set = 0;
	for (int k = 0; k < DESK_CCN_COUNT; k++) {
		char key[64];
		snprintf(key, sizeof key, "console_at.%s", DESK_CCN_NAMES[k]);
		conf_get(a->conf, key, v, sizeof v);
		double u = 0.0, sv = 0.0;
		int n = sscanf(v, "%lf %lf", &u, &sv);
		if (n >= (k == DESK_CCN_LID ? 1 : 2) && isfinite(u) && isfinite(sv)) {
			a->was.cc_pat_set |= 1 << k;
			a->was.cc_pat_u[k] = (int)lround(u * 100.0);
			a->was.cc_pat_s[k] = k == DESK_CCN_LID ? 0 : (int)lround(sv * 100.0);
		} else {
			a->was.cc_pat_u[k] = a->was.cc_pat_s[k] = 0;
		}
	}
	/* and how big each is (as the desk reads it: from 0.60 to 1.60 times, else as made) */
	for (int k = 0; k < DESK_CCZ_COUNT; k++) {
		char key[64];
		snprintf(key, sizeof key, "console_scale.%s", DESK_CCZ_NAMES[k]);
		conf_get(a->conf, key, v, sizeof v);
		double z = 0.0;
		int pc = sscanf(v, "%lf", &z) == 1 && isfinite(z) ? (int)lround(z * 100.0) : 0;
		a->was.cc_scale[k] = pc >= (int)lround(DESK_CCZ_MIN * 100.0) && pc <= (int)lround(DESK_CCZ_MAX * 100.0)
			&& pc != 100 ? pc : 0;
	}
	/* the eight places: as made, or what shell.conf says is in each -- a button once at most, none
	 * where it says none, and the three that end the session under the lid only, as the desk reads it */
	{
		static const int LID_MADE[4] = { 0, 1, 2, 3 }, UNDER_MADE[4] = { 4, 5, 6, 7 };
		memcpy(a->was.cc_lid, LID_MADE, sizeof LID_MADE);
		memcpy(a->was.cc_under, UNDER_MADE, sizeof UNDER_MADE);
		for (int k = 0; k < 2; k++) {
			int *o = k ? a->was.cc_under : a->was.cc_lid;
			conf_get(a->conf, k ? "console_under_order" : "console_lid_order", b, sizeof b);
			int got[4], ng = 0;
			save = NULL;
			for (char *w = strtok_r(b, " \t,", &save); w; w = strtok_r(NULL, " \t,", &save)) {
				int j = strcasecmp(w, "none") ? index_of(w, CCBTN_VALS, N_CCBTN, -2) : -1;
				if (j == -2 || ng == 4 || (k == 0 && j >= 0 && CCBTN_GUARDED(j))) {
					ng = -1;
					break;
				}
				got[ng++] = j;
			}
			if (ng == 4) {
				memcpy(o, got, sizeof got);
			}
		}
		/* (once at most: on the lid before under it, as draw.c's cc_code_of) */
		unsigned seen_b = 0;
		for (int k = 0; k < 8; k++) {
			int *o = k < 4 ? &a->was.cc_lid[k] : &a->was.cc_under[k - 4];
			if (*o >= 0 && (seen_b >> *o & 1)) {
				*o = -1;
			}
			if (*o >= 0) {
				seen_b |= 1u << *o;
			}
		}
	}
	/* and what is written on the user's own (their tags) */
	for (int k = 0; k < DESK_CC_CUSTOMS; k++) {
		char key[64];
		snprintf(key, sizeof key, "console_custom%d.word", k + 1);
		conf_get(a->conf, key, a->was.cc_word[k], sizeof a->was.cc_word[k]);
		snprintf(key, sizeof key, "console_custom%d.sign", k + 1);
		conf_get(a->conf, key, v, sizeof v);
		a->was.cc_sign[k] = 0;
		desk_console_sign_parse(v, &a->was.cc_sign[k]);
		snprintf(key, sizeof key, "console_custom%d.cap", k + 1);
		conf_get(a->conf, key, v, sizeof v);
		a->was.cc_cap[k] = DESK_CCL_WHITE;
		desk_console_lens_parse(v, &a->was.cc_cap[k]);
		snprintf(key, sizeof key, "console_custom%d.desk", k + 1);
		conf_get(a->conf, key, v, sizeof v);
		a->was.cc_desk[k] = index_of(v, DESKKEY_VALS, N_DESKKEY, -1);
		snprintf(key, sizeof key, "console_custom%d.run", k + 1);
		conf_get(a->conf, key, a->was.cc_run[k], sizeof a->was.cc_run[k]);
	}
	for (int k = 0; k < DESK_CC_CUSTOM_SWS; k++) {
		char key[64];
		snprintf(key, sizeof key, "console_switch%d.word", k + 1);
		conf_get(a->conf, key, a->was.cc_sword[k], sizeof a->was.cc_sword[k]);
		snprintf(key, sizeof key, "console_switch%d.lamp", k + 1);
		conf_get(a->conf, key, v, sizeof v);
		a->was.cc_lamp[k] = DESK_CCL_WHITE;
		desk_console_lens_parse(v, &a->was.cc_lamp[k]);
		snprintf(key, sizeof key, "console_switch%d.on", k + 1);
		conf_get(a->conf, key, a->was.cc_on[k], sizeof a->was.cc_on[k]);
		snprintf(key, sizeof key, "console_switch%d.off", k + 1);
		conf_get(a->conf, key, a->was.cc_off[k], sizeof a->was.cc_off[k]);
	}
	/* (2026-12-16) the clock, as wm.c reads it: anything it would not take, as made */
	conf_get(a->conf, "clock_case", v, sizeof v);
	a->was.ck_case = desk_ck_name(v, DESK_CKC_NAMES, DESK_CKC_COUNT, DESK_CKC_BAKELITE);
	conf_get(a->conf, "clock_display", v, sizeof v);
	a->was.ck_display = desk_ck_name(v, DESK_CKD_NAMES, DESK_CKD_COUNT, DESK_CKD_RED);
	conf_get(a->conf, "clock_keys", b, sizeof b);
	desk_ck_keys_parse(b, a->was.ck_keys);
	conf_get(a->conf, "clock", v, sizeof v);
	a->was.ck_12h = !strcasecmp(v, "12h") || !strcmp(v, "12");
	conf_get(a->conf, "clock_seconds", v, sizeof v);
	a->was.ck_seconds = !(!strcasecmp(v, "off") || !strcasecmp(v, "no") || !strcmp(v, "0") || !strcasecmp(v, "false"));
	conf_get(a->conf, "clock_colon", v, sizeof v);
	a->was.ck_colon = !(!strcasecmp(v, "steady") || !strcasecmp(v, "no") || !strcmp(v, "0")
		|| !strcasecmp(v, "false"));
	{
		char w[400];
		conf_get(a->conf, "clock_world", w, sizeof w);
		int n = 0, town[DESK_CK_TOWNS];
		char zone[DESK_CK_TOWNS][96];
		bool ok = true;
		for (const char *p = w; *p && ok;) {
			while (*p == ' ' || *p == '\t' || *p == ',') {
				p++;
			}
			if (!*p) {
				break;
			}
			size_t len = strcspn(p, " \t,");
			char nm[16], zn[96];
			if (n == DESK_CK_TOWNS || len >= sizeof zone[0] || !desk_ck_town(p, len, nm, sizeof nm, zn, sizeof zn)) {
				ok = false;
				break;
			}
			town[n] = desk_ck_town_index(p, len);
			memcpy(zone[n], p, len);
			zone[n++][len] = '\0';
			p += len;
		}
		for (int i = 0; i < DESK_CK_TOWNS; i++) {
			bool mine = ok && n == DESK_CK_TOWNS;
			const char *made = DESK_CK_TOWN_MADE[i];
			a->was.ck_town[i] = mine ? town[i] : desk_ck_town_index(made, strlen(made));
			snprintf(a->was.ck_zone[i], sizeof a->was.ck_zone[i], "%.95s", mine && town[i] < 0 ? zone[i] : "");
		}
	}
	a->now = a->was;
}

/* the sheet signed: what is drawn, written; the desk reads it again */
static void layout_write(struct app *a)
{
	char n[8];
	if (a->now.gsign != a->was.gsign) {
		conf_set(a->conf, "games_sign", GSIGN_VALS[a->now.gsign]);
	}
	if (a->now.tv != a->was.tv) {
		conf_set(a->conf, "games_tv", TV_VALS[a->now.tv]);
	}
	if (a->now.mat != a->was.mat) {
		conf_set(a->conf, "desk_mat", MAT_VALS[a->now.mat]);
	}
	if (a->now.matsz != a->was.matsz) {
		conf_set(a->conf, "desk_mat_size", MATSZ_VALS[a->now.matsz]);
	}
	if (a->now.desks != a->was.desks) {
		snprintf(n, sizeof n, "%d", a->now.desks);
		conf_set(a->conf, "desks", n);
	}
	if (memcmp(a->now.back, a->was.back, sizeof a->now.back) || a->now.plate != a->was.plate) {
		/* the three, left to right, and the plate among them where it is not last */
		char b[80];
		size_t k = 0;
		for (int i = 0; i < 4; i++) {
			if (i == a->now.plate && k < sizeof b) {
				k += (size_t)snprintf(b + k, sizeof b - k, "%sall_apps", k ? " " : "");
			}
			if (i < 3 && k < sizeof b) {
				k += (size_t)snprintf(b + k, sizeof b - k, "%s%s", k ? " " : "", BACK_VALS[a->now.back[i]]);
			}
		}
		conf_set(a->conf, "back", b);
		/* (where a desk of 12/19 to 12/22 put it, for back to say from now) */
		char v[32];
		conf_get(a->conf, "allapps_at", v, sizeof v);
		if (v[0] && strcasecmp(v, "made")) {
			conf_set(a->conf, "allapps_at", "made");
		}
	}
	if (memcmp(a->now.books, a->was.books, sizeof a->now.books) || a->now.row_fav != a->was.row_fav
		|| a->now.row_book != a->was.row_book) {
		/* (the eight; and the two slim ones among them when they are not at the two ends) */
		bool ends = a->now.row_fav != DESK_ROW_FAV_MADE || a->now.row_book != DESK_ROW_BOOK_MADE;
		int row[DESK_ROW_N];
		row_of(&a->now, row);
		char b[200] = "";
		for (int p = 0; p < DESK_ROW_N; p++) {
			if (!ends && row[p] >= N_SHELF) {
				continue;
			}
			size_t l = strlen(b);
			snprintf(b + l, sizeof b - l, "%s%s", l ? " " : "",
				row[p] == DESK_ROW_FAV ? "favourites" : row[p] == DESK_ROW_BOOK ? "all_apps"
					: SHELF_VALS[row[p]]);
		}
		conf_set(a->conf, "shelf_order", b);
	}
	for (int i = 0; i <= N_SHELF; i++) {
		if (a->now.covers[i] != a->was.covers[i]) {
			char key[64];
			snprintf(key, sizeof key, "shelf_cover.%s", SHELF_VALS[i]);
			conf_set(a->conf, key, COVER_VALS[a->now.covers[i]]);
		}
	}
	if (fabs(a->now.drawer_len - a->was.drawer_len) > 0.004) {
		char b[32];
		snprintf(b, sizeof b, "%.2f", a->now.drawer_len);
		conf_set(a->conf, "drawer_length", b);
	}
	if (fabs(a->now.drawer_deep - a->was.drawer_deep) > 0.004) {
		char b[32];
		snprintf(b, sizeof b, "%.2f", a->now.drawer_deep);
		conf_set(a->conf, "drawer_depth", b);
	}
	if (memcmp(a->now.things, a->was.things, sizeof a->now.things)) {
		char b[96] = "";
		for (int i = 0; i < N_PLACE; i++) {
			size_t l = strlen(b);
			snprintf(b + l, sizeof b - l, "%s%s", i ? " " : "", a->now.things[i] >= 0 ? THING_VALS[a->now.things[i]]
				: "none");
		}
		conf_set(a->conf, "shelf_things", b);
	}
	if (a->now.cc_left != a->was.cc_left) {
		conf_set(a->conf, "console_lid", a->now.cc_left ? "left" : "right");
	}
	for (int k = 0; k < 2; k++) {
		if (a->now.cc_place[k] != a->was.cc_place[k]) {
			conf_set(a->conf, k ? "console_right" : "console_left", CCPART_VALS[a->now.cc_place[k]]);
		}
	}
	for (int k = 0; k < 2; k++) {
		const int *o = k ? a->now.cc_under : a->now.cc_lid, *w = k ? a->was.cc_under : a->was.cc_lid;
		if (memcmp(o, w, 4 * sizeof *o)) {
			char b[128] = "";
			for (int i = 0; i < 4; i++) {
				size_t l = strlen(b);
				snprintf(b + l, sizeof b - l, "%s%s", i ? " " : "", o[i] >= 0 ? CCBTN_VALS[o[i]] : "none");
			}
			conf_set(a->conf, k ? "console_under_order" : "console_lid_order", b);
		}
	}
	/* the user's own: what their tags say, each that has changed (nothing written, the key gone) */
	for (int k = 0; k < DESK_CC_CUSTOMS; k++) {
		char key[64];
		const struct layout *n = &a->now, *w = &a->was;
		if (strcmp(n->cc_word[k], w->cc_word[k])) {
			snprintf(key, sizeof key, "console_custom%d.word", k + 1);
			conf_set(a->conf, key, n->cc_word[k][0] ? n->cc_word[k] : NULL);
		}
		if (n->cc_sign[k] != w->cc_sign[k]) {
			snprintf(key, sizeof key, "console_custom%d.sign", k + 1);
			conf_set(a->conf, key, n->cc_sign[k] ? desk_console_sign_name(n->cc_sign[k]) : NULL);
		}
		if (n->cc_cap[k] != w->cc_cap[k]) {
			snprintf(key, sizeof key, "console_custom%d.cap", k + 1);
			conf_set(a->conf, key, n->cc_cap[k] != DESK_CCL_WHITE ? desk_console_lens_name(n->cc_cap[k]) : NULL);
		}
		if (n->cc_desk[k] != w->cc_desk[k]) {
			snprintf(key, sizeof key, "console_custom%d.desk", k + 1);
			conf_set(a->conf, key, n->cc_desk[k] >= 0 ? DESKKEY_VALS[n->cc_desk[k]] : NULL);
		}
		if (strcmp(n->cc_run[k], w->cc_run[k])) {
			snprintf(key, sizeof key, "console_custom%d.run", k + 1);
			conf_set(a->conf, key, n->cc_run[k][0] ? n->cc_run[k] : NULL);
		}
	}
	for (int k = 0; k < DESK_CC_CUSTOM_SWS; k++) {
		char key[64];
		const struct layout *n = &a->now, *w = &a->was;
		if (strcmp(n->cc_sword[k], w->cc_sword[k])) {
			snprintf(key, sizeof key, "console_switch%d.word", k + 1);
			conf_set(a->conf, key, n->cc_sword[k][0] ? n->cc_sword[k] : NULL);
		}
		if (n->cc_lamp[k] != w->cc_lamp[k]) {
			snprintf(key, sizeof key, "console_switch%d.lamp", k + 1);
			conf_set(a->conf, key, n->cc_lamp[k] != DESK_CCL_WHITE ? desk_console_lens_name(n->cc_lamp[k]) : NULL);
		}
		if (strcmp(n->cc_on[k], w->cc_on[k])) {
			snprintf(key, sizeof key, "console_switch%d.on", k + 1);
			conf_set(a->conf, key, n->cc_on[k][0] ? n->cc_on[k] : NULL);
		}
		if (strcmp(n->cc_off[k], w->cc_off[k])) {
			snprintf(key, sizeof key, "console_switch%d.off", k + 1);
			conf_set(a->conf, key, n->cc_off[k][0] ? n->cc_off[k] : NULL);
		}
	}
	if (a->now.cc_size != a->was.cc_size) {
		conf_set(a->conf, "console_size", CCSIZE_VALS[a->now.cc_size]);
	}
	if (a->now.cc_finish != a->was.cc_finish) {
		conf_set(a->conf, "console_finish", CCFIN_VALS[a->now.cc_finish]);
	}
	if (a->now.cc_wood != a->was.cc_wood) {
		conf_set(a->conf, "console_wood", CCWOOD_VALS[a->now.cc_wood]);
	}
	for (int k = 0; k < DESK_CCT_COUNT; k++) {
		bool now = (a->now.cc_at_set >> k) & 1, was = (a->was.cc_at_set >> k) & 1;
		bool pn = (a->now.cc_at_panel >> k) & 1, pw = (a->was.cc_at_panel >> k) & 1;
		if (now == was && (!now || (a->now.cc_at_u[k] == a->was.cc_at_u[k]
			&& a->now.cc_at_s[k] == a->was.cc_at_s[k] && pn == pw))) {
			continue;
		}
		char key[64], b[48];
		snprintf(key, sizeof key, "console_at.%s", DESK_CCT_NAMES[k]);
		snprintf(b, sizeof b, "%.2f %.2f%s", a->now.cc_at_u[k] / 100.0, a->now.cc_at_s[k] / 100.0,
			pn ? " panel" : "");
		conf_set(a->conf, key, now ? b : NULL);
	}
	for (int k = 0; k < DESK_CCN_COUNT; k++) {
		bool now = (a->now.cc_pat_set >> k) & 1, was = (a->was.cc_pat_set >> k) & 1;
		if (now == was && (!now || (a->now.cc_pat_u[k] == a->was.cc_pat_u[k]
			&& a->now.cc_pat_s[k] == a->was.cc_pat_s[k]))) {
			continue;
		}
		char key[64], b[48];
		snprintf(key, sizeof key, "console_at.%s", DESK_CCN_NAMES[k]);
		if (k == DESK_CCN_LID) {
			snprintf(b, sizeof b, "%.2f", a->now.cc_pat_u[k] / 100.0);
		} else {
			snprintf(b, sizeof b, "%.2f %.2f", a->now.cc_pat_u[k] / 100.0, a->now.cc_pat_s[k] / 100.0);
		}
		conf_set(a->conf, key, now ? b : NULL);
	}
	for (int k = 0; k < DESK_CCZ_COUNT; k++) {
		if (a->now.cc_scale[k] == a->was.cc_scale[k]) {
			continue;
		}
		char key[64], b[32];
		snprintf(key, sizeof key, "console_scale.%s", DESK_CCZ_NAMES[k]);
		snprintf(b, sizeof b, "%.2f", a->now.cc_scale[k] / 100.0);
		conf_set(a->conf, key, a->now.cc_scale[k] ? b : NULL);
	}
	/* (2026-12-16) the clock */
	const struct layout *ln = &a->now, *lw = &a->was;
	if (ln->ck_case != lw->ck_case) {
		conf_set(a->conf, "clock_case", DESK_CKC_NAMES[ln->ck_case]);
	}
	if (ln->ck_display != lw->ck_display) {
		conf_set(a->conf, "clock_display", DESK_CKD_NAMES[ln->ck_display]);
	}
	if (memcmp(ln->ck_keys, lw->ck_keys, sizeof ln->ck_keys)) {
		char b[96];
		snprintf(b, sizeof b, "%s %s %s %s", DESK_CKK_NAMES[ln->ck_keys[0]], DESK_CKK_NAMES[ln->ck_keys[1]],
			DESK_CKK_NAMES[ln->ck_keys[2]], DESK_CKK_NAMES[ln->ck_keys[3]]);
		conf_set(a->conf, "clock_keys", b);
	}
	if (ln->ck_12h != lw->ck_12h) {
		conf_set(a->conf, "clock", ln->ck_12h ? "12h" : "24h");
	}
	if (ln->ck_seconds != lw->ck_seconds) {
		conf_set(a->conf, "clock_seconds", ln->ck_seconds ? "on" : "off");
	}
	if (ln->ck_colon != lw->ck_colon) {
		conf_set(a->conf, "clock_colon", ln->ck_colon ? "blink" : "steady");
	}
	if (memcmp(ln->ck_town, lw->ck_town, sizeof ln->ck_town) || memcmp(ln->ck_zone, lw->ck_zone, sizeof ln->ck_zone)) {
		char b[400] = "";
		for (int i = 0; i < DESK_CK_TOWNS; i++) {
			size_t l = strlen(b);
			snprintf(b + l, sizeof b - l, "%s%s", i ? " " : "", ln->ck_town[i] >= 0 ? DESK_CK_TOWN[ln->ck_town[i]].key
				: ln->ck_zone[i]);
		}
		conf_set(a->conf, "clock_world", b);
	}
	a->written = true;
}

/* ---- drawing ---- */

static const double INK[3] = { 0.93, 0.96, 1.0 };
static const double RED[3] = { 1.0, 0.42, 0.30 };
/* what is drawn in: the drawing's white, or, on a tag tied to one of the user's own, a pencil */
static const double *g_ink = INK;

static void ink(cairo_t *cr, double width, double alpha)
{
	cairo_new_path(cr);
	cairo_set_source_rgba(cr, g_ink[0], g_ink[1], g_ink[2], alpha);
	cairo_set_line_width(cr, width);
	cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
	cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
	cairo_set_dash(cr, NULL, 0, 0);
}

static void dashed(cairo_t *cr, double on, double off)
{
	double d[2] = { on, off };
	cairo_set_dash(cr, d, 2, 0);
}

static void line(cairo_t *cr, double x0, double y0, double x1, double y1, double w, double a)
{
	ink(cr, w, a);
	cairo_move_to(cr, x0, y0);
	cairo_line_to(cr, x1, y1);
	cairo_stroke(cr);
}

static void rect(cairo_t *cr, double x, double y, double w, double h, double lw, double a)
{
	ink(cr, lw, a);
	cairo_rectangle(cr, x, y, w, h);
	cairo_stroke(cr);
}

static void circle(cairo_t *cr, double x, double y, double r, double lw, double a)
{
	ink(cr, lw, a);
	cairo_new_sub_path(cr);
	cairo_arc(cr, x, y, r, 0, 2 * M_PI);
	cairo_stroke(cr);
}

static void rrect_path(cairo_t *cr, double x, double y, double w, double h, double r)
{
	cairo_new_sub_path(cr);
	cairo_arc(cr, x + w - r, y + r, r, -M_PI / 2, 0);
	cairo_arc(cr, x + w - r, y + h - r, r, 0, M_PI / 2);
	cairo_arc(cr, x + r, y + h - r, r, M_PI / 2, M_PI);
	cairo_arc(cr, x + r, y + r, r, M_PI, 3 * M_PI / 2);
	cairo_close_path(cr);
}

/* What was printed on the sheet before it was drawn on -- its title block's name, what to sign, the stamp: in
 * the printed face, upper case, a little spaced */
static double text_printed(cairo_t *cr, const char *s, double x, double y, double size, bool bold, double spacing,
	int align, const double rgb[3], double alpha)
{
	PangoLayout *lay = pango_cairo_create_layout(cr);
	PangoFontDescription *fd = pango_font_description_new();
	pango_font_description_set_family(fd, desk_font_family_wide(DESK_FONT_ENGRAVE, s));
	pango_font_description_set_absolute_size(fd, size * PANGO_SCALE);
	pango_font_description_set_weight(fd, bold ? PANGO_WEIGHT_BOLD : PANGO_WEIGHT_NORMAL);
	pango_font_description_set_stretch(fd, PANGO_STRETCH_CONDENSED);
	pango_layout_set_font_description(lay, fd);
	pango_font_description_free(fd);
	if (spacing > 0) {
		PangoAttrList *at = pango_attr_list_new();
		pango_attr_list_insert(at, pango_attr_letter_spacing_new((int)(spacing * PANGO_SCALE)));
		pango_layout_set_attributes(lay, at);
		pango_attr_list_unref(at);
	}
	pango_layout_set_text(lay, s, -1);
	int w, h;
	pango_layout_get_pixel_size(lay, &w, &h);
	double xx = align == 1 ? x - w * 0.5 : align == 2 ? x - w : x;
	cairo_set_source_rgba(cr, rgb[0], rgb[1], rgb[2], alpha);
	cairo_move_to(cr, xx, y);
	pango_cairo_show_layout(cr, lay);
	g_object_unref(lay);
	return w;
}

/* ---- the drawing's lettering, by hand (2026-12-14) ----
 *
 * Lettered as a draftsman letters (lettering.c: capitals, figures, marks, each a little different), and what
 * it has no letters for -- Japanese and the rest -- written in the hand face (fonts.c's hand: Klee One and the
 * like), on the same line. A line is lettered the same way every time it is drawn (from its words: the sheet
 * on top is drawn every frame), and stands where the printed face stood: its foot where the print's was. */

/* the foot of a line below its top, and a line's height, as parts of its size: where the printed face had
 * them (measured once) */
static double g_foot, g_line_h;
static cairo_t *g_hand_measure;   /* (to measure what is written in the hand face on, drawn on nothing) */

static void print_measure(void)
{
	if (g_foot > 0.0) {
		return;
	}
	cairo_surface_t *im = cairo_image_surface_create(CAIRO_FORMAT_A8, 4, 4);
	cairo_t *cr = cairo_create(im);
	g_hand_measure = cairo_reference(cr);
	PangoLayout *lay = pango_cairo_create_layout(cr);
	PangoFontDescription *fd = pango_font_description_new();
	pango_font_description_set_family(fd, desk_font_family(DESK_FONT_ENGRAVE, "HX"));
	pango_font_description_set_absolute_size(fd, 100.0 * PANGO_SCALE);
	pango_font_description_set_stretch(fd, PANGO_STRETCH_CONDENSED);
	pango_layout_set_font_description(lay, fd);
	pango_font_description_free(fd);
	pango_layout_set_text(lay, "HX", -1);
	int w, h;
	pango_layout_get_pixel_size(lay, &w, &h);
	g_foot = pango_layout_get_baseline(lay) / (double)PANGO_SCALE / 100.0;
	g_line_h = h / 100.0;
	g_object_unref(lay);
	cairo_destroy(cr);
	cairo_surface_destroy(im);
	if (!(g_foot > 0.3 && g_foot < 1.5)) {
		g_foot = 0.93;
	}
	if (!(g_line_h > 0.8 && g_line_h < 2.0)) {
		g_line_h = 1.16;
	}
}

static uint32_t words_seed(const char *s, size_t n)
{
	uint32_t h = 2166136261u;
	for (size_t i = 0; i < n; i++) {
		h = (h ^ (unsigned char)s[i]) * 16777619u;
	}
	return h;
}

/* one character of s at *i (n long) and on past it */
static uint32_t utf8_next(const char *s, size_t n, size_t *i)
{
	const unsigned char *p = (const unsigned char *)s + *i;
	uint32_t c = p[0];
	int len = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
	if (len == 1 || *i + (size_t)len > n) {
		(*i)++;
		return c;
	}
	c &= len == 2 ? 0x1F : len == 3 ? 0x0F : 0x07;
	for (int k = 1; k < len; k++) {
		c = (c << 6) | (p[k] & 0x3F);
	}
	*i += (size_t)len;
	return c;
}

/* The first n bytes of s written in the hand face, its foot at y from x (cr NULL: only measured): how far
 * across. (Japanese and the like: its strokes heavier than the face's regular -- white on the blue, small --
 * and a little bigger, its letters not spaced as the capitals are: a hand does not space kana) */
static double hand_face(cairo_t *cr, const char *s, size_t n, double x, double y, double size, bool bold,
	double spacing)
{
	char buf[512];
	if (n >= sizeof buf) {
		n = sizeof buf - 1;
	}
	memcpy(buf, s, n);
	buf[n] = '\0';
	PangoLayout *lay = pango_cairo_create_layout(cr ? cr : g_hand_measure);
	PangoFontDescription *fd = pango_font_description_new();
	pango_font_description_set_family(fd, desk_font_family_wide(DESK_FONT_HAND, buf));
	pango_font_description_set_absolute_size(fd, size * 1.06 * PANGO_SCALE);
	pango_font_description_set_weight(fd, bold ? PANGO_WEIGHT_BOLD : PANGO_WEIGHT_SEMIBOLD);
	pango_layout_set_font_description(lay, fd);
	pango_font_description_free(fd);
	if (spacing > 0) {
		PangoAttrList *at = pango_attr_list_new();
		pango_attr_list_insert(at, pango_attr_letter_spacing_new((int)(spacing * 0.3 * PANGO_SCALE)));
		pango_layout_set_attributes(lay, at);
		pango_attr_list_unref(at);
	}
	pango_layout_set_text(lay, buf, -1);
	int w, h;
	pango_layout_get_pixel_size(lay, &w, &h);
	if (cr) {
		cairo_move_to(cr, x, y - pango_layout_get_baseline(lay) / (double)PANGO_SCALE);
		pango_cairo_show_layout(cr, lay);
	}
	g_object_unref(lay);
	return w;
}

/* The first n bytes of s as the hand writes them, its foot at y from x: how far across (cr NULL: only that).
 * In runs: what is lettered, and what is written in the hand face. */
static double hand_line(cairo_t *cr, const char *s, size_t n, double x, double y, double size, bool bold,
	double spacing)
{
	uint32_t seed = words_seed(s, n);
	double pen = bold ? fmax(1.05, 0.105 * size) : fmax(0.85, 0.085 * size);
	double xx = x;
	size_t i = 0;
	int run = 0;
	while (i < n) {
		size_t at = i, j = i;
		uint32_t c = utf8_next(s, n, &j);
		bool lettered = desk_letter_has(c);
		/* (the run: as far as the next that is the other way) */
		i = j;
		while (i < n) {
			size_t k = i;
			uint32_t d = utf8_next(s, n, &k);
			/* (a space goes with what is on either side of it) */
			if (d != ' ' && desk_letter_has(d) != lettered) {
				break;
			}
			i = k;
		}
		if (run > 0) {
			xx += spacing;
		}
		if (lettered) {
			xx += desk_letter_run(cr, s + at, i - at, xx, y, size, spacing, pen, seed + 977u * (unsigned)run);
		} else {
			xx += hand_face(cr, s + at, i - at, xx, y, size, bold, spacing);
		}
		run++;
	}
	return xx - x;
}

/* lettering: the drawing's own, upper case, a little spaced -- by hand (hand_line) */
static double text(cairo_t *cr, const char *s, double x, double y, double size, bool bold, double spacing,
	int align, const double rgb[3], double alpha)
{
	print_measure();
	size_t n = strlen(s);
	double w = hand_line(NULL, s, n, 0.0, 0.0, size, bold, spacing);
	if (alpha > 0.0) {
		double xx = align == 1 ? x - w * 0.5 : align == 2 ? x - w : x;
		cairo_set_source_rgba(cr, rgb[0], rgb[1], rgb[2], alpha);
		hand_line(cr, s, n, xx, y + g_foot * size, size, bold, spacing);
	}
	return w;
}

/* A word as the drawing letters it: TR'd, then upper-cased where the
 * language has cases. */
static void upper(const char *s, char *out, size_t n)
{
	size_t k = 0;
	for (const unsigned char *p = (const unsigned char *)s; *p && k + 1 < n; p++) {
		if (*p < 0x80) {
			out[k++] = (char)toupper(*p);
		} else if (*p == 0xC3 && p[1] >= 0xA0 && p[1] <= 0xBE && p[1] != 0xB7 && k + 2 < n) {
			/* (2026-12-14 on a tab) a Latin letter with its mark, à .. þ (not ÷): À .. Þ */
			out[k++] = (char)0xC3;
			out[k++] = (char)(p[1] - 0x20);
			p++;
		} else if (*p == 0xC3 && p[1] == 0x9F && k + 2 < n) {
			/* ß: SS, as it is in capitals */
			out[k++] = 'S';
			out[k++] = 'S';
			p++;
		} else if (*p == 0xC5 && p[1] == 0x93 && k + 2 < n) {
			/* œ: Œ */
			out[k++] = (char)0xC5;
			out[k++] = (char)0x92;
			p++;
		} else {
			out[k++] = (char)*p;
		}
	}
	out[k] = '\0';
}

static double say(cairo_t *cr, const char *key, double x, double y, double size, bool bold, int align,
	double alpha)
{
	char u[256];
	upper(TR(key), u, sizeof u);
	return text(cr, u, x, y, size, bold, 1.2, align, g_ink, alpha);
}

/* A note in the drawing's letters, broken into lines width across -- at its spaces, or between any two of
 * the letters of a language written without them -- how tall it came out. (Where it breaks is kept for the
 * next frames: the sheet on top is drawn every frame.) */
#define WRAP_KEPT 12
/* (from the end of a word to the start of the next, lettered, as a part of the size: lettering.c GAP and SPACE
 * of its capitals' 0.7 -- a word measured alone has not its last letter's gap) */
#define SPACE_W 0.50
static struct {
	char text[512];
	double size, width;
	int lines;
	unsigned short from[24], to[24];
} g_wraps[WRAP_KEPT];
static int g_wrap_next;

static double say_wrap(cairo_t *cr, const char *key, double x, double y, double size, double width, double alpha)
{
	char u[512];
	upper(TR(key), u, sizeof u);
	print_measure();
	int kept = -1;
	for (int k = 0; k < WRAP_KEPT && kept < 0; k++) {
		if (g_wraps[k].size == size && g_wraps[k].width == width && !strcmp(g_wraps[k].text, u)) {
			kept = k;
		}
	}
	if (kept < 0) {
		kept = g_wrap_next;
		g_wrap_next = (g_wrap_next + 1) % WRAP_KEPT;
		snprintf(g_wraps[kept].text, sizeof g_wraps[kept].text, "%s", u);
		g_wraps[kept].size = size;
		g_wraps[kept].width = width;
		g_wraps[kept].lines = 0;
		size_t n = strlen(u), start = 0;
		while (start < n && g_wraps[kept].lines < 24) {
			while (start < n && u[start] == ' ') {
				start++;
			}
			if (start >= n) {
				break;
			}
			/* (word by word -- each measured alone, near enough -- as far as it goes in) */
			size_t i = start, end = start, next = start;
			double run = 0.0;
			while (i < n) {
				size_t j = i;
				uint32_t c = utf8_next(u, n, &j);
				bool wide = c >= 0x2E80;
				size_t k = j;
				if (!wide) {
					while (k < n && u[k] != ' ') {
						size_t m = k;
						uint32_t d = utf8_next(u, n, &m);
						if (d >= 0x2E80) {
							break;
						}
						k = m;
					}
				}
				double w = hand_line(NULL, u + i, k - i, 0.0, 0.0, size, false, 0.0);
				/* (a little short of the width: each line is lettered a little differently from its words) */
				if (run + w > width * 0.96 && end > start) {
					break;
				}
				run += w;
				end = k;
				next = k;
				/* (and the space after it) */
				while (next < n && u[next] == ' ') {
					next++;
					run += SPACE_W * size;
				}
				i = next;
			}
			if (end == start) {
				/* (one word longer than the line: as it is) */
				end = next = i > start ? i : n;
			}
			g_wraps[kept].from[g_wraps[kept].lines] = (unsigned short)start;
			g_wraps[kept].to[g_wraps[kept].lines] = (unsigned short)end;
			g_wraps[kept].lines++;
			start = next;
		}
	}
	double step = size * (g_line_h + 0.35);
	int lines = g_wraps[kept].lines;
	if (cr && alpha > 0.0) {
		cairo_set_source_rgba(cr, g_ink[0], g_ink[1], g_ink[2], alpha);
		for (int l = 0; l < lines; l++) {
			hand_line(cr, u + g_wraps[kept].from[l], (size_t)(g_wraps[kept].to[l] - g_wraps[kept].from[l]), x,
				y + l * step + g_foot * size, size, false, 0.0);
		}
	}
	return lines > 0 ? lines * size * g_line_h + (lines - 1) * size * 0.35 : 0.0;
}

static void seg_digit(cairo_t *cr, double x, double y, double w, double h, int d, double lw)
{
	static const char *const ON[10] = { "abcdef", "bc", "abged", "abgcd", "fgbc", "afgcd", "afgedc", "abc",
		"abcdefg", "abcdfg" };
	const double g = 1.2;
	for (const char *s = ON[d]; *s; s++) {
		double x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		switch (*s) {
		case 'a': x0 = x + g; y0 = y; x1 = x + w - g; y1 = y; break;
		case 'g': x0 = x + g; y0 = y + h / 2; x1 = x + w - g; y1 = y + h / 2; break;
		case 'd': x0 = x + g; y0 = y + h; x1 = x + w - g; y1 = y + h; break;
		case 'f': x0 = x; y0 = y + g; x1 = x; y1 = y + h / 2 - g; break;
		case 'b': x0 = x + w; y0 = y + g; x1 = x + w; y1 = y + h / 2 - g; break;
		case 'e': x0 = x; y0 = y + h / 2 + g; x1 = x; y1 = y + h - g; break;
		default: x0 = x + w; y0 = y + h / 2 + g; x1 = x + w; y1 = y + h - g; break;
		}
		line(cr, x0, y0, x1, y1, lw, 0.95);
	}
}

static void st_clock(cairo_t *cr, double x, double y, double w, double h)
{
	ink(cr, 1.6, 0.92);
	rrect_path(cr, x, y, w, h, 4);
	cairo_stroke(cr);
	ink(cr, 1.0, 0.92);
	rrect_path(cr, x + w * 0.04, y + h * 0.16, w * 0.64, h * 0.68, 2);
	cairo_stroke(cr);
	double dh = h * 0.42, dw = dh * 0.5, gx = x + w * 0.08, gy = y + h * 0.29;
	int digits[4] = { 0, 0, 2, 7 };
	for (int i = 0; i < 4; i++) {
		seg_digit(cr, gx + i * dw * 1.7 + (i >= 2 ? dw * 0.8 : 0), gy, dw, dh, digits[i], fmax(1.0, h / 30));
	}
	for (int r = 0; r < 2; r++) {
		for (int c = 0; c < 2; c++) {
			ink(cr, 0.9, 0.92);
			rrect_path(cr, x + w * 0.72 + c * w * 0.14, y + h * 0.18 + r * h * 0.34, w * 0.12, h * 0.28, 1.5);
			cairo_stroke(cr);
		}
	}
}

static void st_post(cairo_t *cr, double x, double y, double w, double h)
{
	double lid = h * 0.16;
	ink(cr, 1.6, 0.92);
	cairo_move_to(cr, x + w * 0.04, y + lid);
	cairo_line_to(cr, x + w * 0.10, y);
	cairo_line_to(cr, x + w * 0.90, y);
	cairo_line_to(cr, x + w * 0.96, y + lid);
	cairo_close_path(cr);
	cairo_stroke(cr);
	rect(cr, x + w * 0.06, y + lid, w * 0.88, h * 0.76 - lid, 1.6, 0.92);
	rect(cr, x + w * 0.24, y + lid + h * 0.08, w * 0.52, h * 0.05, 1.0, 0.92);
	rect(cr, x + w * 0.32, y + lid + h * 0.22, w * 0.36, h * 0.12, 0.9, 0.92);
	for (int i = 0; i < 2; i++) {
		rect(cr, x + w * (i ? 0.80 : 0.12), y + h * 0.76, w * 0.08, h * 0.24, 1.0, 0.92);
	}
}

static void st_console(cairo_t *cr, double x, double y, double w, double h)
{
	double cw = w * 0.055;
	for (int i = 0; i < 2; i++) {
		double sx = i ? x + w - cw : x;
		ink(cr, 1.6, 0.92);
		cairo_move_to(cr, sx, y + h);
		cairo_line_to(cr, sx, y + cw);
		cairo_arc(cr, sx + cw / 2, y + cw, cw / 2, M_PI, 0);
		cairo_line_to(cr, sx + cw, y + h);
		cairo_stroke(cr);
	}
	double fx = x + cw, fy = y + h * 0.08, fw = w - 2 * cw, fh = h * 0.92;
	rect(cr, fx, fy, fw, fh, 1.6, 0.92);
	ink(cr, 0.8, 0.6);
	dashed(cr, 10, 4);
	cairo_move_to(cr, fx + fw / 2, fy + 3);
	cairo_line_to(cr, fx + fw / 2, fy + fh - 3);
	cairo_move_to(cr, fx + 3, fy + fh / 2);
	cairo_line_to(cr, fx + fw - 3, fy + fh / 2);
	cairo_stroke(cr);
	double s = fmin(fw, fh);
	circle(cr, fx + fw * 0.13, fy + fh * 0.25, s * 0.15, 1.3, 0.92);
	rect(cr, fx + fw * 0.27, fy + fh * 0.10, fw * 0.17, fh * 0.26, 1.1, 0.92);
	for (int i = 0; i < 2; i++) {
		rect(cr, fx + fw * (0.56 + i * 0.22), fy + fh * 0.10, fw * 0.17, fh * 0.26, 1.1, 0.92);
		circle(cr, fx + fw * (0.07 + i * 0.12), fy + fh * 0.66, s * 0.05, 1.0, 0.92);
	}
	circle(cr, fx + fw * 0.38, fy + fh * 0.72, s * 0.16, 1.3, 0.92);
	for (int i = 0; i < 2; i++) {
		double yy = fy + fh * (0.60 + i * 0.13);
		line(cr, fx + fw * 0.56, yy, fx + fw * 0.92, yy, 1.0, 0.92);
	}
	for (int i = 0; i < 4; i++) {
		circle(cr, fx + fw * (0.60 + i * 0.09), fy + fh * 0.89, s * 0.035, 1.0, 0.92);
	}
}

static void st_bookcase(cairo_t *cr, double x, double y, double w, double h)
{
	rect(cr, x, y, w, h, 1.6, 0.92);
	line(cr, x, y + h * 0.10, x + w, y + h * 0.10, 1.1, 0.92);
	line(cr, x, y + h * 0.88, x + w, y + h * 0.88, 1.1, 0.92);
	double gap = (w - 16) / 12;
	for (int i = 0; i < 12; i++) {
		double bx = x + 8 + i * gap;
		rect(cr, bx + 2, y + h * 0.20, gap - 5, h * 0.68, 0.9, 0.92);
	}
}

/* the three TVs, each in a box w x h, standing on its foot */
static void st_tv(cairo_t *cr, int look, double x, double y, double w, double h)
{
	if (look == 0) {
		rect(cr, x, y + h * 0.05, w, h * 0.70, 1.6, 0.92);
		rect(cr, x + w * 0.03, y + h * 0.10, w * 0.94, h * 0.60, 0.8, 0.7);
		line(cr, x + w * 0.5, y + h * 0.75, x + w * 0.5, y + h * 0.88, 1.2, 0.92);
		rect(cr, x + w * 0.32, y + h * 0.88, w * 0.36, h * 0.07, 1.1, 0.92);
	} else if (look == 1) {
		ink(cr, 1.6, 0.92);
		rrect_path(cr, x + w * 0.08, y, w * 0.84, h * 0.92, w * 0.10);
		cairo_stroke(cr);
		ink(cr, 1.0, 0.92);
		rrect_path(cr, x + w * 0.16, y + h * 0.08, w * 0.68, h * 0.56, w * 0.08);
		cairo_stroke(cr);
		for (int i = 0; i < 4; i++) {
			line(cr, x + w * 0.20, y + h * (0.70 + i * 0.04), x + w * 0.60, y + h * (0.70 + i * 0.04), 0.8, 0.7);
		}
		circle(cr, x + w * 0.72, y + h * 0.78, w * 0.04, 1.0, 0.92);
		circle(cr, x + w * 0.80, y + h * 0.78, w * 0.04, 1.0, 0.92);
	} else {
		rect(cr, x, y, w, h * 0.86, 1.6, 0.92);
		ink(cr, 1.0, 0.92);
		rrect_path(cr, x + w * 0.06, y + h * 0.10, w * 0.58, h * 0.62, w * 0.06);
		cairo_stroke(cr);
		rect(cr, x + w * 0.70, y + h * 0.10, w * 0.24, h * 0.42, 0.8, 0.8);
		circle(cr, x + w * 0.76, y + h * 0.66, w * 0.03, 1.0, 0.92);
		circle(cr, x + w * 0.88, y + h * 0.66, w * 0.03, 1.0, 0.92);
		for (int i = 0; i < 2; i++) {
			line(cr, x + w * (i ? 0.88 : 0.10), y + h * 0.86, x + w * (i ? 0.88 : 0.10), y + h, 1.2, 0.92);
		}
	}
}

/* the place nearest a carried thing whose middle is at cx (the sheet's measure) */
/* Where the four go with the one in the hand put down where it is (2026-12-22): among the other three, after those whose middles were left of its middle as it was taken up -- each
 * of the others keeping its order, and moving over for it or back into the room it leaves. */
static void carry_target(const struct app *a, int back[3], int *plate)
{
	int row0[4], others[3], row[4], n = 0, at = 0;
	row_from(a->now.back, a->now.plate, row0);
	double x = DESK_U(a->carry_x);
	for (int i = 0; i < 4; i++) {
		if (row0[i] == a->carry) {
			continue;
		}
		at += a->carry_mid0[row0[i]] < x;
		others[n++] = row0[i];
	}
	if (n != 3) {
		memcpy(back, a->now.back, sizeof a->now.back);
		*plate = a->now.plate;
		return;
	}
	for (int i = 0, k = 0; i < 4; i++) {
		row[i] = i == at ? a->carry : others[k++];
	}
	row_to(row, back, plate);
}

/* Each of the four drawn on its way to where it goes: where the layout has it, or with the one in the hand put
 * down where it is -- the others moving over for it as it is carried along -- easing there (in about a tenth of
 * a second); the one in the hand where the hand has it. The first time, there at once. */
#define GLIDE_S 0.075
static void glide_step(struct app *a)
{
	int back[3], plate;
	if (a->carry >= 0) {
		carry_target(a, back, &plate);
	} else {
		memcpy(back, a->now.back, sizeof back);
		plate = a->now.plate;
	}
	row_middles(back, plate, a->glide_to);
	double t = now_s();
	if (!a->glide_set) {
		memcpy(a->glide, a->glide_to, sizeof a->glide);
		a->glide_set = true;
		a->glide_at = t;
		return;
	}
	double k = 1.0 - exp(-fmin(fmax(t - a->glide_at, 0.0), 0.1) / GLIDE_S);
	a->glide_at = t;
	for (int m = 0; m < 4; m++) {
		if (m == a->carry) {
			a->glide[m] = DESK_U(a->carry_x);
			continue;
		}
		a->glide[m] += (a->glide_to[m] - a->glide[m]) * k;
		if (fabs(a->glide_to[m] - a->glide[m]) < 0.004) {
			a->glide[m] = a->glide_to[m];
		}
	}
}

/* whether any of them is still on its way */
static bool gliding(const struct app *a)
{
	for (int m = 0; a->glide_set && m < 4; m++) {
		if (m != a->carry && a->glide[m] != a->glide_to[m]) {
			return true;
		}
	}
	return false;
}

/* how tall each is drawn, from in front */
static const double THING_H[BACK_N] = { 76, 38, 66 };

/* one of the three, standing on the line base, its middle at cx */
static void st_thing(cairo_t *cr, int k, double cx, double base)
{
	double w = BACK_W[k] / 32.0 * 720.0, h = THING_H[k];
	if (k == BACK_CONSOLE) {
		st_console(cr, cx - w / 2, base - h, w, h);
	} else if (k == BACK_CLOCK) {
		st_clock(cr, cx - w / 2, base - h, w, h);
	} else {
		st_post(cr, cx - w / 2, base - h, w, h);
	}
}

/* the revision cloud round a box, in red pencil */
static void cloud(cairo_t *cr, double x, double y, double w, double h, double r)
{
	cairo_new_path(cr);
	cairo_set_source_rgba(cr, RED[0], RED[1], RED[2], 0.95);
	cairo_set_line_width(cr, 1.7);
	cairo_set_dash(cr, NULL, 0, 0);
	double per = 2 * (w + h);
	int n = (int)fmax(8, per / (2 * r));
	double px[256] = { 0 }, py[256] = { 0 };
	n = n > 255 ? 255 : n;
	for (int i = 0; i < n; i++) {
		double d = per * i / n;
		if (d < w) {
			px[i] = x + d;
			py[i] = y;
		} else if (d < w + h) {
			px[i] = x + w;
			py[i] = y + d - w;
		} else if (d < 2 * w + h) {
			px[i] = x + w - (d - w - h);
			py[i] = y + h;
		} else {
			px[i] = x;
			py[i] = y + h - (d - 2 * w - h);
		}
	}
	double cx = x + w / 2, cy = y + h / 2;
	cairo_move_to(cr, px[0], py[0]);
	for (int i = 0; i < n; i++) {
		int j = (i + 1) % n;
		double mx = (px[i] + px[j]) / 2 - cx, my = (py[i] + py[j]) / 2 - cy;
		double nx = py[j] - py[i], ny = -(px[j] - px[i]);
		double ln = hypot(nx, ny);
		ln = ln > 0 ? ln : 1;
		nx /= ln;
		ny /= ln;
		if (nx * mx + ny * my < 0) {
			nx = -nx;
			ny = -ny;
		}
		cairo_curve_to(cr, px[i] + nx * r, py[i] + ny * r, px[j] + nx * r, py[j] + ny * r, px[j], py[j]);
	}
	cairo_stroke(cr);
}

static void hit_add(struct app *a, double x, double y, double w, double h, int kind, int value)
{
	if (!a->no_hits && a->nhits < HITS_MAX) {
		a->hits[a->nhits++] = (struct hit){ x, y, w, h, kind, value };
	}
}

static bool is_hot(const struct app *a, int kind, int value)
{
	return a->hot >= 0 && a->hot_kind == kind && a->hot_value == value;
}

/* a choice in the parts: its word in a box, ringed when chosen, the hand's
 * light when under it */
static double choice(cairo_t *cr, struct app *a, const char *word, double x, double y, int kind, int value,
	bool chosen)
{
	char u[96];
	upper(TR(word), u, sizeof u);
	double w = text(cr, u, -1000, -1000, 10.5, true, 1.0, 0, g_ink, 0.0) + 18;
	if (is_hot(a, kind, value)) {
		cairo_set_source_rgba(cr, g_ink[0], g_ink[1], g_ink[2], 0.10);
		cairo_rectangle(cr, x, y, w, 22);
		cairo_fill(cr);
	}
	rect(cr, x, y, w, 22, chosen ? 1.6 : 0.8, chosen ? 0.95 : 0.55);
	text(cr, u, x + w / 2, y + 4, 10.5, true, 1.0, 1, g_ink, chosen ? 1.0 : 0.75);
	hit_add(a, x, y, w, 22, kind, value);
	return w;
}

/* ---- the paper as paper (2026-12-13) ----
 *
 * The sheet has been handled: its long edges are not quite straight and are nicked here and there,
 * a small tear has been started in the bottom edge, its bottom right corner has been folded over and
 * left so, and its bottom left has curled up off the desk -- a longer, softer shadow under it, and the
 * light along the curl. It was folded to go in a drawer once, and the folds still show. The same every
 * time: the noise comes from fixed seeds. Other sheets of the set lie under it, a little out of line. */

/* a smooth wobble along an edge, -1 .. 1, from a seed */
static double edge_noise(unsigned seed, double t)
{
	double f = floor(t);
	double a = 0.0, b = 0.0;
	for (int k = 0; k < 2; k++) {
		uint32_t h = (uint32_t)((int64_t)f + k) * 2654435761u ^ seed * 40503u;
		h ^= h >> 15;
		h *= 2246822519u;
		h ^= h >> 13;
		double v = (h & 0xffffu) / 32767.5 - 1.0;
		if (k) {
			b = v;
		} else {
			a = v;
		}
	}
	double u = t - f;
	u = u * u * (3.0 - 2.0 * u);
	return a + (b - a) * u;
}

/* a nick in an edge at t: how deep (0 most of the way), a few short ones where the seed puts them */
static double edge_nick(unsigned seed, double t)
{
	static const double AT[3][3] = { { 0.18, 5.0, 2.2 }, { 0.47, 3.5, 1.6 }, { 0.83, 6.0, 2.6 } };
	double d = 0.0;
	for (int k = 0; k < 3; k++) {
		double c = AT[k][0] + 0.05 * (double)((seed >> (k * 3)) & 7u) / 7.0;
		double w = AT[k][1] / 1000.0;
		double x = fabs(t - c) / w;
		if (x < 1.0) {
			d = fmax(d, AT[k][2] * (1.0 - x) * (0.7 + 0.3 * fabs(edge_noise(seed + 7u, t * 900.0))));
		}
	}
	return d;
}

#define FOLD_W 46.0    /* the folded corner's legs (the most of them: see SHEET_WEAR) */
/* Each sheet of the set worn its own way (2026-12-14; they had been
 * all three torn in one place, curled as much, their corners folded as far): its folded corner's legs, how
 * much its near corner has curled and drawn in (seen from above), where along its bottom edge it is torn and
 * how deep */
static const struct {
	double fold_w, curl, tear_at, tear;
} SHEET_WEAR[N_PAGE] = { { 46.0, 5.0, 0.37, 1.0 }, { 33.0, 2.6, 0.71, 0.55 }, { 39.0, 6.4, 0.16, 1.25 },
	{ 41.0, 3.7, 0.56, 0.80 } };

static int wear_of(int page)
{
	return page >= 0 && page < N_PAGE ? page : 0;
}

/* where each sheet was folded, as paper.py folds it (FOLDS there): three down its length and one across,
 * as parts of its width and of its length (its front's are drawn by paper_face without the pictures, its
 * back's by roll_ready) */
static const double FOLD_DOWN[N_PAGE][3] = { { 0.252, 0.497, 0.748 }, { 0.246, 0.503, 0.756 },
	{ 0.255, 0.501, 0.744 }, { 0.249, 0.498, 0.752 } };
static const double FOLD_ACROSS[N_PAGE] = { 0.508, 0.493, 0.512, 0.497 };

/* ---- the pages' tabs (2026-12-14; asked, the pages' tabs on top and the parts list's at the side, as it is) ----
 *
 * The set is no longer a roll unrolled from under a bar: its three sheets lie one on another on the desk, and
 * each has a tab standing up from its top edge, cut with it, its page's name printed on it -- each page's a
 * little further along than the one before, as a set of dividers' are, so that all three stand up over the
 * pile whichever is on top: the top one's in front, the others' behind its edge. Pressing one takes that
 * sheet out from under the pile and puts it on top (pile_move). */
#define TAB_H 21.0       /* how far a tab stands up from the edge */
#define TAB_SLANT 7.0    /* how far its sides lean in, foot to shoulder */
#define TAB_FOOT 4.0     /* the round at either foot, where it comes up out of the edge */
#define TAB_PAD 15.0     /* from its sides to its name */
#define TAB_GAP 10.0     /* from one tab's foot to the next's */
#define TAB_X0 40.0      /* along the sheet: where the first one's near foot is */
#define PIC_TOP 30.0     /* (the room over the sheet in its pictures, for its tab) */
static const char *const PAGE_WORD[N_PAGE] = { "page|Room", "page|Bookcase", "page|Control Panel", "page|Clock" };
static double g_tab_x0[N_PAGE], g_tab_x1[N_PAGE];   /* each page's tab along the sheet: where its sides come up */

/* where the tabs are along the top: each as long as its name wants, on m */
static void tabs_measure(cairo_t *m)
{
	double x = TAB_X0;
	for (int k = 0; k < N_PAGE; k++) {
		char u[96];
		upper(TR(PAGE_WORD[k]), u, sizeof u);
		double w = text(m, u, -1000, -1000, 10.5, true, 1.0, 0, g_ink, 0.0) + 2.0 * (TAB_PAD + TAB_SLANT);
		g_tab_x0[k] = x + TAB_FOOT;
		g_tab_x1[k] = g_tab_x0[k] + w;
		x = g_tab_x1[k] + TAB_FOOT + TAB_GAP;
	}
}

/* a page's tab, along on from where the path is: from its near foot on the edge at y0, up its leaning side
 * over a round shoulder, across, and down to its far foot */
static void tab_add(cairo_t *cr, int page, double y0)
{
	double a0 = g_tab_x0[page], a1 = g_tab_x1[page], top = y0 - TAB_H, e = y0 + 0.5;
	cairo_line_to(cr, a0 - TAB_FOOT, e);
	cairo_curve_to(cr, a0 - TAB_FOOT * 0.3, e, a0 + 0.4, y0 - 2.0, a0 + 1.6, y0 - 5.0);
	cairo_line_to(cr, a0 + TAB_SLANT - 2.6, top + 3.6);
	cairo_curve_to(cr, a0 + TAB_SLANT - 1.6, top + 1.0, a0 + TAB_SLANT, top, a0 + TAB_SLANT + 2.8, top);
	cairo_line_to(cr, a1 - TAB_SLANT - 2.8, top);
	cairo_curve_to(cr, a1 - TAB_SLANT, top, a1 - TAB_SLANT + 1.6, top + 1.0, a1 - TAB_SLANT + 2.6, top + 3.6);
	cairo_line_to(cr, a1 - 1.6, y0 - 5.0);
	cairo_curve_to(cr, a1 - 0.4, y0 - 2.0, a1 + TAB_FOOT * 0.3, e, a1 + TAB_FOOT, e);
}

/* the tab alone, closed along the edge it stands on */
static void tab_path(cairo_t *cr, int page)
{
	double y0 = SHEET_M * 0.5;
	cairo_new_path(cr);
	cairo_move_to(cr, g_tab_x0[page] - TAB_FOOT, y0 + 0.5);
	tab_add(cr, page, y0);
	cairo_close_path(cr);
}

/* The sheet's outline (page's: its edges as seed has them, the other sheets of the set under it their own),
 * h of it, its tab standing up from its top edge, its folded corner cut off when fold */
static void sheet_path(cairo_t *cr, double h, unsigned seed, bool fold, int page)
{
	double x0 = 6.0, y0 = SHEET_M * 0.5, x1 = VW - 6.0, y1 = y0 + h;
	double W = x1 - x0;
	int wr = wear_of(page);
	double fold_w = SHEET_WEAR[wr].fold_w, curl = SHEET_WEAR[wr].curl;
	cairo_new_path(cr);
	cairo_move_to(cr, x0, y0 + 0.7);
	/* along the top, rightwards: not quite straight either (2026-12-14: under the bar it was not seen), and
	 * its tab up out of it */
	for (double x = x0 + 7.0; x < x1 - 4.0; x += 7.0) {
		if (page >= 0 && page < N_PAGE && x > g_tab_x0[page] - TAB_FOOT - 7.0 && x < g_tab_x1[page] + TAB_FOOT) {
			tab_add(cr, page, y0);
			x = g_tab_x1[page] + TAB_FOOT;
			continue;
		}
		cairo_line_to(cr, x, y0 + 0.7 + 0.6 * edge_noise(seed + 5u, x * 0.04));
	}
	cairo_line_to(cr, x1, y0 + 0.7);
	/* down the right edge */
	double yend = y1 - (fold ? fold_w : 0.0);
	for (double y = y0 + 8.0; y < yend; y += 7.0) {
		double t = (y - y0) / fmax(h, 1.0);
		cairo_line_to(cr, x1 - 0.7 - 0.6 * edge_noise(seed, y * 0.04) - edge_nick(seed, t), y);
	}
	if (fold) {
		/* the fold, straight */
		cairo_line_to(cr, x1, yend);
		cairo_line_to(cr, x1 - fold_w, y1);
	} else {
		cairo_line_to(cr, x1, y1);
	}
	/* along the bottom, leftwards, the tear in it */
	for (double x = x1 - (fold ? fold_w : 0.0) - 7.0; x > x0 + 10.0; x -= 6.0) {
		double t = (x - x0) / W;
		double tear = 0.0;
		double dt = fabs(t - SHEET_WEAR[wr].tear_at) * W;
		if (dt < 9.0) {
			/* a V cut in, ragged */
			tear = ((9.0 - dt) * 1.15 + 1.2 * edge_noise(seed + 3u, x * 0.9)) * SHEET_WEAR[wr].tear;
		}
		cairo_line_to(cr, x, y1 - 0.8 - 0.7 * edge_noise(seed + 1u, x * 0.035) - tear);
	}
	/* the curled corner: drawn in a little where it has lifted */
	cairo_line_to(cr, x0 + curl, y1 - curl * 0.6);
	/* up the left edge */
	for (double y = y1 - 14.0; y > y0 + 6.0; y -= 7.0) {
		double t = (y - y0) / fmax(h, 1.0);
		double lift = fmax(0.0, 1.0 - (y1 - y) / 90.0) * curl;
		cairo_line_to(cr, x0 + 0.7 + 0.6 * edge_noise(seed + 2u, y * 0.04) + edge_nick(seed * 3u + 1u, t) + lift, y);
	}
	cairo_close_path(cr);
}

/* (2026-12-13) The paper as Blender pictures it
 * (art/blueprint/paper.py): its colour alone -- the Prussian blue uneven as a print's is, its fibres --
 * and the light on it alone: the lamp up on the left, the cockle the damp of printing left, the two folds.
 * The colour is the paper; what is drawn is drawn on it; and the light is laid over both, so the lines
 * are in the same light the paper is (paper_lit). Without them, the paper is drawn as it was. */
/* (2026-12-14) one of each for each sheet of the set, folded and worn its
 * own way: bp-albedo-N.png, bp-light-N.png, N its page */
static cairo_surface_t *g_albedo[N_PAGE], *g_light[N_PAGE];
/* (each made at the size the sheet is on the screen, once for each size: the 2048 of them brought down to
 * it every frame was most of a frame) */
static int g_pics_w, g_pics_h;
static bool g_pics_missing;

static cairo_surface_t *paper_picture_at(const char *file, int w, int h, cairo_format_t fmt)
{
	char path[PATH_MAX];
	if (!desk_art_find("blueprint", file, path, sizeof path)) {
		return NULL;
	}
	cairo_surface_t *im = cairo_image_surface_create_from_png(path);
	if (cairo_surface_status(im) != CAIRO_STATUS_SUCCESS || cairo_image_surface_get_width(im) < 2) {
		cairo_surface_destroy(im);
		return NULL;
	}
	cairo_surface_t *o = cairo_image_surface_create(fmt, w, h);
	cairo_t *c = cairo_create(o);
	cairo_scale(c, (double)w / cairo_image_surface_get_width(im), (double)h / cairo_image_surface_get_height(im));
	cairo_set_source_surface(c, im, 0, 0);
	cairo_pattern_set_filter(cairo_get_source(c), CAIRO_FILTER_GOOD);
	cairo_paint(c);
	cairo_destroy(c);
	cairo_surface_destroy(im);
	if (cairo_surface_status(o) != CAIRO_STATUS_SUCCESS) {
		cairo_surface_destroy(o);
		return NULL;
	}
	return o;
}

/* all of them, at the size the sheet is drawn at on cr (all, or none) */
static void paper_pictures(cairo_t *cr)
{
	if (g_pics_missing) {
		return;
	}
	double ux = 1.0, uy = 0.0;
	cairo_user_to_device_distance(cr, &ux, &uy);
	double sc = hypot(ux, uy);
	int w = (int)ceil((VW - 12.0) * sc), h = (int)ceil((VH - SHEET_M) * sc);
	if (w < 2 || h < 2 || w > 8192 || h > 8192 || (g_albedo[0] && w == g_pics_w && h == g_pics_h)) {
		return;
	}
	bool all = true;
	for (int i = 0; i < 2 * N_PAGE; i++) {
		cairo_surface_t **im = i & 1 ? &g_light[i / 2] : &g_albedo[i / 2];
		if (*im) {
			cairo_surface_destroy(*im);
		}
		char f[32];
		snprintf(f, sizeof f, "bp-%s-%d.png", i & 1 ? "light" : "albedo", i / 2);
		*im = paper_picture_at(f, w, h, CAIRO_FORMAT_RGB24);
		all = all && *im;
	}
	if (!all) {
		for (int i = 0; i < 2 * N_PAGE; i++) {
			cairo_surface_t **im = i & 1 ? &g_light[i / 2] : &g_albedo[i / 2];
			if (*im) {
				cairo_surface_destroy(*im);
				*im = NULL;
			}
		}
		g_pics_missing = true;
		return;
	}
	g_pics_w = w;
	g_pics_h = h;
}

/* one of those pictures laid over the sheet, and on over its tab */
static void paper_picture_lay(cairo_t *cr, cairo_surface_t *im, cairo_operator_t op)
{
	cairo_save(cr);
	cairo_set_operator(cr, op);
	cairo_translate(cr, 6.0, SHEET_M * 0.5);
	cairo_scale(cr, (VW - 12.0) / cairo_image_surface_get_width(im),
		(VH - SHEET_M) / cairo_image_surface_get_height(im));
	cairo_set_source_surface(cr, im, 0, 0);
	cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_BILINEAR);
	/* (on over the tab past its top edge: the paper as it is at the edge, mirrored) */
	cairo_pattern_set_extend(cairo_get_source(cr), CAIRO_EXTEND_REFLECT);
	cairo_paint(cr);
	cairo_restore(cr);
}

/* the lamp's light over page's sheet and what is drawn on it (inside the sheet's edges, as clipped) */
static void paper_lit(cairo_t *cr, int page)
{
	paper_pictures(cr);
	if (g_light[wear_of(page)]) {
		paper_picture_lay(cr, g_light[wear_of(page)], CAIRO_OPERATOR_MULTIPLY);
	}
}

/* page's sheet's own blue, its tooth, and the folds it was put away with */
static void paper_face(cairo_t *cr, double h, double shade, int page)
{
	paper_pictures(cr);
	/* (its curled corner catching the light, as much as it has curled) */
	double cl = SHEET_WEAR[wear_of(page)].curl / 5.0;
	if (g_albedo[wear_of(page)]) {
		/* (the picture's; under another sheet, a little darker) */
		paper_picture_lay(cr, g_albedo[wear_of(page)], CAIRO_OPERATOR_OVER);
		if (shade < 1.0) {
			cairo_set_source_rgba(cr, 0, 0, 0.02, 1.0 - shade);
			cairo_paint(cr);
		}
		double y0 = SHEET_M * 0.5;
		cairo_pattern_t *g = cairo_pattern_create_radial(6.0, y0 + h, 0.0, 6.0, y0 + h, 120.0);
		cairo_pattern_add_color_stop_rgba(g, 0.0, 1, 1, 1, 0.14 * cl);
		cairo_pattern_add_color_stop_rgba(g, 0.45, 1, 1, 1, 0.04 * cl);
		cairo_pattern_add_color_stop_rgba(g, 1.0, 1, 1, 1, 0.0);
		cairo_set_source(cr, g);
		cairo_paint(cr);
		cairo_pattern_destroy(g);
		return;
	}
	cairo_pattern_t *g = cairo_pattern_create_radial(VW * 0.45, VH * 0.45, 50, VW * 0.5, VH * 0.5, VW * 0.75);
	cairo_pattern_add_color_stop_rgb(g, 0, 0.11 * shade, 0.29 * shade, 0.55 * shade);
	cairo_pattern_add_color_stop_rgb(g, 1, 0.07 * shade, 0.20 * shade, 0.42 * shade);
	cairo_set_source(cr, g);
	cairo_paint(cr);
	cairo_pattern_destroy(g);
	uint32_t seed = 12345;
	cairo_set_source_rgba(cr, 1, 1, 1, 0.035);
	for (int i = 0; i < 2600; i++) {
		seed = seed * 1103515245u + 12345u;
		double fx = (seed >> 8) % 13600 / 10.0;
		seed = seed * 1103515245u + 12345u;
		double fy = (seed >> 8) % 8360 / 10.0;
		cairo_rectangle(cr, fx, fy, 1.6, 0.7);
	}
	cairo_fill(cr);
	/* the folds where paper.py has them for this sheet (FOLDS there): three down its length, one across --
	 * a ridge catching the light, its other side a hair darker, not quite straight */
	double y0 = SHEET_M * 0.5, fw = VW - 12.0;
	int wr = wear_of(page);
	for (int k = 0; k < 4; k++) {
		bool across = k == 3;
		double fx = 6.0 + (across ? 0.0 : FOLD_DOWN[wr][k]) * fw, fy = y0 + FOLD_ACROSS[wr] * h;
		for (int side = 0; side < 2; side++) {
			cairo_new_path(cr);
			if (side) {
				cairo_set_source_rgba(cr, 0, 0, 0.02, 0.10);
			} else {
				cairo_set_source_rgba(cr, 1, 1, 1, 0.075);
			}
			cairo_set_line_width(cr, side ? 1.4 : 1.0);
			for (int n = 0; n <= 60; n++) {
				double t = n / 60.0;
				double w = 0.8 * edge_noise(47u + 44u * (unsigned)k + 7u * (unsigned)wr, t * 14.0);
				double x = across ? 6.0 + t * fw : fx + w + (side ? 1.3 : 0.0);
				double y = across ? fy + w + (side ? 1.3 : 0.0) : y0 + t * h;
				if (n) {
					cairo_line_to(cr, x, y);
				} else {
					cairo_move_to(cr, x, y);
				}
			}
			cairo_stroke(cr);
		}
	}
	/* the curled corner catching the light, and in under the curl */
	g = cairo_pattern_create_radial(6.0, y0 + h, 0.0, 6.0, y0 + h, 120.0);
	cairo_pattern_add_color_stop_rgba(g, 0.0, 1, 1, 1, 0.16 * cl);
	cairo_pattern_add_color_stop_rgba(g, 0.45, 1, 1, 1, 0.05 * cl);
	cairo_pattern_add_color_stop_rgba(g, 1.0, 1, 1, 1, 0.0);
	cairo_set_source(cr, g);
	cairo_paint(cr);
	cairo_pattern_destroy(g);
}

/* The corner folded over, over what is drawn: the flap of the sheet's back -- a whiter blue, as the
 * back of a print is -- lying over it, and its shadow on the sheet up and left of the fold */
static void paper_fold(cairo_t *cr, int page)
{
	double fw = SHEET_WEAR[wear_of(page)].fold_w, x1 = VW - 6.0, y1 = VH - SHEET_M * 0.5;
	double ax = x1 - fw, ay = y1, bx = x1, by = y1 - fw;   /* the fold */
	double cx = x1 - fw, cy = y1 - fw;                       /* the corner, turned over */
	/* its shadow, soft, under the flap and a little past it */
	for (int i = 6; i > 0; i--) {
		cairo_new_path(cr);
		double o = i * 1.6;
		cairo_move_to(cr, ax - o * 0.3, ay);
		cairo_line_to(cr, bx, by - o * 0.3);
		cairo_line_to(cr, cx - o, cy - o * 0.8);
		cairo_close_path(cr);
		cairo_set_source_rgba(cr, 0, 0, 0.03, 0.055 * (1.0 - i / 6.0) * 2.0);
		cairo_fill(cr);
	}
	cairo_new_path(cr);
	cairo_move_to(cr, ax, ay);
	cairo_line_to(cr, bx, by);
	cairo_line_to(cr, cx, cy);
	cairo_close_path(cr);
	cairo_pattern_t *g = cairo_pattern_create_linear((ax + bx) * 0.5, (ay + by) * 0.5, cx, cy);
	cairo_pattern_add_color_stop_rgb(g, 0.0, 0.66, 0.73, 0.82);
	cairo_pattern_add_color_stop_rgb(g, 1.0, 0.84, 0.88, 0.93);
	cairo_set_source(cr, g);
	cairo_fill_preserve(cr);
	cairo_pattern_destroy(g);
	cairo_set_source_rgba(cr, 0.40, 0.48, 0.60, 0.6);
	cairo_set_line_width(cr, 0.8);
	cairo_stroke(cr);
	/* the drawing showing through the back, faint and backwards: a line or two of it */
	cairo_set_source_rgba(cr, 0.25, 0.35, 0.55, 0.18);
	cairo_set_line_width(cr, 0.8);
	/* (within the flap, as big as it is) */
	double k = fw / FOLD_W;
	cairo_move_to(cr, cx + 6 * k, cy + 12 * k);
	cairo_line_to(cr, cx + 30 * k, cy + 12 * k);
	cairo_move_to(cr, cx + 6 * k, cy + 20 * k);
	cairo_line_to(cr, cx + 22 * k, cy + 20 * k);
	cairo_stroke(cr);
}

/* ---- dimensions and leaders (2026-12-13) ----
 *
 * A dimension, as a drawing gives one: extension lines out from what is measured to a little past the
 * dimension line, that line between them with a fine closed arrowhead at each end, and the figure in
 * a gap at its middle -- millimetres, the room drawn at 50 to its unit. A leader: a dot on the thing,
 * a line out at a slant to a short shoulder, and the word on the shoulder. Fainter than the drawing's
 * own lines. */
#define DIM_A 0.62

static void dim_head(cairo_t *cr, double x, double y, double dx, double dy)
{
	double l = hypot(dx, dy);
	if (l < 1e-6) {
		return;
	}
	dx /= l;
	dy /= l;
	cairo_new_path(cr);
	cairo_move_to(cr, x, y);
	cairo_line_to(cr, x - dx * 7.0 - dy * 2.2, y - dy * 7.0 + dx * 2.2);
	cairo_line_to(cr, x - dx * 7.0 + dy * 2.2, y - dy * 7.0 - dx * 2.2);
	cairo_close_path(cr);
	cairo_set_source_rgba(cr, INK[0], INK[1], INK[2], DIM_A);
	cairo_fill(cr);
}

/* across, from x0 to x1 at y; the extension lines from e0 and e1 (the ends' own y) */
static void dim_h(cairo_t *cr, double x0, double x1, double y, double e0, double e1, int mm)
{
	double out = y > e0 ? 4.0 : -4.0;
	line(cr, x0, e0 + (y > e0 ? 3.0 : -3.0), x0, y + out, 0.7, DIM_A * 0.9);
	line(cr, x1, e1 + (y > e1 ? 3.0 : -3.0), x1, y + out, 0.7, DIM_A * 0.9);
	char f[16];
	snprintf(f, sizeof f, "%d", mm);
	double tw = text(cr, f, -1000, -1000, 8.5, false, 0.6, 0, INK, 0.0);
	double mid = (x0 + x1) * 0.5, gap = tw * 0.5 + 5.0;
	if (x1 - x0 > 2.0 * gap + 20.0) {
		line(cr, x0, y, mid - gap, y, 0.7, DIM_A);
		line(cr, mid + gap, y, x1, y, 0.7, DIM_A);
		text(cr, f, mid, y - 6.0, 8.5, false, 0.6, 1, INK, DIM_A + 0.2);
	} else {
		line(cr, x0, y, x1, y, 0.7, DIM_A);
		text(cr, f, mid, y - 15.0, 8.5, false, 0.6, 1, INK, DIM_A + 0.2);
	}
	dim_head(cr, x0, y, x0 - x1, 0.0);
	dim_head(cr, x1, y, x1 - x0, 0.0);
}

/* up, from y0 to y1 at x; the extension lines from e0 and e1 (the ends' own x); the figure turned */
static void dim_v(cairo_t *cr, double y0, double y1, double x, double e0, double e1, int mm)
{
	double out = x > e0 ? 4.0 : -4.0;
	line(cr, e0 + (x > e0 ? 3.0 : -3.0), y0, x + out, y0, 0.7, DIM_A * 0.9);
	line(cr, e1 + (x > e1 ? 3.0 : -3.0), y1, x + out, y1, 0.7, DIM_A * 0.9);
	char f[16];
	snprintf(f, sizeof f, "%d", mm);
	double tw = text(cr, f, -1000, -1000, 8.5, false, 0.6, 0, INK, 0.0);
	double mid = (y0 + y1) * 0.5, gap = tw * 0.5 + 5.0;
	line(cr, x, y0, x, mid - gap, 0.7, DIM_A);
	line(cr, x, mid + gap, x, y1, 0.7, DIM_A);
	cairo_save(cr);
	cairo_translate(cr, x - 6.0, mid);
	cairo_rotate(cr, -M_PI / 2);
	text(cr, f, 0, 0, 8.5, false, 0.6, 1, INK, DIM_A + 0.2);
	cairo_restore(cr);
	dim_head(cr, x, y0, 0.0, y0 - y1);
	dim_head(cr, x, y1, 0.0, y1 - y0);
}

/* from a point on a thing out to (sx, sy), a shoulder towards right (or left), the word on it */
static void leader(cairo_t *cr, double px, double py, double sx, double sy, const char *key, bool right)
{
	circle(cr, px, py, 1.6, 1.0, DIM_A + 0.1);
	line(cr, px, py, sx, sy, 0.7, DIM_A);
	char u[96];
	upper(TR(key), u, sizeof u);
	double tw = text(cr, u, -1000, -1000, 8.0, true, 1.0, 0, INK, 0.0);
	double ex = right ? sx + tw + 8.0 : sx - tw - 8.0;
	line(cr, sx, sy, ex, sy, 0.7, DIM_A);
	text(cr, u, right ? sx + 4.0 : ex + 4.0, sy - 11.0, 8.0, true, 1.0, 0, INK, DIM_A + 0.25);
}

/* ---- the bookcase's page (2026-12-13) ---- */

#define BK_L 96.0
#define BK_R 744.0
#define BK_U ((BK_R - BK_L) / 36.4)          /* the sheet's measure for a room unit */
#define BK_BASE 318.0                        /* the board the binders stand on */
#define BK_LOW 560.0                         /* and the one the lower three stand on */

static double bk_x(double x)
{
	return BK_L + (x + 18.2) * BK_U;
}

/* the row as it is now, and each place's middle across (room units: shelf-row.h) */
static void row_lay(const struct layout *l, int row[DESK_ROW_N], double x[DESK_ROW_N])
{
	double lean[DESK_ROW_N], ends[2];
	row_of(l, row);
	desk_row_lay(l->row_fav, l->row_book, x, lean, ends);
}

/* the place along the row (0..9) nearest the sheet's x */
static int book_target(const struct app *a, double cx)
{
	int row[DESK_ROW_N];
	double x[DESK_ROW_N];
	row_lay(&a->now, row, x);
	int best = 0;
	double bd = 1e9;
	for (int i = 0; i < DESK_ROW_N; i++) {
		double d = fabs(bk_x(x[i]) - cx);
		if (d < bd) {
			bd = d;
			best = i;
		}
	}
	return best;
}

static int thing_target(double cx)
{
	int best = 0;
	double bd = 1e9;
	for (int i = 0; i < N_PLACE; i++) {
		double d = fabs(bk_x(PLACE_X[i]) - cx);
		if (d < bd) {
			bd = d;
			best = i;
		}
	}
	return best;
}

/* a binder from in front: its place's size (place), shelf's name down its spine, a chip of what it is
 * bound in at its foot */
static void st_binder(cairo_t *cr, int place, int shelf, int cover, double cx, double base)
{
	double w = BOOK_HW[place] * 2.0 * BK_U * 0.94, h = BOOK_H[place] * BK_U * 0.94;
	double x = cx - w / 2, y = base - h;
	rect(cr, x, y, w, h, 1.3, 0.92);
	/* the label's pocket, the paper block at its head */
	rect(cr, x + w * 0.16, y + h * 0.22, w * 0.68, h * 0.30, 0.8, 0.75);
	line(cr, x + w * 0.12, y + h * 0.06, x + w * 0.88, y + h * 0.06, 0.7, 0.6);
	/* its name up the spine */
	char u[96];
	upper(TR(SHELF_WORDS[shelf]), u, sizeof u);
	cairo_save(cr);
	cairo_translate(cr, cx - 5.5, base - 20.0);
	cairo_rotate(cr, -M_PI / 2);
	double tw = text(cr, u, -1000, -1000, 9.0, true, 1.0, 0, INK, 0.0);
	double k = tw > h * 0.38 ? h * 0.38 / tw : 1.0;
	cairo_scale(cr, k, k);
	text(cr, u, 0, 0, 9.0, true, 1.0, 0, INK, 0.95);
	cairo_restore(cr);
	/* and a chip of its cloth or calf */
	cairo_new_path(cr);
	cairo_rectangle(cr, x + w * 0.18, base - 14, w * 0.64, 9);
	cairo_set_source_rgb(cr, COVER_RGB[cover][0], COVER_RGB[cover][1], COVER_RGB[cover][2]);
	cairo_fill_preserve(cr);
	ink(cr, 0.8, 0.85);
	cairo_stroke(cr);
}

/* the lower board's three, from in front, standing on base about cx */
static void st_lower(cairo_t *cr, int k, double cx, double base)
{
	double w = THING_HW[k] * 2.0 * BK_U * 0.9;
	if (k == THING_PLANT) {
		/* a pot, and leaves over it */
		cairo_new_path(cr);
		ink(cr, 1.3, 0.92);
		cairo_move_to(cr, cx - w * 0.28, base);
		cairo_line_to(cr, cx - w * 0.36, base - w * 0.48);
		cairo_line_to(cr, cx + w * 0.36, base - w * 0.48);
		cairo_line_to(cr, cx + w * 0.28, base);
		cairo_close_path(cr);
		cairo_stroke(cr);
		for (int i = 0; i < 7; i++) {
			double a = -M_PI * (0.15 + 0.7 * i / 6.0);
			circle(cr, cx + cos(a) * w * 0.30, base - w * 0.62 + sin(a) * w * 0.32, w * 0.13, 1.0, 0.9);
		}
		return;
	}
	if (k == THING_FRAME || k == THING_FRAME2 || k == THING_FRAME3) {
		double h = w * 1.15;
		rect(cr, cx - w / 2, base - h, w, h, 1.4, 0.92);
		rect(cr, cx - w * 0.36, base - h * 0.86, w * 0.72, h * 0.72, 0.8, 0.8);
		cairo_new_path(cr);
		ink(cr, 0.8, 0.8);
		cairo_move_to(cr, cx - w * 0.36, base - h * 0.30);
		cairo_curve_to(cr, cx - w * 0.15, base - h * 0.50, cx + w * 0.05, base - h * 0.36, cx + w * 0.36, base - h * 0.46);
		cairo_stroke(cr);
		return;
	}
	if (k == THING_GLASS) {
		double h = w * 1.9;
		rect(cr, cx - w / 2, base - 5, w, 5, 1.1, 0.9);
		rect(cr, cx - w / 2, base - h, w, 5, 1.1, 0.9);
		cairo_new_path(cr);
		ink(cr, 1.2, 0.92);
		cairo_move_to(cr, cx - w * 0.34, base - h + 5);
		cairo_line_to(cr, cx + w * 0.34, base - h + 5);
		cairo_line_to(cr, cx - w * 0.34, base - 5);
		cairo_line_to(cr, cx + w * 0.34, base - 5);
		cairo_close_path(cr);
		cairo_stroke(cr);
		return;
	}
	if (k == THING_CLOCK) {
		double h = w * 0.95;
		rect(cr, cx - w / 2, base - h, w, h, 1.3, 0.92);
		rect(cr, cx - w * 0.56, base - 8, w * 1.12, 8, 1.0, 0.85);
		circle(cr, cx, base - h * 0.55, w * 0.30, 1.1, 0.92);
		line(cr, cx, base - h * 0.55, cx + w * 0.12, base - h * 0.66, 1.0, 0.9);
		line(cr, cx, base - h * 0.55, cx, base - h * 0.78, 0.9, 0.9);
		return;
	}
	/* a tent: two boards leaning together, its pages hung from a wire along the ridge */
	double h = k == THING_CAL ? w * 0.80 : w * 0.95;
	cairo_new_path(cr);
	ink(cr, 1.3, 0.92);
	cairo_move_to(cr, cx - w / 2, base);
	cairo_line_to(cr, cx - w / 2 + 6, base - h);
	cairo_line_to(cr, cx + w / 2 - 6, base - h);
	cairo_line_to(cr, cx + w / 2, base);
	cairo_close_path(cr);
	cairo_stroke(cr);
	for (int i = 0; i < 7; i++) {
		circle(cr, cx - w * 0.36 + i * w * 0.12, base - h + 1, 2.4, 0.8, 0.85);
	}
	if (k == THING_CAL) {
		for (int r = 0; r < 4; r++) {
			for (int c = 0; c < 6; c++) {
				rect(cr, cx - w * 0.36 + c * w * 0.12, base - h * 0.70 + r * h * 0.15, w * 0.08, h * 0.08, 0.6, 0.7);
			}
		}
	} else {
		for (int r = 0; r < 6; r++) {
			line(cr, cx - w * 0.34, base - h * 0.74 + r * h * 0.12, cx + w * 0.34, base - h * 0.74 + r * h * 0.12,
				0.6, 0.7);
		}
	}
}

/* what is at a place in the row now: a shelf, the favourites (N_SHELF), the book (N_SHELF + 1) */
static int shelf_at(const struct layout *l, int place)
{
	int row[DESK_ROW_N];
	row_of(l, row);
	return place >= 0 && place < DESK_ROW_N ? row[place] : N_SHELF;
}

/* has what is at a place in the row moved there, or been bound again */
static bool book_changed(const struct app *a, int place)
{
	int s = shelf_at(&a->now, place);
	return s != shelf_at(&a->was, place) || (s <= N_SHELF && a->now.covers[s] != a->was.covers[s]);
}

/* the book of every program, from in front: a thick bound book, bands across its spine */
static void st_index(cairo_t *cr, double cx, double base)
{
	rect(cr, cx - 1.45 * BK_U, base - 9.9 * BK_U, 2.9 * BK_U, 9.9 * BK_U, 1.2, 0.8);
	for (int i = 0; i < 4; i++) {
		line(cr, cx - 1.3 * BK_U, base - (2.0 + i * 2.2) * BK_U, cx + 1.3 * BK_U, base - (2.0 + i * 2.2) * BK_U,
			0.8, 0.7);
	}
	/* (its name, as it is tooled at its head) */
	char u[96];
	upper(TR("ALL APPS"), u, sizeof u);
	cairo_save(cr);
	cairo_translate(cr, cx - 3.5, base - 20.0);
	cairo_rotate(cr, -M_PI / 2);
	double tw = text(cr, u, -1000, -1000, 8.0, true, 1.0, 0, INK, 0.0);
	double k = tw > 9.9 * BK_U * 0.5 ? 9.9 * BK_U * 0.5 / tw : 1.0;
	cairo_scale(cr, k, k);
	text(cr, u, 0, 0, 8.0, true, 1.0, 0, INK, 0.85);
	cairo_restore(cr);
}

static void draw_bookcase(cairo_t *cr, struct app *a, double PX, double PW)
{
	/* the case, its two boards and the stile down its middle */
	rect(cr, BK_L - 26, 104, BK_R - BK_L + 52, 484, 1.8, 0.92);
	line(cr, BK_L - 26, BK_BASE + 4, BK_R + 26, BK_BASE + 4, 1.6, 0.92);
	line(cr, BK_L - 26, BK_LOW + 4, BK_R + 26, BK_LOW + 4, 1.6, 0.92);
	line(cr, bk_x(0.0), BK_BASE + 4, bk_x(0.0), BK_LOW + 4, 1.2, 0.9);
	/* the row along the upper board: the eight binders, the favourites and the book of every
	 * program, each carried along it to another place, the rest moving up for it (shelf-row.h) */
	int row[DESK_ROW_N];
	double rx[DESK_ROW_N];
	row_lay(&a->now, row, rx);
	for (int p = 0, r = 0; p < DESK_ROW_N; p++) {
		int it = row[p];
		/* (a binder's size goes with its place among the binders, as draw.c lays them) */
		int size = it == DESK_ROW_FAV ? N_SHELF : it == DESK_ROW_BOOK ? -1 : r++;
		double cx = bk_x(rx[p]);
		double w = (size >= 0 ? BOOK_HW[size] * 2.0 : 2.9) * BK_U;
		double h = (size >= 0 ? BOOK_H[size] : 9.9) * BK_U;
		if (a->carry_book == p) {
			ink(cr, 1.0, 0.55);
			dashed(cr, 5, 4);
			cairo_rectangle(cr, cx - w / 2, BK_BASE - h, w, h);
			cairo_stroke(cr);
			cairo_set_dash(cr, NULL, 0, 0);
			continue;
		}
		if (it == DESK_ROW_BOOK) {
			st_index(cr, cx, BK_BASE);
		} else {
			st_binder(cr, size, it, a->now.covers[it], cx, BK_BASE);
		}
		hit_add(a, cx - w / 2, BK_BASE - h, w, h, HIT_BOOK, p);
		if ((is_hot(a, HIT_BOOK, p) && a->carry_book < 0) || a->sel_book == p) {
			cairo_set_source_rgba(cr, 1, 1, 1, a->sel_book == p ? 0.13 : 0.07);
			cairo_rectangle(cr, cx - w / 2, BK_BASE - h, w, h);
			cairo_fill(cr);
		}
		if (a->sel_book == p) {
			/* (chosen: a pencil arrow under it) */
			ink(cr, 1.4, 0.95);
			cairo_move_to(cr, cx, BK_BASE + 10);
			cairo_line_to(cr, cx - 6, BK_BASE + 20);
			cairo_line_to(cr, cx + 6, BK_BASE + 20);
			cairo_close_path(cr);
			cairo_stroke(cr);
		}
		if (book_changed(a, p)) {
			cloud(cr, cx - w / 2 - 5, BK_BASE - h - 8, w + 10, h + 12, 6);
		}
	}
	if (a->carry_book >= 0) {
		int to = book_target(a, a->carry_bx);
		double tcx = bk_x(rx[to]), tw = 3.3 * BK_U;
		ink(cr, 1.4, 0.85);
		dashed(cr, 3, 3);
		cairo_rectangle(cr, tcx - tw / 2 - 4, BK_BASE - 10.2 * BK_U, tw + 8, 10.2 * BK_U + 6);
		cairo_stroke(cr);
		cairo_set_dash(cr, NULL, 0, 0);
		int it = row[a->carry_book];
		cairo_save(cr);
		cairo_translate(cr, 0, -10);
		if (it == DESK_ROW_BOOK) {
			st_index(cr, a->carry_bx, BK_BASE);
		} else {
			int size = it == DESK_ROW_FAV ? N_SHELF : 0;
			for (int q = 0; it != DESK_ROW_FAV && q < a->carry_book; q++) {
				size += row[q] < N_SHELF;
			}
			st_binder(cr, size, it, a->now.covers[it], a->carry_bx, BK_BASE);
		}
		cairo_restore(cr);
	}
	/* the lower board's four places: what stands at one carried to another, they change places; a
	 * place chosen, what stands there is chosen from the parts */
	for (int i = 0; i < N_PLACE; i++) {
		int k = a->now.things[i];
		double cx = bk_x(PLACE_X[i]);
		double w = (k >= 0 ? THING_HW[k] : 1.9) * 2.0 * BK_U * 0.9, h = fmax(w, 70.0);
		if (k < 0 || a->carry_thing == i) {
			ink(cr, 1.0, 0.45);
			dashed(cr, 4, 4);
			cairo_rectangle(cr, cx - w / 2, BK_LOW - h, w, h);
			cairo_stroke(cr);
			cairo_set_dash(cr, NULL, 0, 0);
		} else {
			st_lower(cr, k, cx, BK_LOW);
		}
		if (a->carry_thing != i) {
			hit_add(a, cx - w / 2, BK_LOW - h, w, h, HIT_THING, i);
		}
		if ((is_hot(a, HIT_THING, i) && a->carry_thing < 0) || a->sel_place == i) {
			cairo_set_source_rgba(cr, 1, 1, 1, a->sel_place == i ? 0.13 : 0.07);
			cairo_rectangle(cr, cx - w / 2, BK_LOW - h, w, h);
			cairo_fill(cr);
		}
		if (a->sel_place == i) {
			ink(cr, 1.4, 0.95);
			cairo_move_to(cr, cx, BK_LOW + 10);
			cairo_line_to(cr, cx - 6, BK_LOW + 20);
			cairo_line_to(cr, cx + 6, BK_LOW + 20);
			cairo_close_path(cr);
			cairo_stroke(cr);
		}
		if (k != a->was.things[i]) {
			cloud(cr, cx - w / 2 - 6, BK_LOW - h - 8, w + 12, h + 12, 7);
		}
	}
	if (a->carry_thing >= 0 && a->now.things[a->carry_thing] >= 0) {
		int to = thing_target(a->carry_bx);
		double tcx = bk_x(PLACE_X[to]);
		double tw = 2.0 * 2.0 * BK_U;
		ink(cr, 1.4, 0.85);
		dashed(cr, 3, 3);
		cairo_rectangle(cr, tcx - tw / 2 - 6, BK_LOW - 86, tw + 12, 90);
		cairo_stroke(cr);
		cairo_set_dash(cr, NULL, 0, 0);
		cairo_save(cr);
		cairo_translate(cr, 0, -10);
		st_lower(cr, a->now.things[a->carry_thing], a->carry_bx, BK_LOW);
		cairo_restore(cr);
	}
	say(cr, "The bookcase", BK_L - 20, 598, 10, false, 0, 0.9);
	/* its measures: across over it, the two bays up its left; and what the boards are */
	dim_h(cr, BK_L - 26, BK_R + 26, 88, 104, 104, (int)lround((BK_R - BK_L + 52) / BK_U * 50.0 / 10.0) * 10);
	dim_v(cr, 108, BK_BASE + 4, BK_L - 50, BK_L - 26, BK_L - 26, (int)lround((BK_BASE - 104) / BK_U * 50.0 / 10.0) * 10);
	dim_v(cr, BK_BASE + 4, BK_LOW + 4, BK_L - 50, BK_L - 26, BK_L - 26,
		(int)lround((BK_LOW - BK_BASE) / BK_U * 50.0 / 10.0) * 10);
	leader(cr, BK_R + 10, BK_BASE + 4, BK_R + 44, BK_BASE + 40, "Upper shelf", true);
	leader(cr, BK_R + 10, BK_LOW + 4, BK_R + 44, BK_LOW + 34, "Lower shelf", true);

	/* ---- its parts: what the chosen binder is bound in ---- */
	double y = 92;
	say(cr, a->sel_place >= 0 ? "On the lower shelf" : "Bound in", PX, y, 15, true, 0, 1.0);
	line(cr, PX, y + 24, PX + PW, y + 24, 1.2, 0.92);
	y += 34;
	/* how it is done, under the parts */
	say_wrap(cr, "Carry a binder along the row to move it; choose one to bind it in another colour. Below, "
		"carry a thing to another place, or choose a place to put something else there.", PX, 420, 9.5, PW, 0.78);
	if (a->sel_place >= 0) {
		/* the place chosen on the lower board: what is to stand there */
		double x = PX;
		for (int i = 0; i <= THING_N; i++) {
			const char *w = i < THING_N ? THING_WORDS[i] : "Nothing";
			char u[96];
			upper(TR(w), u, sizeof u);
			double cw = text(cr, u, -1000, -1000, 10.5, true, 1.0, 0, INK, 0.0) + 18;
			if (x + cw > PX + PW) {
				x = PX;
				y += 30;
			}
			int now = a->now.things[a->sel_place];
			x += choice(cr, a, w, x, y, HIT_PUT, i, i < THING_N ? now == i : now < 0) + 8;
		}
		return;
	}
	if (a->sel_book < 0) {
		say(cr, "Choose a binder.", PX, y, 10, false, 0, 0.8);
		return;
	}
	int shelf = shelf_at(&a->now, a->sel_book);
	char u[96];
	upper(TR(shelf > N_SHELF ? "ALL APPS" : SHELF_WORDS[shelf]), u, sizeof u);
	text(cr, u, PX, y, 11, true, 1.2, 0, INK, 0.95);
	y += 26;
	if (shelf > N_SHELF) {
		/* (the book of every program is bound as it is: it is only carried) */
		say(cr, "Bound in navy morocco, as it was made. Carry it along the row to stand it elsewhere.", PX, y,
			9.5, false, 0, 0.8);
		return;
	}
	double x = PX;
	for (int i = 0; i < N_COVER; i++) {
		char w[96];
		upper(TR(COVER_WORDS[i]), w, sizeof w);
		double cw = text(cr, w, -1000, -1000, 10.5, true, 1.0, 0, INK, 0.0) + 18 + 16;
		if (x + cw > PX + PW) {
			x = PX;
			y += 30;
		}
		/* its chip, then the word */
		cairo_new_path(cr);
		cairo_rectangle(cr, x + 4, y + 5, 12, 12);
		cairo_set_source_rgb(cr, COVER_RGB[i][0], COVER_RGB[i][1], COVER_RGB[i][2]);
		cairo_fill_preserve(cr);
		ink(cr, 0.7, 0.85);
		cairo_stroke(cr);
		x += choice(cr, a, COVER_WORDS[i], x + 18, y, HIT_COVER, i, a->now.covers[shelf] == i) + 18 + 8;
	}
}

/* ---- the Control Panel's page (2026-12-13) ----
 *
 * The set from in front, as draw.c's cc_build puts it together: the tower at the top (the meters and
 * the dials), the panel under it (the two switches' places with LOCK and SLEEP under them, and the
 * guarded set -- the lid with its four, the lock and the key), and under the drawing the four the lid
 * covers. In the set's own measure (units across its face, from its middle), as made: */
#define CP_X0 80.0
#define CP_X1 760.0
#define CP_S ((CP_X1 - CP_X0) / 10.10)   /* the sheet's measure for a unit of the set */
#define CP_CX ((CP_X0 + CP_X1) * 0.5)
#define CP_T0 106.0                       /* the tower's top */
#define CP_TM (CP_T0 + 1.45 * CP_S)       /* its middle */
#define CP_P0 (CP_T0 + 2.90 * CP_S)       /* the fold: the panel from here */
#define CP_PM (CP_P0 + 1.715 * CP_S)
#define CP_P1 (CP_P0 + 3.43 * CP_S)       /* the lip */
#define CP_UY 618.0                       /* the four under the lid, drawn below it all */

/* across the set, as cc_build has it: with the lid at the left, the half made at the right as in a
 * glass, and the other moved across whole */
static double cp_x(const struct layout *l, double u)
{
	return CP_CX + (l->cc_left ? (u > 0.30 ? -u : u + 4.03) : u) * CP_S;
}

static double cp_ty(double s)
{
	return CP_TM - s * CP_S;
}

static double cp_py(double s)
{
	return CP_PM - s * CP_S;
}

/* Where the panel's five are (2026-12-13): put somewhere (in hundredths), or where the set
 * puts them (console-parts.h) -- the lid across only */
static void cp_panel(const struct layout *l, double u[DESK_CCN_COUNT], double s[DESK_CCN_COUNT])
{
	for (int k = 0; k < DESK_CCN_COUNT; k++) {
		desk_ccn_home(k, l->cc_left, &u[k], &s[k]);
		if ((l->cc_pat_set >> k) & 1) {
			u[k] = l->cc_pat_u[k] / 100.0;
			if (k != DESK_CCN_LID) {
				s[k] = l->cc_pat_s[k] / 100.0;
			}
		}
	}
}

/* how far across the lid is from where the set puts it */
static double cp_lid_du(const struct layout *l)
{
	double u[DESK_CCN_COUNT], s[DESK_CCN_COUNT], hu, hs;
	cp_panel(l, u, s);
	desk_ccn_home(DESK_CCN_LID, l->cc_left, &hu, &hs);
	return u[DESK_CCN_LID] - hu;
}

/* (2026-12-13) How big the set is made (draw.c CC_SIZES), and
 * each part that may be made another size (DESK_CCZ_*): as big as it is made, and in the set's own
 * measure -- which the sheet draws the set in -- that over the set's size where that is bigger than
 * made: a bigger set is more room, its parts as big as they were. */
static const double CP_ROOMS[3] = { 1.0, 1.0, 2.0 };   /* (draw.c CC_ROOMS: large, twice the room) */

static double cp_size(const struct layout *l, int x)
{
	return l->cc_scale[x] ? l->cc_scale[x] / 100.0 : 1.0;
}

static double cp_z(const struct layout *l, int x)
{
	return cp_size(l, x) / CP_ROOMS[l->cc_size >= 0 && l->cc_size < 3 ? l->cc_size : 1];
}

static void cp_zt(const struct layout *l, double z[DESK_CCT_COUNT])
{
	for (int k = 0; k < DESK_CCT_COUNT; k++) {
		z[k] = cp_z(l, DESK_CCZ_TOWER + k);
	}
}

static void cp_zn(const struct layout *l, double z[DESK_CCN_COUNT])
{
	z[DESK_CCN_LID] = 1.0;
	for (int k = DESK_CCN_LEFT; k < DESK_CCN_COUNT; k++) {
		z[k] = cp_z(l, DESK_CCZ_PANEL + k - DESK_CCN_LEFT);
	}
}

/* a button (CCBTN_*, the order draw.c's CC_BUTTONS has them in) */
static double cp_zb(const struct layout *l, int b)
{
	return b >= 0 ? cp_z(l, DESK_CCZ_BUTTONS + b) : 1.0;
}

/* where the lid's back row is: as far down as its widest ring needs (console-parts.h) */
static double cp_back_row(const struct layout *l)
{
	double rb = 0.0;
	for (int k = 0; k < 2; k++) {
		if (l->cc_lid[k] >= 0) {
			rb = fmax(rb, DESK_CCZ_LID_RING * cp_zb(l, l->cc_lid[k]));
		}
		if (l->cc_under[k] >= 0) {
			rb = fmax(rb, DESK_CCZ_LID_RING * cp_zb(l, l->cc_under[k]));
		}
	}
	return desk_ccz_back_row(rb);
}

/* do the eight in and on the lid go in their places as big as they are */
static bool cp_lid_ok(const struct layout *l)
{
	for (int k = 0; k < 4; k++) {
		if ((l->cc_lid[k] >= 0 && !desk_ccz_lid_fits(DESK_CCZ_LID_RING * cp_zb(l, l->cc_lid[k]), k < 2))
			|| (l->cc_under[k] >= 0
				&& !desk_ccz_lid_fits(DESK_CCZ_LID_RING * cp_zb(l, l->cc_under[k]), k < 2))) {
			return false;
		}
	}
	return true;
}

/* the lid's four places, read left to right, the top row first; and the same four under it */
static void cp_slot(const struct layout *l, int k, double *x, double *y)
{
	double u = l->cc_left ? ((k & 1) ? -1.155 : -2.625) : ((k & 1) ? 2.625 : 1.155);
	*x = CP_CX + (u + cp_lid_du(l)) * CP_S;
	*y = cp_py(k < 2 ? cp_back_row(l) : -0.80);
}

static void cp_under(const struct layout *l, int k, double *x, double *y)
{
	double sy;
	cp_slot(l, k, x, &sy);
	*y = CP_UY + 30 + (k < 2 ? 0 : 66);
}

/* the switches' two places, wherever they are */
static void cp_place(const struct layout *l, int k, double *x, double *y)
{
	double u[DESK_CCN_COUNT], s[DESK_CCN_COUNT];
	cp_panel(l, u, s);
	*x = CP_CX + u[DESK_CCN_LEFT + k] * CP_S;
	*y = cp_py(s[DESK_CCN_LEFT + k]);
}

/* a button: its brass ring, its cap in the colour it is cast in, its word under it */
static void cp_button(cairo_t *cr, double x, double y, double ring, double cap, const double rgb[3],
	const char *word, double alpha)
{
	cairo_new_path(cr);
	cairo_arc(cr, x, y, cap, 0, 2 * M_PI);
	cairo_set_source_rgba(cr, rgb[0], rgb[1], rgb[2], 0.30 * alpha);
	cairo_fill(cr);
	circle(cr, x, y, ring, 1.2, 0.9 * alpha);
	circle(cr, x, y, cap, 0.9, 0.8 * alpha);
	if (word) {
		char u[64];
		upper(TR(word), u, sizeof u);
		text(cr, u, x, y + ring + 2, 7.5, true, 0.6, 1, INK, 0.85 * alpha);
	}
}

/* What is written under a part: one the set was made with, its word; one of the user's own, what its
 * tag says -- or, nothing written on it yet, what it is called, faint. */
static void cp_word(cairo_t *cr, const char *written, const char *called, double x, double y, double alpha)
{
	char u[96];
	if (written && written[0]) {
		upper(written, u, sizeof u);
	} else {
		upper(TR(called), u, sizeof u);
		alpha *= written ? 0.55 : 1.0;
	}
	text(cr, u, x, y, 7.5, true, 0.6, 1, g_ink, 0.85 * alpha);
}

/* A button of the guarded set's (CCBTN_*), in a place or in the drawer: one of the set's own as it was
 * made, one of the user's own in the glass its tag says, its sign in the cap */
static void cp_btn(cairo_t *cr, const struct layout *l, int b, double x, double y, double ring, double cap,
	double alpha, bool word)
{
	if (b < CCBTN_OWN) {
		cp_button(cr, x, y, ring, cap, CCBTN_RGB[b], word ? CCBTN_WORDS[b] : NULL, alpha);
		return;
	}
	int k = b - CCBTN_OWN;
	cp_button(cr, x, y, ring, cap, CCL_RGB[l->cc_cap[k]], NULL, alpha);
	if (l->cc_sign[k] > 0) {
		ink(cr, fmax(0.9, cap * 0.07), 0.9 * alpha);
		desk_console_sign_path(cr, l->cc_sign[k], x, y, cap * 0.55);
		cairo_stroke(cr);
	}
	if (word) {
		cp_word(cr, l->cc_word[k], CCBTN_WORDS[b], x, y + ring + 2, alpha);
	}
}

/* a place with no button in it: the hole in the plate, dashed */
static void cp_hole(cairo_t *cr, double x, double y, double ring, double alpha)
{
	ink(cr, 0.9, 0.45 * alpha);
	dashed(cr, 3, 3);
	cairo_new_sub_path(cr);
	cairo_arc(cr, x, y, ring * 0.8, 0, 2 * M_PI);
	cairo_stroke(cr);
	cairo_set_dash(cr, NULL, 0, 0);
}

/* what is in a switch's place: its plate and pilot lamp, and the part, as a pencil would put it */
static void cp_part(cairo_t *cr, const struct layout *l, int part, double x, double y, double alpha, bool word,
	double z)
{
	double S = CP_S * z;   /* (as big as its place is made) */
	double hw = 0.66 * 0.82 * S, hh = 0.60 * 0.82 * S;
	if (part <= 0) {
		ink(cr, 1.0, 0.5 * alpha);
		dashed(cr, 4, 4);
		cairo_rectangle(cr, x - hw, y - hh, 2 * hw, 2 * hh);
		cairo_stroke(cr);
		cairo_set_dash(cr, NULL, 0, 0);
		return;
	}
	rect(cr, x - hw, y - hh, 2 * hw, 2 * hh, 1.2, 0.9 * alpha);
	double ly = y - 0.60 * 0.86 * S;
	if (part >= CCPART_OWN) {
		/* (the user's own: its lens the glass its tag says) */
		const double *c = CCL_RGB[l->cc_lamp[part - CCPART_OWN]];
		cairo_new_path(cr);
		cairo_arc(cr, x, ly, 0.155 * S, 0, 2 * M_PI);
		cairo_set_source_rgba(cr, c[0], c[1], c[2], 0.30 * alpha);
		cairo_fill(cr);
	}
	circle(cr, x, ly, 0.155 * S, 1.0, 0.9 * alpha);
	ink(cr, 1.6, 0.95 * alpha);
	switch (part) {
	case 1:   /* the wireless lever: a bat, thrown */
		cairo_move_to(cr, x, y + 4);
		cairo_line_to(cr, x - 0.30 * S, y - 0.10 * S);
		cairo_stroke(cr);
		circle(cr, x - 0.30 * S, y - 0.10 * S, 4.0, 1.4, 0.95 * alpha);
		break;
	case 4:   /* PERFORMANCE: the three it can be thrown to, and the lever upright */
		for (int k = -1; k <= 1; k++) {
			line(cr, x + k * 0.32 * S, y + 0.30 * S, x + k * 0.32 * S, y + 0.38 * S, 1.0,
				0.8 * alpha);
		}
		cairo_move_to(cr, x, y + 4);
		cairo_line_to(cr, x, y - 0.26 * S);
		cairo_stroke(cr);
		circle(cr, x, y - 0.26 * S, 4.0, 1.4, 0.95 * alpha);
		break;
	case 5:   /* the switchboard's plate: its three jacks */
		for (int k = -1; k <= 1; k++) {
			circle(cr, x + k * 0.30 * S, y + 0.05 * S, 4.5, 1.2, 0.95 * alpha);
		}
		break;
	default:  /* a toggle: Bluetooth's, KEEP AWAKE's, the user's own */
		cairo_move_to(cr, x, y + 4);
		cairo_line_to(cr, x + 0.26 * S, y - 0.12 * S);
		cairo_stroke(cr);
		circle(cr, x + 0.26 * S, y - 0.12 * S, 3.0, 1.2, 0.95 * alpha);
		break;
	}
	if (word) {
		cp_word(cr, part >= CCPART_OWN ? l->cc_sword[part - CCPART_OWN] : NULL, CCPART_WORDS[part], x,
			y + hh + 4, alpha);
	}
}

/* the lid (and the lock beside it) at the left, or the right */
static void cp_lid(cairo_t *cr, bool left, double dx, double alpha)
{
	double ua = left ? -3.36 : 0.42, ub = left ? -0.42 : 3.36;
	double x0 = CP_CX + ua * CP_S + dx, x1 = CP_CX + ub * CP_S + dx;
	double y0 = cp_py(1.57), y1 = cp_py(-1.30);
	cairo_new_path(cr);
	cairo_rectangle(cr, x0, y0, x1 - x0, y1 - y0);
	cairo_set_source_rgba(cr, 0.55, 0.36, 0.20, 0.22 * alpha);
	cairo_fill(cr);
	rect(cr, x0, y0, x1 - x0, y1 - y0, 1.5, 0.95 * alpha);
	/* (its grain) */
	for (int i = 1; i < 9; i++) {
		double yy = y0 + (y1 - y0) * i / 9.0;
		line(cr, x0 + 4, yy, x1 - 4, yy + (i & 1 ? 1.5 : -1.0), 0.5, 0.35 * alpha);
	}
	/* its hinge along the back */
	line(cr, x0 + 6, y0 - 4, x1 - 6, y0 - 4, 2.2, 0.85 * alpha);
	/* the lock, the key under it, the set's lamp */
	double lx = CP_CX + (left ? -3.86 : 3.86) * CP_S + dx;
	circle(cr, lx, cp_py(1.16), 0.235 * CP_S, 1.2, 0.9 * alpha);
	line(cr, lx, cp_py(1.16) - 7, lx, cp_py(1.16) + 7, 1.6, 0.9 * alpha);
	circle(cr, lx, cp_py(0.48), 6.0, 1.2, 0.85 * alpha);
	line(cr, lx, cp_py(0.48) - 6, lx, cp_py(0.80) - 4, 1.4, 0.85 * alpha);
	circle(cr, lx, cp_py(-0.16), 0.155 * CP_S, 1.0, 0.85 * alpha);
	char u[64];
	upper(TR("KEY"), u, sizeof u);
	text(cr, u, lx, cp_py(-0.16) + 0.155 * CP_S + 3, 7, true, 0.6, 1, INK, 0.75 * alpha);
}

/* Where the tower's parts are: put somewhere (in hundredths), or where the set puts them. */
static void cp_tower(const struct layout *l, double u[DESK_CCT_COUNT], double s[DESK_CCT_COUNT])
{
	for (int k = 0; k < DESK_CCT_COUNT; k++) {
		if ((l->cc_at_set >> k) & 1) {
			u[k] = l->cc_at_u[k] / 100.0;
			s[k] = l->cc_at_s[k] / 100.0;
		} else {
			desk_cct_home(k, l->cc_left, &u[k], &s[k]);
		}
	}
}

/* (2026-12-13) which of the tower's are put on the panel
 * instead, and does one fit where it is on whichever face it is on -- on the tower, those on the panel
 * out of its way; on the panel, clear of the panel's five and the others there (console-parts.h) */
static unsigned cp_tp(const struct layout *l)
{
	return (unsigned)(l->cc_at_panel & l->cc_at_set);
}


static bool cp_tower_fits_one(const struct layout *l, int k, const double tu[DESK_CCT_COUNT],
	const double ts[DESK_CCT_COUNT], const double zt[DESK_CCT_COUNT])
{
	unsigned on = cp_tp(l);
	if ((on >> k) & 1u) {
		double pu[DESK_CCN_COUNT], ps[DESK_CCN_COUNT], zn[DESK_CCN_COUNT];
		cp_panel(l, pu, ps);
		cp_zn(l, zn);
		return desk_cct_fits_panel_one(k, tu, ts, zt, on, pu, ps, zn, l->cc_left);
	}
	double u[DESK_CCT_COUNT], s[DESK_CCT_COUNT];
	for (int i = 0; i < DESK_CCT_COUNT; i++) {
		u[i] = (on >> i) & 1u ? 100.0 + 10.0 * i : tu[i];
		s[i] = (on >> i) & 1u ? 100.0 : ts[i];
	}
	return desk_cct_fits_one(k, u, s, zt, l->cc_left);
}

static bool cp_tower_fits(const struct layout *l, const double tu[DESK_CCT_COUNT],
	const double ts[DESK_CCT_COUNT], const double zt[DESK_CCT_COUNT])
{
	for (int k = 0; k < DESK_CCT_COUNT; k++) {
		if (!cp_tower_fits_one(l, k, tu, ts, zt)) {
			return false;
		}
	}
	return true;
}

/* a part of the tower, its middle at x, y on the sheet: the tube, a meter, the knob, a fader */
static void cp_tower_part(cairo_t *cr, int k, double x, double y, double alpha, double z)
{
	char u[64];
	double S = CP_S * z;   /* (as big as it is made, in the set's measure) */
	switch (k) {
	case DESK_CCT_TUBE:
		circle(cr, x, y, 1.18 * S, 1.4, 0.92 * alpha);
		circle(cr, x, y, 1.35 * S, 0.7, 0.55 * alpha);
		break;
	case DESK_CCT_BATTERY:
	case DESK_CCT_LINE:
		rect(cr, x - 0.64 * S, y - 0.42 * S, 1.28 * S, 0.84 * S, 1.1, 0.9 * alpha);
		upper(TR(k == DESK_CCT_LINE ? "LINE" : "BATTERY"), u, sizeof u);
		text(cr, u, x, y - 6, 7.5, true, 0.6, 1, INK, 0.8 * alpha);
		break;
	case DESK_CCT_VOLUME:
		circle(cr, x, y, 0.88 * S, 1.3, 0.92 * alpha);
		circle(cr, x, y, 0.50 * S, 1.0, 0.85 * alpha);
		upper(TR("VOLUME"), u, sizeof u);
		text(cr, u, x, y + 0.88 * S + 2, 7.5, true, 0.6, 1, INK, 0.8 * alpha);
		break;
	default:
		rect(cr, x - 0.87 * S, y - 0.30 * S, 1.75 * S, 0.60 * S, 1.1, 0.9 * alpha);
		line(cr, x - 0.75 * S, y, x + 0.75 * S, y, 1.6, 0.8 * alpha);
		upper(TR(k == DESK_CCT_SCREEN ? "SCREEN" : "LAMP"), u, sizeof u);
		text(cr, u, x, y + 0.30 * S + 2, 7.5, true, 0.6, 1, INK, 0.8 * alpha);
		break;
	}
}

/* a part's box on the sheet, at u, s on the tower, as big as z has it */
static void cp_tower_box(int k, double u, double s, double z, bool panel, double *x, double *y, double *w,
	double *h)
{
	struct desk_cct_box b = desk_cct_sized(DESK_CCT_BOX[k], z);
	*x = CP_CX + (u + b.u0) * CP_S;
	*y = panel ? cp_py(s + b.s1) : cp_ty(s + b.s1);
	*w = (b.u1 - b.u0) * CP_S;
	*h = (b.s1 - b.s0) * CP_S;
}

/* where a part in the hand would be put down: the hand's place on the tower, to the blueprint's step
 * -- or, where it would not go, the nearest place within a few steps where it would (nobody lets go
 * to the hundredth); failing that, where the hand is, to be shown in red */
static bool cp_over_panel(double x, double y);
static void cp_tower_drop(const struct app *a, double *u, double *s, bool *panel)
{
	/* (on the panel where the hand is over it: 2026-12-13) */
	*panel = cp_over_panel(a->carry_cx, a->carry_cy);
	*u = round((a->carry_cx - CP_CX) / CP_S / DESK_CCT_STEP) * DESK_CCT_STEP;
	*s = round(((*panel ? CP_PM : CP_TM) - a->carry_cy) / CP_S / DESK_CCT_STEP) * DESK_CCT_STEP;
	int k = a->carry_cc - 40;
	if (k < 0 || k >= DESK_CCT_COUNT) {
		return;
	}
	struct layout l = a->now;
	l.cc_at_set |= 1 << k;
	l.cc_at_panel = *panel ? l.cc_at_panel | 1 << k : l.cc_at_panel & ~(1 << k);
	double tu[DESK_CCT_COUNT], ts[DESK_CCT_COUNT];
	cp_tower(&a->now, tu, ts);
	tu[k] = *u;
	ts[k] = *s;
	double zt[DESK_CCT_COUNT];
	cp_zt(&a->now, zt);
	if (cp_tower_fits_one(&l, k, tu, ts, zt)) {
		return;
	}
	const int R = 6;   /* steps: 0.30 of a unit */
	double best = 1e9, bu = *u, bs = *s;
	for (int i = -R; i <= R; i++) {
		for (int j = -R; j <= R; j++) {
			double d = hypot(i, j);
			if (d > R || d >= best) {
				continue;
			}
			tu[k] = *u + i * DESK_CCT_STEP;
			ts[k] = *s + j * DESK_CCT_STEP;
			if (cp_tower_fits_one(&l, k, tu, ts, zt)) {
				best = d;
				bu = tu[k];
				bs = ts[k];
			}
		}
	}
	*u = bu;
	*s = bs;
}

/* ---- the panel's five, carried (2026-12-13) ---- */

/* LOCK's cap and SLEEP's */
static const double LOCK_RGB[3] = { 0.40, 0.62, 1.0 }, SLEEP_RGB[3] = { 0.94, 0.94, 0.90 };

/* is a point on the sheet over the panel (between the cheeks, the fold and the lip) */
static bool cp_over_panel(double x, double y)
{
	return x > CP_X0 + 0.72 * CP_S && x < CP_X1 - 0.72 * CP_S && y > CP_P0 && y < CP_P1;
}

/* A point on the panel let go of, to the step the sheet puts things down to -- or, within a step of
 * where the set puts it, there (the switches were made at 0.74, between steps) */
static double cp_snap(double v, double home)
{
	return fabs(v - home) < DESK_CCT_STEP ? home : round(v / DESK_CCT_STEP) * DESK_CCT_STEP;
}

/* Put one of the panel's at u, s: as a place it was put, or -- where the set puts it -- not. */
static void cp_panel_put(struct layout *l, int k, double u, double s)
{
	double hu, hs;
	desk_ccn_home(k, l->cc_left, &hu, &hs);
	if (fabs(u - hu) < 0.005 && (k == DESK_CCN_LID || fabs(s - hs) < 0.005)) {
		l->cc_pat_set &= ~(1 << k);
		l->cc_pat_u[k] = l->cc_pat_s[k] = 0;
	} else {
		l->cc_pat_set |= 1 << k;
		l->cc_pat_u[k] = (int)lround(u * 100.0);
		l->cc_pat_s[k] = k == DESK_CCN_LID ? 0 : (int)lround(s * 100.0);
	}
}

/* One of the panel's -- a switch's place, LOCK, SLEEP -- let go of at x, y on the sheet: where it would
 * go down, the five as they would be then. There, if it goes there with the rest; or the nearest it
 * does, within a unit and a fifth (nothing that stands up stands across the band the desk's far edge
 * cuts the panel in, and let go of in the middle of it, LOCK's middle is 0.8 from where it may be); or,
 * nowhere near, there, in red (false). */
static bool cp_panel_drop(const struct layout *l, int k, double x, double y, double u[DESK_CCN_COUNT],
	double s[DESK_CCN_COUNT])
{
	cp_panel(l, u, s);
	double hu, hs;
	desk_ccn_home(k, l->cc_left, &hu, &hs);
	double du = cp_snap(fmax(-4.6, fmin(4.6, (x - CP_CX) / CP_S)), hu);
	double ds = cp_snap(fmax(-1.9, fmin(1.9, (CP_PM - y) / CP_S)), hs);
	u[k] = du;
	s[k] = ds;
	double zn[DESK_CCN_COUNT];
	cp_zn(l, zn);
	if (desk_ccn_fits(u, s, zn, l->cc_left)) {
		return true;
	}
	const int R = 24;   /* steps */
	double best = 1e9, bu = du, bs = ds;
	for (int i = -R; i <= R; i++) {
		for (int j = -R; j <= R; j++) {
			double d = hypot(i, j);
			if (d > R || d >= best) {
				continue;
			}
			u[k] = du + i * DESK_CCT_STEP;
			s[k] = ds + j * DESK_CCT_STEP;
			if (desk_ccn_fits(u, s, zn, l->cc_left)) {
				best = d;
				bu = u[k];
				bs = s[k];
			}
		}
	}
	u[k] = bu;
	s[k] = bs;
	return best < 1e9;
}

/* a way across, to the step the sheet puts things down to, rounded away from nothing */
static double cp_step_out(double d)
{
	return (d > 0.0 ? ceil(d / DESK_CCT_STEP - 1e-6) : floor(d / DESK_CCT_STEP + 1e-6)) * DESK_CCT_STEP;
}

/* The lid let go of with its middle at lu across the panel: where the five would be. What stands in
 * its way there moves aside, all of it together, to the side the lid came from, as far as it takes to
 * clear it -- or, not going there so, closed up; if they will not go there either, the lid goes down
 * the nearest it will by itself (within a unit); nowhere near, where it was let go of, in red
 * (false). */
static bool cp_lid_drop(const struct layout *l, double lu, double u[DESK_CCN_COUNT],
	double s[DESK_CCN_COUNT])
{
	bool left = l->cc_left;
	cp_panel(l, u, s);
	double was = u[DESK_CCN_LID], hu, hs;
	desk_ccn_home(DESK_CCN_LID, left, &hu, &hs);
	double zn[DESK_CCN_COUNT];
	cp_zn(l, zn);
	struct desk_cct_box lb = desk_ccn_box(DESK_CCN_LID, left, zn);
	lu = cp_snap(lu, hu);
	lu = fmax(-DESK_CCN_ACROSS - lb.u0, fmin(DESK_CCN_ACROSS - lb.u1, lu));
	u[DESK_CCN_LID] = lu;
	if (desk_ccn_fits(u, s, zn, left)) {
		return true;
	}
	/* what is in its way, as one */
	double a0 = lu + lb.u0 - DESK_CCT_GAP, a1 = lu + lb.u1 + DESK_CCT_GAP;
	double g0 = 1e9, g1 = -1e9;
	int in = 0;
	for (int k = 0; k < DESK_CCN_COUNT; k++) {
		struct desk_cct_box b = desk_ccn_box(k, left, zn);
		if (k != DESK_CCN_LID && u[k] + b.u1 > a0 && u[k] + b.u0 < a1) {
			in |= 1 << k;
			g0 = fmin(g0, u[k] + b.u0);
			g1 = fmax(g1, u[k] + b.u1);
		}
	}
	if (in) {
		double v[DESK_CCN_COUNT];
		memcpy(v, u, sizeof v);
		bool right = lu < was;   /* (they go round to the lid's right) */
		double shift = right ? a1 - g0 : a0 - g1;
		for (int k = 0; k < DESK_CCN_COUNT; k++) {
			if ((in >> k) & 1) {
				u[k] += cp_step_out(shift);
			}
		}
		if (desk_ccn_fits(u, s, zn, left)) {
			return true;
		}
		/* that way they do not go into the room the lid has left them: closed up instead, a column at a
		 * time (what stands one over the other, like a switch and LOCK under it, stays so), nearest the
		 * lid first */
		memcpy(u, v, sizeof v);
		int col[DESK_CCN_COUNT], n = 0;
		double c0[DESK_CCN_COUNT], c1[DESK_CCN_COUNT];
		for (int k = 0; k < DESK_CCN_COUNT; k++) {
			col[k] = -1;
		}
		for (int pass = 0; pass < DESK_CCN_COUNT; pass++) {
			/* the next of them across, the way they go */
			int best = -1;
			for (int k = 0; k < DESK_CCN_COUNT; k++) {
				if (((in >> k) & 1) && col[k] < 0 && (best < 0 || (right ? u[k] < u[best] : u[k] > u[best]))) {
					best = k;
				}
			}
			if (best < 0) {
				break;
			}
			struct desk_cct_box b = desk_ccn_box(best, left, zn);
			double b0 = u[best] + b.u0, b1 = u[best] + b.u1;
			if (n > 0 && b0 < c1[n - 1] && b1 > c0[n - 1]) {
				col[best] = n - 1;
				c0[n - 1] = fmin(c0[n - 1], b0);
				c1[n - 1] = fmax(c1[n - 1], b1);
			} else {
				col[best] = n;
				c0[n] = b0;
				c1[n] = b1;
				n++;
			}
		}
		double at = right ? a1 : a0;
		for (int c = 0; c < n; c++) {
			double sh = cp_step_out(right ? at - c0[c] : at - c1[c]);
			for (int k = 0; k < DESK_CCN_COUNT; k++) {
				if (col[k] == c) {
					u[k] += sh;
				}
			}
			at = right ? c1[c] + sh + DESK_CCT_GAP : c0[c] + sh - DESK_CCT_GAP;
		}
		if (desk_ccn_fits(u, s, zn, left)) {
			return true;
		}
		memcpy(u, v, sizeof v);
	}
	for (int i = 1; i <= 20; i++) {
		for (int sg = -1; sg <= 1; sg += 2) {
			u[DESK_CCN_LID] = lu + sg * i * DESK_CCT_STEP;
			if (u[DESK_CCN_LID] + lb.u0 >= -DESK_CCN_ACROSS && u[DESK_CCN_LID] + lb.u1 <= DESK_CCN_ACROSS
				&& desk_ccn_fits(u, s, zn, left)) {
				return true;
			}
		}
	}
	u[DESK_CCN_LID] = lu;
	return false;
}

/* what one of the panel's covers, as a box on the sheet (the guarded set the height of the panel) */
static void cp_panel_box(int k, bool left, const double *z, double u, double s, double *x, double *y, double *w,
	double *h)
{
	struct desk_cct_box b = desk_ccn_box(k, left, z);
	double s0 = k == DESK_CCN_LID ? -1.45 : s + b.s0, s1 = k == DESK_CCN_LID ? 1.70 : s + b.s1;
	*x = CP_CX + (u + b.u0) * CP_S;
	*y = cp_py(s1);
	*w = (b.u1 - b.u0) * CP_S;
	*h = (s1 - s0) * CP_S;
}

/* a dashed ring round where one of the panel's would go down: in ink, or red where it will not */
static void cp_panel_ring(cairo_t *cr, int k, bool left, const double *z, double u, double s, bool ok)
{
	double x, y, w, h;
	cp_panel_box(k, left, z, u, s, &x, &y, &w, &h);
	cairo_new_path(cr);
	cairo_set_source_rgba(cr, ok ? INK[0] : RED[0], ok ? INK[1] : RED[1], ok ? INK[2] : RED[2], 0.9);
	cairo_set_line_width(cr, 1.4);
	dashed(cr, 3, 3);
	cairo_rectangle(cr, x - 3, y - 3, w + 6, h + 6);
	cairo_stroke(cr);
	cairo_set_dash(cr, NULL, 0, 0);
}

/* the nearest of the places to a point: n of them, by their sheet positions */
static int cp_nearest(const double *xs, const double *ys, int n, double x, double y)
{
	int best = 0;
	double bd = 1e18;
	for (int i = 0; i < n; i++) {
		double d = (xs[i] - x) * (xs[i] - x) + (ys[i] - y) * (ys[i] - y);
		if (d < bd) {
			bd = d;
			best = i;
		}
	}
	return best;
}

/* what the hand carries on the Control Panel's page: a switch's part (CCPART_*), and a button (CCBTN_*);
 * -1 for neither */
static int carried_part(const struct app *a)
{
	int c = a->carry_cc;
	return c == 0 || c == 1 ? a->now.cc_place[c] : c >= 50 && c < 60 ? c - 50 : -1;
}

static int carried_btn(const struct app *a)
{
	int c = a->carry_cc;
	return c >= 10 && c < 14 ? a->now.cc_lid[c - 10] : c >= 20 && c < 24 ? a->now.cc_under[c - 20]
		: c >= 60 && c < 60 + N_CCBTN ? c - 60 : -1;
}

/* Where what is in the hand would go, let go of: a switch's part, the nearer switch's place (0, 1); a
 * button, the nearest of the guarded set's eight places, 0 .. 3 on the lid and 4 .. 7 under it; -1, none
 * near enough (let go of there, it goes back where it was -- over the drawer, into it). */
static int cp_target(const struct app *a)
{
	const struct layout *l = &a->now;
	bool part = carried_part(a) >= 0 || a->carry_cc == 0 || a->carry_cc == 1;
	double xs[8], ys[8];
	int n = part ? 2 : 8;
	for (int k = 0; k < 4; k++) {
		if (part && k < 2) {
			cp_place(l, k, &xs[k], &ys[k]);
		} else if (!part) {
			cp_slot(l, k, &xs[k], &ys[k]);
			cp_under(l, k, &xs[4 + k], &ys[4 + k]);
		}
	}
	int best = cp_nearest(xs, ys, n, a->carry_cx, a->carry_cy);
	double reach = part ? 1.10 * CP_S : 0.80 * CP_S;
	return hypot(xs[best] - a->carry_cx, ys[best] - a->carry_cy) <= reach ? best : -1;
}

/* the guarded set's eight places as one: 0 .. 3 on the lid, 4 .. 7 under it */
static int *cp_place8(struct layout *l, int k)
{
	return k < 4 ? &l->cc_lid[k] : &l->cc_under[k - 4];
}

/* Would button b put in place `to` (what is there going where b came from -- place `from`, or the drawer,
 * -1) leave the three that end the session under the lid? */
static bool cp_btn_fits(const struct layout *l, int b, int from, int to)
{
	if (to < 0) {
		return true;
	}
	if (to < 4 && b >= 0 && CCBTN_GUARDED(b)) {
		return false;
	}
	int there = to < 4 ? l->cc_lid[to] : l->cc_under[to - 4];
	if (from >= 0 && from < 4 && there >= 0 && CCBTN_GUARDED(there)) {
		return false;
	}
	/* (2026-12-13) and each as big as it is in the row it goes to: the front row's as made,
	 * the back's wider (console-parts.h) */
	if (b >= 0 && !desk_ccz_lid_fits(DESK_CCZ_LID_RING * cp_zb(l, b), (to & 3) < 2)) {
		return false;
	}
	return !(from >= 0 && there >= 0
		&& !desk_ccz_lid_fits(DESK_CCZ_LID_RING * cp_zb(l, there), (from & 3) < 2));
}

/* where a switch's part, or a button, is on the set: its place (0, 1; 0 .. 7), or -1, in the drawer */
static int part_at(const struct layout *l, int m)
{
	return l->cc_place[0] == m ? 0 : l->cc_place[1] == m ? 1 : -1;
}

static int btn_at(const struct layout *l, int b)
{
	for (int k = 0; k < 8; k++) {
		if ((k < 4 ? l->cc_lid[k] : l->cc_under[k - 4]) == b) {
			return k;
		}
	}
	return -1;
}

/* has the tag of one of the user's own (0 .. 3 their buttons, 4 and 5 their toggles) been written on */
static bool own_changed(const struct app *a, int k)
{
	const struct layout *n = &a->now, *w = &a->was;
	if (k < DESK_CC_CUSTOMS) {
		return strcmp(n->cc_word[k], w->cc_word[k]) || n->cc_sign[k] != w->cc_sign[k]
			|| n->cc_cap[k] != w->cc_cap[k] || n->cc_desk[k] != w->cc_desk[k] || strcmp(n->cc_run[k], w->cc_run[k]);
	}
	k -= DESK_CC_CUSTOMS;
	return strcmp(n->cc_sword[k], w->cc_sword[k]) || n->cc_lamp[k] != w->cc_lamp[k]
		|| strcmp(n->cc_on[k], w->cc_on[k]) || strcmp(n->cc_off[k], w->cc_off[k]);
}

/* ---- the parts drawer (2026-12-13) ----
 *
 * At the sheet's right edge, its front and handle showing: pulled out, it slides over the column of
 * choices from under the sheet's edge, a felted tray of the parts the set can take -- the switches' parts
 * in two rows, the guarded set's buttons in two -- with each one on the set an empty place in it. One
 * carried out of it onto the set goes where it is let go of (what was there into the drawer); one carried
 * off the set into it is taken off. Carrying one off the set brings it out by itself, to take it. */
#define TRAY_Y0 132.0
#define TRAY_Y1 496.0
#define TRAY_EDGE 1324.0                       /* the sheet's frame: it comes out from under it */
#define TRAY_FRONT 26.0
#define TRAY_OUT 830.0                         /* its front, out */
#define TRAY_IN (TRAY_EDGE - 22.0)             /* and in: the front and its handle */
#define TRAY_S 0.62                            /* the parts in it, against the drawing's measure */
#define TRAY_PART_H 74.0
#define TRAY_BTN_H 66.0

static double tray_front(const struct app *a)
{
	double t = fmax(0.0, fmin(1.0, a->tray));
	t = t * t * (3.0 - 2.0 * t);
	return TRAY_IN + (TRAY_OUT - TRAY_IN) * t;
}

static double tray_inner_w(void)
{
	return (TRAY_EDGE - 6.0) - (TRAY_OUT + TRAY_FRONT + 8.0);
}

/* a compartment's middle and size, the front at fx: a switch's part (1 .. 7) in two rows of four, a
 * button (0 .. 11) in two of six */
static void tray_cell(double fx, bool button, int i, double *x, double *y, double *w, double *h)
{
	double x0 = fx + TRAY_FRONT + 8.0, wi = tray_inner_w();
	if (!button) {
		int row = (i - 1) / 4, col = (i - 1) % 4;
		*w = wi / 4.0;
		*h = TRAY_PART_H;
		*x = x0 + col * *w + *w * 0.5;
		*y = TRAY_Y0 + 24.0 + row * *h + *h * 0.5;
	} else {
		int row = i / 6, col = i % 6;
		*w = wi / 6.0;
		*h = TRAY_BTN_H;
		*x = x0 + col * *w + *w * 0.5;
		*y = TRAY_Y0 + 24.0 + 2.0 * TRAY_PART_H + 22.0 + row * *h + *h * 0.5;
	}
}

static bool tray_over(const struct app *a, double x, double y)
{
	return a->tray > 0.5 && x >= tray_front(a) && x <= TRAY_EDGE && y >= TRAY_Y0 && y <= TRAY_Y1;
}

/* the little luggage tag on one of the user's own: a press on it writes on it */
static void tag_mark(cairo_t *cr, double x, double y, double alpha)
{
	ink(cr, 0.9, 0.75 * alpha);
	cairo_move_to(cr, x, y);
	cairo_line_to(cr, x + 9, y);
	cairo_line_to(cr, x + 13, y + 4);
	cairo_line_to(cr, x + 9, y + 8);
	cairo_line_to(cr, x, y + 8);
	cairo_close_path(cr);
	cairo_stroke(cr);
	circle(cr, x + 9.5, y + 4, 1.3, 0.8, 0.75 * alpha);
}

/* the parts list's outline: x0 its left edge -- torn off the pad, ragged -- to x1, y0 to y1 */
static void parts_sheet_path(cairo_t *cr, double x0, double y0, double x1, double y1)
{
	cairo_new_path(cr);
	cairo_move_to(cr, x1 + 40.0, y0);
	cairo_line_to(cr, x0 + 3.0, y0);
	for (double y = y0 + 4.0; y < y1 - 2.0; y += 4.0) {
		cairo_line_to(cr, x0 + 1.5 + 1.4 * edge_noise(31u, y * 0.21) + 0.8 * edge_noise(53u, y * 0.9), y);
	}
	cairo_line_to(cr, x0 + 3.0, y1);
	cairo_line_to(cr, x1 + 40.0, y1);
	cairo_close_path(cr);
}

static void draw_tray(cairo_t *cr, struct app *a)
{
	const struct layout *l = &a->now;
	double fx = tray_front(a), H = TRAY_Y1 - TRAY_Y0;
	cairo_save(cr);
	cairo_rectangle(cr, 0, TRAY_Y0 - 40, TRAY_EDGE, H + 80);
	cairo_clip(cr);
	/* what a press on the handle is for, first: the tab, and the sheet's edge */
	hit_add(a, fx - 30, (TRAY_Y0 + TRAY_Y1) * 0.5 - 54, 34, 108, HIT_TRAY, 0);
	hit_add(a, fx - 4, TRAY_Y0, TRAY_FRONT + 8, H, HIT_TRAY, 0);
	if (a->tray > 0.002) {
		/* (2026-12-13) not a drawer but a sheet of its own, the parts list, slid out over the drawing
		 * from its right edge: its shadow on the drawing, its paper -- a paler print, its left edge torn
		 * off a pad -- and its title along the top */
		for (int i = 7; i > 0; i--) {
			cairo_save(cr);
			cairo_translate(cr, -1.6 * i, 1.8 * i);
			cairo_set_source_rgba(cr, 0, 0, 0.02, 0.030);
			parts_sheet_path(cr, fx, TRAY_Y0, TRAY_EDGE, TRAY_Y1);
			cairo_fill(cr);
			cairo_restore(cr);
		}
		cairo_save(cr);
		parts_sheet_path(cr, fx, TRAY_Y0, TRAY_EDGE, TRAY_Y1);
		cairo_clip(cr);
		cairo_pattern_t *pg = cairo_pattern_create_linear(fx, 0, TRAY_EDGE, 0);
		cairo_pattern_add_color_stop_rgb(pg, 0.0, 0.16, 0.37, 0.64);
		cairo_pattern_add_color_stop_rgb(pg, 1.0, 0.12, 0.31, 0.57);
		cairo_set_source(cr, pg);
		cairo_paint(cr);
		cairo_pattern_destroy(pg);
		uint32_t seed = 777;
		cairo_set_source_rgba(cr, 1, 1, 1, 0.04);
		for (int i = 0; i < 500; i++) {
			seed = seed * 1103515245u + 12345u;
			double qx = fx + (seed >> 8) % 5000 / 10.0;
			seed = seed * 1103515245u + 12345u;
			double qy = TRAY_Y0 + (seed >> 8) % 3700 / 10.0;
			cairo_rectangle(cr, qx, qy, 1.6, 0.7);
		}
		cairo_fill(cr);
		cairo_restore(cr);
		double x0 = fx + TRAY_FRONT + 8.0, wi = tray_inner_w();
		/* what is chosen on the set for it to fill: a switch's place, or one of the guarded set's */
		bool for_part = a->cc_sel == 0 || a->cc_sel == 1;
		bool for_btn = a->cc_sel >= 10 && a->cc_sel < 30;
		bool on_lid = a->cc_sel >= 10 && a->cc_sel < 14;
		say(cr, "Switches", x0, TRAY_Y0 + 7, 8.5, true, 0, for_btn ? 0.35 : 0.85);
		for (int m = 1; m < N_CCPART; m++) {
			double cx, cy, cw, ch;
			tray_cell(fx, false, m, &cx, &cy, &cw, &ch);
			rect(cr, cx - cw * 0.5 + 2, cy - ch * 0.5 + 2, cw - 4, ch - 4, 0.6, 0.30);
			bool in = part_at(l, m) >= 0;
			bool can = !for_btn && (!in || for_part || m >= CCPART_OWN);
			double al = for_btn ? 0.30 : in ? 0.30 : 1.0;
			if (a->carry_cc == 50 + m) {
				al = 0.15;
			}
			if (can) {
				hit_add(a, cx - cw * 0.5, cy - ch * 0.5, cw, ch, HIT_TRAYPART, m);
				if (is_hot(a, HIT_TRAYPART, m) && a->carry_cc < 0) {
					cairo_set_source_rgba(cr, 1, 1, 1, 0.08);
					cairo_rectangle(cr, cx - cw * 0.5 + 2, cy - ch * 0.5 + 2, cw - 4, ch - 4);
					cairo_fill(cr);
				}
			}
			cairo_save(cr);
			cairo_translate(cr, cx, cy - 4);
			cairo_scale(cr, TRAY_S * 0.9, TRAY_S * 0.9);
			cp_part(cr, l, m, 0, 0, al, false, 1.0);
			cairo_restore(cr);
			cp_word(cr, m >= CCPART_OWN ? l->cc_sword[m - CCPART_OWN] : NULL, CCPART_WORDS[m], cx, cy + 20,
				for_btn ? 0.35 : 1.0);
			if (in && !for_btn) {
				say(cr, "On the set", cx, cy - 8, 7, true, 1, 0.8);
			}
			if (m >= CCPART_OWN) {
				tag_mark(cr, cx + cw * 0.5 - 20, cy - ch * 0.5 + 6, for_btn ? 0.35 : 1.0);
			}
		}
		double by = TRAY_Y0 + 24.0 + 2.0 * TRAY_PART_H + 4.0;
		say(cr, "Buttons", x0, by, 8.5, true, 0, for_part ? 0.35 : 0.85);
		if (on_lid) {
			say(cr, "Shut down, restart and log out go under the lid", x0 + wi, by + 1, 7, false, 2, 0.6);
		}
		for (int b = 0; b < N_CCBTN; b++) {
			double cx, cy, cw, ch;
			tray_cell(fx, true, b, &cx, &cy, &cw, &ch);
			rect(cr, cx - cw * 0.5 + 2, cy - ch * 0.5 + 2, cw - 4, ch - 4, 0.6, 0.30);
			bool in = btn_at(l, b) >= 0;
			bool can = !for_part && !(on_lid && CCBTN_GUARDED(b)) && (!in || for_btn || b >= CCBTN_OWN);
			double al = for_part || (on_lid && CCBTN_GUARDED(b)) ? 0.30 : in ? 0.30 : 1.0;
			if (a->carry_cc == 60 + b) {
				al = 0.15;
			}
			if (can) {
				hit_add(a, cx - cw * 0.5, cy - ch * 0.5, cw, ch, HIT_TRAYBTN, b);
				if (is_hot(a, HIT_TRAYBTN, b) && a->carry_cc < 0) {
					cairo_set_source_rgba(cr, 1, 1, 1, 0.08);
					cairo_rectangle(cr, cx - cw * 0.5 + 2, cy - ch * 0.5 + 2, cw - 4, ch - 4);
					cairo_fill(cr);
				}
			}
			double ring = 0.45 * CP_S * TRAY_S, cap = 0.325 * CP_S * TRAY_S;
			if (in) {
				cp_hole(cr, cx, cy - 8, ring, 1.0);
			} else {
				cp_btn(cr, l, b, cx, cy - 8, ring, cap, al, false);
			}
			cp_word(cr, b >= CCBTN_OWN ? l->cc_word[b - CCBTN_OWN] : NULL, CCBTN_WORDS[b], cx, cy + 15,
				for_part ? 0.35 : 1.0);
			if (in && !for_part) {
				say(cr, "On the set", cx, cy - 12, 6.5, true, 1, 0.8);
			}
			if (b >= CCBTN_OWN) {
				tag_mark(cr, cx + cw * 0.5 - 20, cy - ch * 0.5 + 6, for_part ? 0.35 : 1.0);
			}
		}
		/* with a place chosen on the set: nothing in it */
		if (a->cc_sel >= 0) {
			char u[96];
			upper(TR("Leave it empty"), u, sizeof u);
			double w = text(cr, u, -1000, -1000, 10.5, true, 1.0, 0, g_ink, 0.0) + 18;
			choice(cr, a, "Leave it empty", TRAY_EDGE - 8 - w, TRAY_Y0 + 4, HIT_TRAYNONE, 0, false);
		}
		say_wrap(cr, "Carry a part onto the Control Panel; carry one off it into the drawer to take it off. "
			"Press one of your own to write on its tag.", x0, TRAY_Y1 - 32, 7.5, wi, 0.7);
		/* and the rest of it, under the hand before what it lies over */
		hit_add(a, fx, TRAY_Y0, TRAY_EDGE - fx, H, HIT_TRAYREST, 0);
	}
	/* its edge, and on it the tab it is pulled out by: a strip of the same paper, its corners rounded,
	 * PARTS down it -- in, the sheet itself is under the drawing's edge and only the tab shows */
	double my = (TRAY_Y0 + TRAY_Y1) * 0.5, tx = fx - 4.0;
	if (a->tray <= 0.002) {
		/* (in: a sliver of its edge out from under the drawing's, to say it is there) */
		cairo_save(cr);
		parts_sheet_path(cr, fx, TRAY_Y0 + 8, TRAY_EDGE, TRAY_Y1 - 8);
		cairo_set_source_rgba(cr, 0.16, 0.37, 0.64, 1.0);
		cairo_fill(cr);
		cairo_restore(cr);
	}
	for (int i = 4; i > 0; i--) {
		cairo_new_path(cr);
		rrect_path(cr, tx - 22 - i * 1.2, my - 52 + i * 1.6, 30, 104, 6);
		cairo_set_source_rgba(cr, 0, 0, 0.02, 0.05);
		cairo_fill(cr);
	}
	cairo_new_path(cr);
	rrect_path(cr, tx - 22, my - 52, 30, 104, 6);
	cairo_set_source_rgb(cr, 0.17, 0.39, 0.67);
	cairo_fill_preserve(cr);
	ink(cr, 0.9, 0.8);
	cairo_stroke(cr);
	if (is_hot(a, HIT_TRAY, 0) || a->tray_drag) {
		cairo_new_path(cr);
		rrect_path(cr, tx - 21, my - 51, 28, 102, 5);
		cairo_set_source_rgba(cr, 1, 1, 1, 0.12);
		cairo_fill(cr);
	}
	{
		char u[64];
		upper(TR("Parts"), u, sizeof u);
		cairo_save(cr);
		cairo_translate(cr, tx - 15, my + 36);
		cairo_rotate(cr, -M_PI / 2);
		text(cr, u, 0, 0, 9, true, 1.6, 0, g_ink, 0.95);
		cairo_restore(cr);
		text(cr, a->tray > 0.5 ? "▸" : "◂", tx - 7, my - 46, 10, true, 0, 1, g_ink, 0.8);
	}
	cairo_restore(cr);
}

/* ---- the tag tied to one of the user's own (2026-12-13) ----
 *
 * A manila luggage tag, its string through a brass eyelet and round the part on the drawing: what is
 * written on it is what the desk does with the part -- the word cut round a button's ring or stamped under
 * a toggle, a button's sign and glass, and what it does: one of the desk's own keys, or a command; a
 * toggle's glass, and a command for each way it is thrown. Written on with the keys, a line at a time. */
#define TAG_X0 846.0
#define TAG_X1 1316.0
#define TAG_Y0 112.0
#define TAG_Y1 574.0
#define TAG_WORD_MAX 14     /* letters cut round a ring: more would go round it */
#define TAG_RUN_MAX 400     /* a command (as long as shell.conf's line has room for) */
static const double TAG_PAPER[3] = { 0.90, 0.83, 0.63 };
static const double TAG_PENCIL[3] = { 0.19, 0.16, 0.12 };
enum { TAG_NONE = 0, TAG_WORD, TAG_RUN, TAG_ON, TAG_OFF };

/* the line of the tag a line on it writes in, and how much room there is in it */
static char *tag_buf(struct app *a, int line, size_t *room)
{
	int k = a->tag;
	struct layout *l = &a->now;
	if (k < 0 || k >= DESK_CC_CUSTOMS + DESK_CC_CUSTOM_SWS) {
		return NULL;
	}
	bool sw = k >= DESK_CC_CUSTOMS;
	int j = sw ? k - DESK_CC_CUSTOMS : k;
	switch (line) {
	case TAG_WORD:
		*room = DESK_CC_WORD;
		return sw ? l->cc_sword[j] : l->cc_word[j];
	case TAG_RUN:
		*room = TAG_RUN_MAX + 1;
		return sw ? NULL : l->cc_run[j];
	case TAG_ON:
		*room = TAG_RUN_MAX + 1;
		return sw ? l->cc_on[j] : NULL;
	case TAG_OFF:
		*room = TAG_RUN_MAX + 1;
		return sw ? l->cc_off[j] : NULL;
	default:
		return NULL;
	}
}

/* typed, as on a tag: the typewriter's letters, as written (a command is as it is spelt) */
static double typed(cairo_t *cr, const char *s, size_t n, double x, double y, double size, double alpha)
{
	PangoLayout *lay = pango_cairo_create_layout(cr);
	PangoFontDescription *fd = pango_font_description_new();
	pango_font_description_set_family(fd, desk_font_family(DESK_FONT_TYPE, s));
	pango_font_description_set_absolute_size(fd, size * PANGO_SCALE);
	pango_layout_set_font_description(lay, fd);
	pango_font_description_free(fd);
	pango_layout_set_text(lay, s, (int)n);
	int w, h;
	pango_layout_get_pixel_size(lay, &w, &h);
	if (alpha > 0.0) {
		cairo_set_source_rgba(cr, g_ink[0], g_ink[1], g_ink[2], alpha);
		cairo_move_to(cr, x, y);
		pango_cairo_show_layout(cr, lay);
	}
	g_object_unref(lay);
	return w;
}

/* a line on the tag to write on: its label over it, what is written on it, the caret on the one being
 * written on (steady for a moment after it moves, then blinking) */
static void tag_line(cairo_t *cr, struct app *a, int ln, const char *label, const char *hint, double x,
	double y, double w)
{
	say(cr, label, x, y, 8.5, true, 0, 0.85);
	double ly = y + 14;
	hit_add(a, x - 2, ly - 2, w + 4, 26, HIT_TAGLINE, ln);
	size_t room = 0;
	const char *s = tag_buf(a, ln, &room);
	if (!s) {
		return;
	}
	bool on = a->edit == ln;
	if (on || is_hot(a, HIT_TAGLINE, ln)) {
		cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, on ? 0.30 : 0.16);
		cairo_rectangle(cr, x - 2, ly - 2, w + 4, 24);
		cairo_fill(cr);
	}
	line(cr, x, ly + 21, x + w, ly + 21, on ? 1.4 : 0.9, on ? 0.9 : 0.6);
	size_t len = strlen(s);
	size_t caret = on ? (a->caret <= len ? a->caret : len) : len;
	double before = typed(cr, s, caret, 0, 0, 12.5, 0.0);
	double shift = on ? fmax(0.0, before - (w - 10)) : 0.0;
	cairo_save(cr);
	cairo_rectangle(cr, x, ly - 2, w, 24);
	cairo_clip(cr);
	if (len) {
		typed(cr, s, len, x + 2 - shift, ly + 2, 12.5, 0.95);
	} else if (!on && hint) {
		char u[160];
		upper(TR(hint), u, sizeof u);
		text(cr, u, x + 2, ly + 5, 8.5, false, 0.6, 0, g_ink, 0.40);
	}
	if (on) {
		double t = now_s() - a->caret_at;
		if (t < 0.6 || fmod(t, 1.0) < 0.5) {
			line(cr, x + 2 - shift + before + 0.5, ly + 1, x + 2 - shift + before + 0.5, ly + 19, 1.3, 0.95);
		}
	}
	cairo_restore(cr);
}

static void draw_tag(cairo_t *cr, struct app *a)
{
	const struct layout *l = &a->now;
	int k = a->tag;
	bool sw = k >= DESK_CC_CUSTOMS;
	int j = sw ? k - DESK_CC_CUSTOMS : k;
	g_ink = TAG_PENCIL;
	cairo_save(cr);
	/* where the part is on the drawing, for the string (one in the drawer has it in the drawer) */
	double px = 0.0, py = 0.0;
	bool tied = false;
	if (sw) {
		int at = part_at(l, CCPART_OWN + j);
		if (at >= 0) {
			cp_place(l, at, &px, &py);
			tied = true;
		}
	} else {
		int at = btn_at(l, CCBTN_OWN + j);
		if (at >= 0) {
			if (at < 4) {
				cp_slot(l, at, &px, &py);
			} else {
				cp_under(l, at - 4, &px, &py);
			}
			tied = true;
		}
	}
	/* the tag: its shadow, the card with its corners cut at the eyelet's end, the eyelet */
	double x0 = TAG_X0, y0 = TAG_Y0, x1 = TAG_X1, y1 = TAG_Y1, cut = 34;
	for (int i = 6; i > 0; i--) {
		cairo_new_path(cr);
		cairo_set_source_rgba(cr, 0, 0, 0, 0.03 * (1.0 - i / 6.0) * 2.0);
		cairo_rectangle(cr, x0 + 3 - i, y0 + 5 - i, x1 - x0 + 2 * i, y1 - y0 + 2 * i);
		cairo_fill(cr);
	}
	cairo_new_path(cr);
	cairo_move_to(cr, x0 + cut, y0);
	cairo_line_to(cr, x1, y0);
	cairo_line_to(cr, x1, y1);
	cairo_line_to(cr, x0, y1);
	cairo_line_to(cr, x0, y0 + cut);
	cairo_close_path(cr);
	cairo_set_source_rgb(cr, TAG_PAPER[0], TAG_PAPER[1], TAG_PAPER[2]);
	cairo_fill_preserve(cr);
	cairo_set_source_rgba(cr, 0.45, 0.36, 0.20, 0.8);
	cairo_set_line_width(cr, 1.2);
	cairo_stroke(cr);
	double ex = x0 + 22, ey = y0 + 22;
	cairo_new_path(cr);
	cairo_arc(cr, ex, ey, 11, 0, 2 * M_PI);
	cairo_set_source_rgb(cr, 0.80, 0.66, 0.36);
	cairo_fill(cr);
	cairo_new_path(cr);
	cairo_arc(cr, ex, ey, 5.5, 0, 2 * M_PI);
	cairo_set_source_rgb(cr, 0.09, 0.24, 0.48);
	cairo_fill(cr);
	if (tied) {
		/* its string, to the part on the drawing */
		cairo_new_path(cr);
		cairo_move_to(cr, ex, ey);
		cairo_curve_to(cr, ex - 80, ey + 40, px + 60, py - 90, px, py);
		cairo_set_source_rgba(cr, 0.92, 0.90, 0.82, 0.85);
		cairo_set_line_width(cr, 1.6);
		cairo_stroke(cr);
	}
	/* what a press anywhere on it is for: below, what is on it, first */
	double x = x0 + 46, w = x1 - 22 - x;
	double y = y0 + 14;
	{
		char u[96];
		upper(TR(sw ? CCPART_WORDS[CCPART_OWN + j] : CCBTN_WORDS[CCBTN_OWN + j]), u, sizeof u);
		text(cr, u, x, y, 15, true, 1.2, 0, g_ink, 1.0);
		say(cr, sw ? "A toggle: thrown on, then off" : "A button: pressed, it does one thing", x, y + 22, 8, false,
			0, 0.7);
	}
	y += 44;
	tag_line(cr, a, TAG_WORD, sw ? "The word under it" : "The word on its ring", "Type a word", x, y, 240);
	{
		/* its glass */
		double gx = x + 260;
		say(cr, sw ? "Its lamp" : "Its cap", gx, y, 8.5, true, 0, 0.85);
		int glass = sw ? l->cc_lamp[j] : l->cc_cap[j];
		for (int c = 0; c < DESK_CCL_COUNT; c++) {
			double cx = gx + 11 + c * 30, cy = y + 26;
			cairo_new_path(cr);
			cairo_arc(cr, cx, cy, 10, 0, 2 * M_PI);
			cairo_set_source_rgb(cr, CCL_RGB[c][0] * 0.85, CCL_RGB[c][1] * 0.85, CCL_RGB[c][2] * 0.85);
			cairo_fill(cr);
			circle(cr, cx, cy, glass == c ? 13 : 10.5, glass == c ? 1.8 : 0.8, glass == c ? 0.95 : 0.5);
			hit_add(a, cx - 14, cy - 14, 28, 28, HIT_TAGGLASS, c);
		}
		char u[64];
		upper(TR(CCL_WORDS[glass]), u, sizeof u);
		text(cr, u, gx, y + 42, 7.5, true, 0.6, 0, g_ink, 0.75);
	}
	y += 62;
	if (!sw) {
		/* its sign: none, then the set's own and the rest, each drawn as it would be etched */
		say(cr, "The sign in its cap", x, y, 8.5, true, 0, 0.85);
		y += 16;
		for (int i = 0; i < DESK_CCI_COUNT; i++) {
			double cx = x + (i % 15) * 27.6, cy = y + (i / 15) * 28.0;
			bool chosen = l->cc_sign[j] == i;
			if (is_hot(a, HIT_TAGSIGN, i)) {
				cairo_set_source_rgba(cr, g_ink[0], g_ink[1], g_ink[2], 0.10);
				cairo_rectangle(cr, cx, cy, 25, 25);
				cairo_fill(cr);
			}
			rect(cr, cx, cy, 25, 25, chosen ? 1.7 : 0.7, chosen ? 0.95 : 0.45);
			if (i == 0) {
				line(cr, cx + 8, cy + 12.5, cx + 17, cy + 12.5, 1.1, 0.6);
			} else {
				ink(cr, 1.1, 0.9);
				desk_console_sign_path(cr, i, cx + 12.5, cy + 12.5, 8.5);
				cairo_stroke(cr);
			}
			hit_add(a, cx, cy, 25, 25, HIT_TAGSIGN, i);
		}
		y += 2 * 28.0 + 12;
		/* what it does */
		say(cr, "Pressed, it", x, y, 8.5, true, 0, 0.85);
		y += 16;
		bool key = l->cc_desk[j] >= 0;
		double cx = x;
		cx += choice(cr, a, "Presses one of the desk's keys", cx, y, HIT_TAGDOES, 0, key) + 8;
		{
			/* (the second under the first, where the two are too long for one line: German) */
			char u[96];
			upper(TR("Runs a command"), u, sizeof u);
			if (cx + text(cr, u, -1000, -1000, 10.5, true, 1.0, 0, g_ink, 0.0) + 18 > x + w) {
				cx = x;
				y += 28;
			}
		}
		choice(cr, a, "Runs a command", cx, y, HIT_TAGDOES, 1, !key);
		y += 34;
		if (key) {
			cx = x;
			for (int d = 0; d < N_DESKKEY; d++) {
				char u[96];
				upper(TR(DESKKEY_WORDS[d]), u, sizeof u);
				double cw = text(cr, u, -1000, -1000, 10.5, true, 1.0, 0, g_ink, 0.0) + 18;
				if (cx + cw > x + w) {
					cx = x;
					y += 28;
				}
				cx += choice(cr, a, DESKKEY_WORDS[d], cx, y, HIT_TAGKEY, d, l->cc_desk[j] == d) + 6;
			}
			y += 30;
		} else {
			tag_line(cr, a, TAG_RUN, "The command", "playerctl play-pause", x, y, w);
			y += 44;
			say_wrap(cr, "Run as the desk runs one, by the shell, with the Control Panel left up.", x, y, 7.5, w,
				0.65);
		}
	} else {
		tag_line(cr, a, TAG_ON, "Thrown on, it runs", "nmcli connection up my-vpn", x, y, w);
		y += 50;
		tag_line(cr, a, TAG_OFF, "Thrown off, it runs", "nmcli connection down my-vpn", x, y, w);
		y += 50;
		say_wrap(cr, "It is off when the desk starts. Each is run by the shell as the toggle is thrown.", x, y, 7.5,
			w, 0.65);
	}
	{
		char u[64];
		upper(TR("Done"), u, sizeof u);
		double dw = text(cr, u, -1000, -1000, 10.5, true, 1.0, 0, g_ink, 0.0) + 18;
		choice(cr, a, "Done", x1 - 16 - dw, y0 + 12, HIT_TAGDONE, 0, false);
	}
	hit_add(a, x0, y0, x1 - x0, y1 - y0, HIT_TAGREST, 0);
	cairo_restore(cr);
	g_ink = INK;
}

/* ---- a part's corner, pulled to make it bigger or smaller (2026-12-13) ---- */

/* Where one of the parts that may be made another size (DESK_CCZ_*) is on the sheet: its middle, and
 * its grip -- the corner of it the hand takes, at its bottom right. False for a button not on the set. */
static bool cp_grip(const struct layout *l, int x, double *cx, double *cy, double *gx, double *gy)
{
	if (x < DESK_CCZ_PANEL) {
		double tu[DESK_CCT_COUNT], ts[DESK_CCT_COUNT];
		cp_tower(l, tu, ts);
		struct desk_cct_box b = desk_cct_sized(DESK_CCT_BOX[x], cp_z(l, x));
		*cx = CP_CX + tu[x] * CP_S;
		*cy = cp_ty(ts[x]);
		double r = b.r > 0.0 ? b.r * 0.7071 : 0.0;
		*gx = b.r > 0.0 ? *cx + r * CP_S : CP_CX + (tu[x] + b.u1) * CP_S;
		*gy = b.r > 0.0 ? *cy + r * CP_S : cp_ty(ts[x] + b.s0);
		return true;
	}
	if (x < DESK_CCZ_BUTTONS) {
		int k = DESK_CCN_LEFT + x - DESK_CCZ_PANEL;
		double u[DESK_CCN_COUNT], s[DESK_CCN_COUNT];
		cp_panel(l, u, s);
		double S = CP_S * cp_z(l, x);
		*cx = CP_CX + u[k] * CP_S;
		*cy = cp_py(s[k]);
		bool place = k == DESK_CCN_LEFT || k == DESK_CCN_RIGHT;
		*gx = *cx + (place ? 0.54 : 0.40 * 0.7071) * S;
		*gy = *cy + (place ? 0.49 : 0.40 * 0.7071) * S;
		return true;
	}
	int b = x - DESK_CCZ_BUTTONS, at = btn_at(l, b);
	if (at < 0) {
		return false;
	}
	if (at < 4) {
		cp_slot(l, at, cx, cy);
	} else {
		cp_under(l, at - 4, cx, cy);
	}
	double r = 0.45 * CP_S * cp_zb(l, b) * (at < 4 ? 1.0 : 0.8) * 0.7071;
	*gx = *cx + r;
	*gy = *cy + r;
	return true;
}

/* Does the part go where it is, made that big, with the rest as they are (console-parts.h) */
static bool cp_grows(const struct layout *now, int x, double z)
{
	struct layout l = *now;
	l.cc_scale[x] = (int)lround(z * 100.0) == 100 ? 0 : (int)lround(z * 100.0);
	if (x < DESK_CCZ_PANEL) {
		double u[DESK_CCT_COUNT], s[DESK_CCT_COUNT], zt[DESK_CCT_COUNT];
		cp_tower(&l, u, s);
		cp_zt(&l, zt);
		return cp_tower_fits_one(&l, x, u, s, zt);
	}
	double u[DESK_CCN_COUNT], s[DESK_CCN_COUNT], zn[DESK_CCN_COUNT];
	cp_panel(&l, u, s);
	cp_zn(&l, zn);
	if (x < DESK_CCZ_BUTTONS) {
		return desk_ccn_fits_one(DESK_CCN_LEFT + x - DESK_CCZ_PANEL, u, s, zn, l.cc_left);
	}
	return cp_lid_ok(&l);
}

/* the part a hand on the sheet is on, as one that may be made another size, or -1 */
static int cp_grip_of(const struct app *a)
{
	const struct layout *l = &a->now;
	if (a->hot < 0) {
		return -1;
	}
	switch (a->hot_kind) {
	case HIT_CCGROW:
		return a->hot_value;
	case HIT_CCTOWER:
		return DESK_CCZ_TOWER + a->hot_value;
	case HIT_CCPLACE:
		return DESK_CCZ_PANEL + a->hot_value;
	case HIT_CCPANEL:
		return DESK_CCZ_PANEL + 2 + a->hot_value - DESK_CCN_LOCK;
	case HIT_CCLIDBTN:
		return l->cc_lid[a->hot_value] >= 0 ? DESK_CCZ_BUTTONS + l->cc_lid[a->hot_value] : -1;
	case HIT_CCUNDER:
		return l->cc_under[a->hot_value] >= 0 ? DESK_CCZ_BUTTONS + l->cc_under[a->hot_value] : -1;
	default:
		return -1;
	}
}

/* the grip: a small square with the two ways it goes in it; and, pulled, how big it is now */
static void cp_grip_draw(cairo_t *cr, const struct app *a, int x, double gx, double gy)
{
	bool hot = is_hot(a, HIT_CCGROW, x) || a->grow == x;
	cairo_new_path(cr);
	cairo_rectangle(cr, gx - 5, gy - 5, 10, 10);
	cairo_set_source_rgba(cr, 0.10, 0.25, 0.55, 0.95);
	cairo_fill_preserve(cr);
	ink(cr, 1.2, hot ? 1.0 : 0.8);
	cairo_stroke(cr);
	line(cr, gx - 3, gy - 3, gx + 3, gy + 3, 1.0, 0.95);
	line(cr, gx + 3, gy + 3, gx + 3, gy + 0.5, 1.0, 0.95);
	line(cr, gx + 3, gy + 3, gx + 0.5, gy + 3, 1.0, 0.95);
	line(cr, gx - 3, gy - 3, gx - 3, gy - 0.5, 1.0, 0.95);
	line(cr, gx - 3, gy - 3, gx - 0.5, gy - 3, 1.0, 0.95);
	if (a->grow == x || hot) {
		char t[16];
		snprintf(t, sizeof t, "%d%%", (int)lround(cp_size(&a->now, x) * 100.0));
		text(cr, t, gx + 9, gy + 2, 8.5, true, 0.6, 0, INK, 0.95);
	}
}

static void draw_console(cairo_t *cr, struct app *a, double PX, double PW)
{
	const struct layout *l = &a->now;
	/* (2026-12-13) what lies over the column -- the tag being written on, or the parts drawer --
	 * is under the hand before anything it lies over: its hits first, worked out on a surface of
	 * nothing, and drawn last, over the rest */
	bool tag = a->tag >= 0;
	if (tag) {
		draw_tag(a->measure, a);
	} else {
		draw_tray(a->measure, a);
	}
	/* (2026-12-13) the grip of the part under the hand -- or being pulled -- before anything
	 * else on the drawing, so that it is the grip the hand takes there */
	int grip = a->grow >= 0 ? a->grow : a->carry_cc < 0 ? cp_grip_of(a) : -1;
	double grip_x = 0.0, grip_y = 0.0, grip_cx, grip_cy;
	if (grip >= 0 && !cp_grip(l, grip, &grip_cx, &grip_cy, &grip_x, &grip_y)) {
		grip = -1;
	}
	if (grip >= 0) {
		hit_add(a, grip_x - 8, grip_y - 8, 16, 16, HIT_CCGROW, grip);
	}
	/* the case: its cheeks, the fold between the tower and the panel, the lip, the ledge in front */
	rect(cr, CP_X0, CP_T0 - 8, CP_X1 - CP_X0, CP_P1 - CP_T0 + 8, 1.8, 0.92);
	rect(cr, CP_X0, CP_T0 - 8, 0.72 * CP_S, CP_P1 - CP_T0 + 8, 1.0, 0.8);
	rect(cr, CP_X1 - 0.72 * CP_S, CP_T0 - 8, 0.72 * CP_S, CP_P1 - CP_T0 + 8, 1.0, 0.8);
	line(cr, CP_X0 + 0.72 * CP_S, CP_P0, CP_X1 - 0.72 * CP_S, CP_P0, 1.2, 0.9);
	double lx0 = CP_CX - 4.90 * CP_S, lx1 = CP_CX - 1.35 * CP_S;
	rect(cr, lx0, CP_P1, lx1 - lx0, 30, 1.2, 0.85);
	{
		char u[64];
		upper(TR("Control Panel"), u, sizeof u);
		text(cr, u, (lx0 + lx1) * 0.5, CP_P1 + 8, 9, true, 1.4, 1, INK, 0.8);
	}
	/* the tower's parts where they stand (console-parts.h); the part in the hand where it would be
	 * put down, in red where it will not go */
	double tu[DESK_CCT_COUNT], ts[DESK_CCT_COUNT], zt[DESK_CCT_COUNT], zn[DESK_CCN_COUNT];
	cp_tower(l, tu, ts);
	cp_zt(l, zt);
	cp_zn(l, zn);
	int held = a->carry_cc >= 40 && a->carry_cc < 40 + DESK_CCT_COUNT ? a->carry_cc - 40 : -1;
	bool held_fits = true, held_panel = false;
	double hu = 0.0, hs = 0.0;
	if (held >= 0) {
		cp_tower_drop(a, &hu, &hs, &held_panel);
		double nu[DESK_CCT_COUNT], ns[DESK_CCT_COUNT];
		memcpy(nu, tu, sizeof nu);
		memcpy(ns, ts, sizeof ns);
		nu[held] = hu;
		ns[held] = hs;
		struct layout hl = *l;
		hl.cc_at_set |= 1 << held;
		hl.cc_at_panel = held_panel ? hl.cc_at_panel | 1 << held : hl.cc_at_panel & ~(1 << held);
		held_fits = cp_tower_fits_one(&hl, held, nu, ns, zt);
	}
	unsigned on = cp_tp(l);
	/* the brass strip between the halves: on the tower, and down the panel to the row along the lip,
	 * each unless a part stands across its line there */
	double pu[DESK_CCN_COUNT], ps[DESK_CCN_COUNT];
	cp_panel(l, pu, ps);
	double ldu = cp_lid_du(l);
	double sx = CP_CX + (l->cc_left ? -0.30 : 0.30) * CP_S;
	if (desk_cct_strip_clear_on(tu, ts, zt, l->cc_left, on, false)) {
		line(cr, sx, CP_T0 + 6, sx, CP_P0, 1.1, 0.85);
	}
	if (desk_ccn_strip_clear(pu, ps, zn, l->cc_left) && desk_cct_strip_clear_on(tu, ts, zt, l->cc_left, on, true)) {
		line(cr, sx, CP_P0, sx, cp_py(DESK_CCN_STRIP_S0), 1.1, 0.85);
	}
	/* the aerial's foot */
	circle(cr, cp_x(l, 4.10), cp_ty(1.22), 4.0, 1.2, 0.85);
	for (int k = 0; k < DESK_CCT_COUNT; k++) {
		double bx, by, bw, bh;
		bool kp = (on >> k) & 1u;
		cp_tower_box(k, tu[k], ts[k], zt[k], kp, &bx, &by, &bw, &bh);
		if (k != held) {
			hit_add(a, bx, by, bw, bh, HIT_CCTOWER, k);
		}
		cp_tower_part(cr, k, CP_CX + tu[k] * CP_S, kp ? cp_py(ts[k]) : cp_ty(ts[k]), k == held ? 0.30 : 1.0,
			zt[k]);
		if (is_hot(a, HIT_CCTOWER, k) && a->carry_cc < 0) {
			cairo_set_source_rgba(cr, 1, 1, 1, 0.07);
			cairo_rectangle(cr, bx, by, bw, bh);
			cairo_fill(cr);
		}
		bool was = (a->was.cc_at_set >> k) & 1, now = (l->cc_at_set >> k) & 1;
		if (k != held && !cp_tower_fits_one(l, k, tu, ts, zt)) {
			/* will not go there with the rest: a red box round it, and no signing until it does */
			cairo_new_path(cr);
			cairo_set_source_rgba(cr, RED[0], RED[1], RED[2], 0.95);
			cairo_set_line_width(cr, 1.6);
			cairo_rectangle(cr, bx - 3, by - 3, bw + 6, bh + 6);
			cairo_stroke(cr);
		} else if (was != now || (now && (l->cc_at_u[k] != a->was.cc_at_u[k]
			|| l->cc_at_s[k] != a->was.cc_at_s[k]
			|| ((l->cc_at_panel ^ a->was.cc_at_panel) >> k & 1)))) {
			cloud(cr, bx - 5, by - 5, bw + 10, bh + 10, 6);
		}
	}
	if (held >= 0) {
		double bx, by, bw, bh;
		cp_tower_box(held, hu, hs, zt[held], held_panel, &bx, &by, &bw, &bh);
		cp_tower_part(cr, held, CP_CX + hu * CP_S, held_panel ? cp_py(hs) : cp_ty(hs), 1.0, zt[held]);
		cairo_new_path(cr);
		cairo_set_source_rgba(cr, held_fits ? INK[0] : RED[0], held_fits ? INK[1] : RED[1],
			held_fits ? INK[2] : RED[2], 0.9);
		cairo_set_line_width(cr, 1.4);
		dashed(cr, 3, 3);
		cairo_rectangle(cr, bx - 3, by - 3, bw + 6, bh + 6);
		cairo_stroke(cr);
		cairo_set_dash(cr, NULL, 0, 0);
	}
	/* the pilot lenses along the lip */
	for (int k = 0; k < 6; k++) {
		double u = -3.63 + k * (2.0 * 3.63 / 5.0);
		circle(cr, CP_CX + u * CP_S, cp_py(-1.579), 3.5, 1.0, 0.75);
	}
	/* its measures (2026-12-13): across over the tower, the tower and the panel up its left --
	 * the set at 50 mm to its unit, twice that for a large one, which has twice the room -- and what
	 * is what, called out */
	{
		double room = CP_ROOMS[l->cc_size >= 0 && l->cc_size < 3 ? l->cc_size : 1]
			* (l->cc_size == 0 ? 0.85 : 1.0);
		dim_h(cr, CP_X0, CP_X1, CP_T0 - 22, CP_T0, CP_T0, (int)lround(10.10 * 50.0 * room / 5.0) * 5);
		dim_v(cr, CP_T0, CP_P0, CP_X0 - 34, CP_X0, CP_X0, (int)lround(2.90 * 50.0 * room / 5.0) * 5);
		dim_v(cr, CP_P0, CP_P1, CP_X0 - 34, CP_X0, CP_X0, (int)lround(3.43 * 50.0 * room / 5.0) * 5);
		leader(cr, CP_X1 - 0.36 * CP_S, CP_T0 + 0.4 * CP_S, CP_X1 + 18, CP_T0 + 8, "Tower", true);
		leader(cr, CP_X1 - 0.36 * CP_S, CP_P0 + 0.5 * CP_S, CP_X1 + 18, CP_P0 + 34, "Panel", true);
		leader(cr, CP_X1 - 0.36 * CP_S, cp_py(-1.579), CP_X1 + 18, CP_P1 + 22, "Pilot lamps", true);
	}
	/* LOCK and SLEEP -- made in front of the switches -- wherever they are (one in the hand faint where it
	 * was); taken up, carried */
	for (int k = DESK_CCN_LOCK; k <= DESK_CCN_SLEEP; k++) {
		double x = CP_CX + pu[k] * CP_S, y = cp_py(ps[k]), S = CP_S * zn[k];
		if (a->carry_cc != 80 + k) {
			hit_add(a, x - 0.40 * S, y - 0.40 * S, 0.80 * S, 0.80 * S, HIT_CCPANEL, k);
		}
		cp_button(cr, x, y, 0.395 * S, 0.285 * S, k == DESK_CCN_LOCK ? LOCK_RGB : SLEEP_RGB,
			k == DESK_CCN_LOCK ? "LOCK" : "SLEEP", a->carry_cc == 80 + k ? 0.30 : 1.0);
		if (is_hot(a, HIT_CCPANEL, k) && a->carry_cc < 0) {
			cairo_new_path(cr);
			cairo_set_source_rgba(cr, 1, 1, 1, 0.08);
			cairo_arc(cr, x, y, 0.40 * S, 0, 2 * M_PI);
			cairo_fill(cr);
		}
	}

	/* ---- what can be moved: hits first, the nearest the hand first ---- */
	double ring = 0.45 * CP_S, cap = 0.325 * CP_S;
	for (int k = 0; k < 4; k++) {
		double x, y, rl = ring * cp_zb(l, l->cc_lid[k]), ru = ring * 0.8 * cp_zb(l, l->cc_under[k]);
		cp_slot(l, k, &x, &y);
		if (a->carry_cc != 10 + k && a->carry_cc != 30) {
			hit_add(a, x - rl, y - rl, 2 * rl, 2 * rl, HIT_CCLIDBTN, k);
		}
		cp_under(l, k, &x, &y);
		if (a->carry_cc != 20 + k) {
			hit_add(a, x - ru, y - ru, 2 * ru, 2 * ru, HIT_CCUNDER, k);
		}
	}
	for (int k = 0; k < 2; k++) {
		double x, y, S = CP_S * zn[DESK_CCN_LEFT + k];
		cp_place(l, k, &x, &y);
		if (a->carry_cc != k) {
			hit_add(a, x - 0.66 * S, y - 0.62 * S, 1.32 * S, 1.40 * S, HIT_CCPLACE, k);
		}
	}
	/* the lid, and the lock with it: carried along the panel */
	{
		double ua = (l->cc_left ? -4.10 : 0.38) + ldu, ub = (l->cc_left ? -0.38 : 4.10) + ldu;
		if (a->carry_cc != 30) {
			hit_add(a, CP_CX + ua * CP_S, cp_py(1.70), (ub - ua) * CP_S, 3.10 * CP_S, HIT_CCLID, 0);
		}
	}

	/* the switches' places */
	for (int k = 0; k < 2; k++) {
		double x, y, zp = zn[DESK_CCN_LEFT + k], S = CP_S * zp;
		cp_place(l, k, &x, &y);
		if (a->carry_cc == k) {
			cp_part(cr, l, 0, x, y, 0.6, true, zp);
			continue;
		}
		cp_part(cr, l, l->cc_place[k], x, y, 1.0, true, zp);
		if ((is_hot(a, HIT_CCPLACE, k) && a->carry_cc < 0) || a->cc_sel == k) {
			cairo_set_source_rgba(cr, 1, 1, 1, a->cc_sel == k ? 0.13 : 0.07);
			cairo_rectangle(cr, x - 0.66 * S, y - 0.62 * S, 1.32 * S, 1.40 * S);
			cairo_fill(cr);
		}
		int m = l->cc_place[k];
		if (m != a->was.cc_place[k] || (m >= CCPART_OWN && own_changed(a, DESK_CC_CUSTOMS + m - CCPART_OWN))) {
			cloud(cr, x - 0.66 * S - 6, y - 0.62 * S - 6, 1.32 * S + 12, 1.40 * S + 12, 6);
		}
	}
	/* the guarded set: the lid, with what is on it */
	if (a->carry_cc == 30) {
		ink(cr, 1.0, 0.5);
		dashed(cr, 5, 4);
		double ua = (l->cc_left ? -3.36 : 0.42) + ldu;
		cairo_rectangle(cr, CP_CX + ua * CP_S, cp_py(1.57), 2.94 * CP_S, 2.87 * CP_S);
		cairo_stroke(cr);
		cairo_set_dash(cr, NULL, 0, 0);
	} else {
		cp_lid(cr, l->cc_left, ldu * CP_S, 1.0);
		if (is_hot(a, HIT_CCLID, 0) && a->carry_cc < 0) {
			double ua = (l->cc_left ? -4.10 : 0.38) + ldu;
			cairo_set_source_rgba(cr, 1, 1, 1, 0.06);
			cairo_rectangle(cr, CP_CX + ua * CP_S, cp_py(1.70), 3.72 * CP_S, 3.10 * CP_S);
			cairo_fill(cr);
		}
		for (int k = 0; k < 4; k++) {
			double x, y;
			cp_slot(l, k, &x, &y);
			int b = l->cc_lid[k];
			double al = a->carry_cc == 10 + k ? 0.35 : 1.0, zb = cp_zb(l, b);
			if (b < 0 || a->carry_cc == 10 + k) {
				cp_hole(cr, x, y, ring, 1.0);
			} else {
				cp_btn(cr, l, b, x, y, ring * zb, cap * zb, al, true);
			}
			if ((is_hot(a, HIT_CCLIDBTN, k) && a->carry_cc < 0) || a->cc_sel == 10 + k) {
				cairo_set_source_rgba(cr, 1, 1, 1, a->cc_sel == 10 + k ? 0.16 : 0.10);
				cairo_arc(cr, x, y, ring * zb, 0, 2 * M_PI);
				cairo_fill(cr);
			}
			if (b >= CCBTN_OWN && own_changed(a, b - CCBTN_OWN) && a->carry_cc != 10 + k) {
				cloud(cr, x - ring * zb - 5, y - ring * zb - 5, 2 * ring * zb + 10, 2 * ring * zb + 16, 5);
			}
		}
		if (memcmp(l->cc_lid, a->was.cc_lid, sizeof l->cc_lid)) {
			double ua = (l->cc_left ? -3.36 : 0.42) + ldu;
			cloud(cr, CP_CX + ua * CP_S - 6, cp_py(1.57) - 8, 2.94 * CP_S + 12, 2.87 * CP_S + 14, 7);
		}
	}
	if (l->cc_left != a->was.cc_left) {
		double ua = (l->cc_left ? -4.20 : 0.30) + ldu;
		cloud(cr, CP_CX + ua * CP_S - 4, cp_py(1.80), 3.95 * CP_S, 3.25 * CP_S, 8);
	}
	/* the panel's five: in red where one will not go with the rest -- no signing until it does -- and a
	 * cloud round one moved (the one in the hand is ringed where it would go) */
	for (int k = 0; k < DESK_CCN_COUNT; k++) {
		static const int HELD[DESK_CCN_COUNT] = { 30, 0, 1, 80 + DESK_CCN_LOCK, 80 + DESK_CCN_SLEEP };
		if (a->carry_cc == HELD[k]) {
			continue;
		}
		double bx, by, bw, bh;
		cp_panel_box(k, l->cc_left, zn, pu[k], ps[k], &bx, &by, &bw, &bh);
		bool was = (a->was.cc_pat_set >> k) & 1, now = (l->cc_pat_set >> k) & 1;
		if (!desk_ccn_fits_one(k, pu, ps, zn, l->cc_left)) {
			cairo_new_path(cr);
			cairo_set_source_rgba(cr, RED[0], RED[1], RED[2], 0.95);
			cairo_set_line_width(cr, 1.6);
			cairo_rectangle(cr, bx - 3, by - 3, bw + 6, bh + 6);
			cairo_stroke(cr);
		} else if (l->cc_left == a->was.cc_left && (was != now || (now
			&& (l->cc_pat_u[k] != a->was.cc_pat_u[k] || l->cc_pat_s[k] != a->was.cc_pat_s[k])))) {
			cloud(cr, bx - 5, by - 5, bw + 10, bh + 10, 6);
		}
	}
	/* under the lid */
	{
		double x0 = 1e9, x1 = -1e9;
		for (int k = 0; k < 4; k++) {
			double x, y;
			cp_under(l, k, &x, &y);
			x0 = fmin(x0, x);
			x1 = fmax(x1, x);
			int b = l->cc_under[k];
			double ru = ring * 0.8 * cp_zb(l, b);
			if (b < 0 || a->carry_cc == 20 + k) {
				cp_hole(cr, x, y, ring * 0.8, 1.0);
			} else {
				cp_btn(cr, l, b, x, y, ru, cap * 0.8 * cp_zb(l, b), 1.0, true);
			}
			if ((is_hot(a, HIT_CCUNDER, k) && a->carry_cc < 0) || a->cc_sel == 20 + k) {
				cairo_set_source_rgba(cr, 1, 1, 1, a->cc_sel == 20 + k ? 0.16 : 0.10);
				cairo_arc(cr, x, y, ru, 0, 2 * M_PI);
				cairo_fill(cr);
			}
			if (b >= CCBTN_OWN && own_changed(a, b - CCBTN_OWN) && a->carry_cc != 20 + k) {
				cloud(cr, x - ru - 5, y - ru - 5, 2 * ru + 10, 2 * ru + 16, 5);
			}
		}
		ink(cr, 0.9, 0.6);
		dashed(cr, 3, 4);
		cairo_rectangle(cr, x0 - 1.0 * CP_S, CP_UY, x1 - x0 + 2.0 * CP_S, 140);
		cairo_stroke(cr);
		cairo_set_dash(cr, NULL, 0, 0);
		say(cr, "Under the lid", x0 - 1.0 * CP_S, CP_UY - 16, 8.5, true, 0, 0.8);
		if (memcmp(l->cc_under, a->was.cc_under, sizeof l->cc_under)) {
			cloud(cr, x0 - 1.0 * CP_S - 6, CP_UY - 6, x1 - x0 + 2.0 * CP_S + 12, 152, 7);
		}
	}

	/* ---- its parts, in the column (under the drawer, or the tag, when either is over it) ---- */
	if (!tag && a->tray < 0.999) {
		double y = 92;
		say(cr, "The Control Panel", PX, y, 15, true, 0, 1.0);
		line(cr, PX, y + 24, PX + PW, y + 24, 1.2, 0.92);
		y += 34;
		say(cr, "Where the lid is", PX, y, 9.5, true, 0, 0.85);
		y += 18;
		double x = PX;
		/* (lit where the lid is; as it is put, it may be in the middle, neither; chosen, the set as made
		 * with it that side) */
		x += choice(cr, a, "At the left", x, y, HIT_CCSIDE, 1, pu[DESK_CCN_LID] <= -1.0) + 8;
		choice(cr, a, "At the right", x, y, HIT_CCSIDE, 0, pu[DESK_CCN_LID] >= 1.0);
		y += 36;
		say(cr, "Size of the Control Panel", PX, y, 9.5, true, 0, 0.85);
		y += 18;
		x = PX;
		for (int i = 0; i < 3; i++) {
			x += choice(cr, a, CCSIZE_WORDS[i], x, y, HIT_CCSIZE, i, l->cc_size == i) + 8;
		}
		y += 36;
		say(cr, "The case's enamel", PX, y, 9.5, true, 0, 0.85);
		y += 18;
		x = PX;
		for (int i = 0; i < N_CCFIN; i++) {
			char u[96];
			upper(TR(CCFIN_WORDS[i]), u, sizeof u);
			double cw = text(cr, u, -1000, -1000, 10.5, true, 1.0, 0, INK, 0.0) + 18 + 16;
			if (x + cw > PX + PW - 34) {
				x = PX;
				y += 28;
			}
			cairo_new_path(cr);
			cairo_rectangle(cr, x + 4, y + 5, 12, 12);
			cairo_set_source_rgb(cr, CCFIN_RGB[i][0], CCFIN_RGB[i][1], CCFIN_RGB[i][2]);
			cairo_fill_preserve(cr);
			ink(cr, 0.7, 0.85);
			cairo_stroke(cr);
			x += choice(cr, a, CCFIN_WORDS[i], x + 18, y, HIT_CCFIN, i, l->cc_finish == i) + 18 + 8;
		}
		y += 36;
		say(cr, "Its cheeks and lid", PX, y, 9.5, true, 0, 0.85);
		y += 18;
		x = PX;
		for (int i = 0; i < 2; i++) {
			x += choice(cr, a, CCWOOD_WORDS[i], x, y, HIT_CCWOOD, i, l->cc_wood == i) + 8;
		}
		y += 36;
		say(cr, "As they were made", PX, y, 9.5, true, 0, 0.85);
		y += 18;
		x = PX;
		x += choice(cr, a, "The tower's parts", x, y, HIT_CCTOWER_HOME, 0, l->cc_at_set == 0) + 8;
		x += choice(cr, a, "The panel's parts", x, y, HIT_CCPANEL_HOME, 0, l->cc_pat_set == 0) + 8;
		bool sized = false;
		for (int k = 0; k < DESK_CCZ_COUNT; k++) {
			sized |= l->cc_scale[k] != 0;
		}
		choice(cr, a, "Their sizes", x, y, HIT_CCSIZES_HOME, 0, !sized);
		y += 36;
		y += say_wrap(cr, "Pull out the parts drawer at the right to choose the switches and the buttons, your own "
			"among them.", PX, y, 9.5, PW - 40, 0.8);
		say_wrap(cr, "Carry the lid along the panel (what is in its way goes round it), and the rest anywhere: red "
			"where it will not go. A button, or a switch's part, carried onto another place changes places with "
			"what is there. Pull a part's corner to make it bigger or smaller: a LARGE Control Panel has more room "
			"for them.", PX, fmax(462, y + 14), 9.5, PW - 40, 0.78);
	}

	/* the grip, over the part it is the corner of */
	if (grip >= 0) {
		cp_grip_draw(cr, a, grip, grip_x, grip_y);
	}

	/* ---- over the column: the tag, or the drawer; then what is in the hand, over everything ---- */
	a->no_hits = true;
	if (tag) {
		draw_tag(cr, a);
	} else {
		draw_tray(cr, a);
	}
	a->no_hits = false;
	if (a->carry_cc >= 80 && a->carry_cc < 80 + DESK_CCN_COUNT) {
		/* LOCK or SLEEP in the hand: over the other, that ringed (the two change places); over the panel,
		 * where it would go down */
		int k = a->carry_cc - 80, o = k == DESK_CCN_LOCK ? DESK_CCN_SLEEP : DESK_CCN_LOCK;
		double ox = CP_CX + pu[o] * CP_S, oy = cp_py(ps[o]);
		if (hypot(a->carry_cx - ox, a->carry_cy - oy) < 0.45 * CP_S * zn[o]) {
			ink(cr, 1.4, 0.85);
			dashed(cr, 3, 3);
			cairo_new_path(cr);
			cairo_arc(cr, ox, oy, 0.40 * CP_S * zn[o] + 5, 0, 2 * M_PI);
			cairo_stroke(cr);
			cairo_set_dash(cr, NULL, 0, 0);
		} else if (cp_over_panel(a->carry_cx, a->carry_cy)) {
			double u[DESK_CCN_COUNT], s[DESK_CCN_COUNT];
			bool ok = cp_panel_drop(l, k, a->carry_cx, a->carry_cy, u, s);
			cp_panel_ring(cr, k, l->cc_left, zn, u[k], s[k], ok);
		}
		cp_button(cr, a->carry_cx, a->carry_cy - 8, 0.395 * CP_S * zn[k], 0.285 * CP_S * zn[k],
			k == DESK_CCN_LOCK ? LOCK_RGB : SLEEP_RGB, k == DESK_CCN_LOCK ? "LOCK" : "SLEEP", 1.0);
		return;
	}
	if (a->carry_cc >= 0 && a->carry_cc != 30 && a->carry_cc < 40) {
		goto hand_cc;
	}
	if (a->carry_cc >= 50) {
		goto hand_cc;
	}
	if (a->carry_cc == 30) {
		/* the lid on its way along the panel: where it would go down, and where what is in its way would
		 * go round to */
		double u[DESK_CCN_COUNT], s[DESK_CCN_COUNT];
		bool ok = cp_lid_drop(l, (a->carry_cx - CP_CX) / CP_S, u, s);
		for (int k = 0; k < DESK_CCN_COUNT; k++) {
			if (k == DESK_CCN_LID || fabs(u[k] - pu[k]) > 1e-6 || fabs(s[k] - ps[k]) > 1e-6) {
				cp_panel_ring(cr, k, l->cc_left, zn, u[k], s[k], ok);
			}
		}
		double hu, hs;
		desk_ccn_home(DESK_CCN_LID, l->cc_left, &hu, &hs);
		cp_lid(cr, l->cc_left, a->carry_cx - (CP_CX + hu * CP_S), 0.9);
	}
	return;
hand_cc:;
	/* a switch's part, or a button, in the hand: where it would go ringed (in red where it may not go),
	 * or the drawer it would go into */
	int part = carried_part(a), btn = carried_btn(a);
	int to = cp_target(a);
	bool into_tray = a->carry_cc < 50 && tray_over(a, a->carry_cx, a->carry_cy);
	if (part >= 0 || a->carry_cc < 2) {
		bool onto = to >= 0 && (a->carry_cc >= 50 || to != a->carry_cc);
		if (!onto && a->carry_cc < 2 && !into_tray && cp_over_panel(a->carry_cx, a->carry_cy)) {
			/* its place, carried there with it */
			double u[DESK_CCN_COUNT], s[DESK_CCN_COUNT];
			int k = DESK_CCN_LEFT + a->carry_cc;
			bool ok = cp_panel_drop(l, k, a->carry_cx, a->carry_cy, u, s);
			cp_panel_ring(cr, k, l->cc_left, zn, u[k], s[k], ok);
		}
		if (onto && !into_tray) {
			double tx, ty, S = CP_S * zn[DESK_CCN_LEFT + to];
			cp_place(l, to, &tx, &ty);
			ink(cr, 1.4, 0.85);
			dashed(cr, 3, 3);
			cairo_rectangle(cr, tx - 0.66 * S - 4, ty - 0.62 * S - 4, 1.32 * S + 8, 1.40 * S + 8);
			cairo_stroke(cr);
			cairo_set_dash(cr, NULL, 0, 0);
		}
		cp_part(cr, l, part, a->carry_cx, a->carry_cy - 8, 1.0, true,
			a->carry_cc < 2 ? zn[DESK_CCN_LEFT + a->carry_cc] : 1.0);
	} else if (btn >= 0) {
		int from = a->carry_cc >= 10 && a->carry_cc < 14 ? a->carry_cc - 10
			: a->carry_cc >= 20 && a->carry_cc < 24 ? a->carry_cc - 16 : -1;
		bool fits = cp_btn_fits(l, btn, from, to);
		if (to >= 0 && !into_tray) {
			double tx, ty;
			if (to < 4) {
				cp_slot(l, to, &tx, &ty);
			} else {
				cp_under(l, to - 4, &tx, &ty);
			}
			double r = (to >= 4 ? ring * 0.8 : ring) * cp_zb(l, btn);
			cairo_new_path(cr);
			cairo_set_source_rgba(cr, fits ? INK[0] : RED[0], fits ? INK[1] : RED[1], fits ? INK[2] : RED[2], 0.9);
			cairo_set_line_width(cr, 1.4);
			dashed(cr, 3, 3);
			cairo_arc(cr, tx, ty, r + 5, 0, 2 * M_PI);
			cairo_stroke(cr);
			cairo_set_dash(cr, NULL, 0, 0);
		}
		cp_btn(cr, l, btn, a->carry_cx, a->carry_cy - 8, ring * cp_zb(l, btn), cap * cp_zb(l, btn), 1.0, true);
	}
	if (into_tray) {
		/* into the drawer: off the set */
		double fx = tray_front(a);
		cairo_set_source_rgba(cr, 1, 1, 1, 0.06);
		cairo_rectangle(cr, fx, TRAY_Y0, TRAY_EDGE - fx, TRAY_Y1 - TRAY_Y0);
		cairo_fill(cr);
		say(cr, "Into the drawer: off the set", (fx + TRAY_EDGE) * 0.5, TRAY_Y1 - 50, 9, true, 1, 0.9);
	}
}

static void tray_go(struct app *a, bool out);

/* A switch's part put in a place: from the other place, the two change places; from the drawer, what
 * was here goes into it. */
static void cc_put_part(struct layout *l, int place, int m)
{
	int at = part_at(l, m);
	if (m <= 0 || at == place) {
		return;
	}
	if (at >= 0) {
		l->cc_place[at] = l->cc_place[place];
	}
	l->cc_place[place] = m;
}

/* A button put in one of the eight places (0 .. 7): from another, the two change places; from the
 * drawer, what was here goes into it (cp_btn_fits has said it may). */
static void cc_put_btn(struct layout *l, int slot, int b)
{
	int at = btn_at(l, b);
	if (b < 0 || at == slot) {
		return;
	}
	int *here = cp_place8(l, slot);
	if (at >= 0) {
		*cp_place8(l, at) = *here;
	}
	*here = b;
}

/* a place on the set chosen, to be given something out of the drawer: which comes out for it */
static void cc_select(struct app *a, int sel)
{
	a->cc_sel = sel;
	if (sel >= 0) {
		a->tray_auto = false;
		if (a->tray_to < 0.5) {
			tray_go(a, true);
		}
	}
}

/* the tag of one of the user's own (0 .. 3 their buttons, 4 and 5 their toggles), turned up to be
 * written on: its word first, if there is none yet */
static void cc_tag_open(struct app *a, int k)
{
	a->tag = k;
	a->cc_sel = -1;
	size_t room = 0;
	const char *w = tag_buf(a, TAG_WORD, &room);
	a->edit = w && !w[0] ? TAG_WORD : TAG_NONE;
	a->caret = 0;
	a->caret_at = now_s();
	desk_sound_play(DESK_SND_CORNER_LIFT, 0.5, 0.6, 0.0);
}

/* a point (x, y) of sheet k as k lies, in the measure of sheet j as j lies (lie_xfy, and back through it as
 * sheet_xy does) */
static void lie_into(const struct app *a, int k, int j, double x, double y, double *ox, double *oy)
{
	double px = VW * 0.5, py = SHEET_M * 0.5;
	double c = cos(a->lie_th[k]), sn = sin(a->lie_th[k]), tc = cos(a->lie_th[j]), ts = sin(a->lie_th[j]);
	double wx = px + a->lie_dx[k] + (x - px) * c - (y - py) * sn;
	double wy = py + a->lie_dy[k] + (x - px) * sn + (y - py) * c;
	double qx = wx - px - a->lie_dx[j], qy = wy - py - a->lie_dy[j];
	*ox = px + qx * tc + qy * ts;
	*oy = py - qx * ts + qy * tc;
}

/* page k's tab as the hand finds it from the top sheet (sheet_xy, draw_sheet's measure): where it stands
 * as its sheet lies, turned back through how the top one lies -- a box round it (they lie turned a little
 * only) */
static void tab_box(const struct app *a, int k, double *bx, double *by, double *bw, double *bh)
{
	int top = a->pile[PILE_TOP];
	double py = SHEET_M * 0.5;
	double lo_x = 1e9, lo_y = 1e9, hi_x = -1e9, hi_y = -1e9;
	for (int i = 0; i < 4; i++) {
		double x = i & 1 ? g_tab_x1[k] + TAB_FOOT * 0.5 : g_tab_x0[k] - TAB_FOOT * 0.5;
		double y = i & 2 ? py + 1.0 : py - TAB_H - 1.0;
		double lx, ly;
		lie_into(a, k, top, x, y, &lx, &ly);
		lo_x = fmin(lo_x, lx);
		hi_x = fmax(hi_x, lx);
		lo_y = fmin(lo_y, ly);
		hi_y = fmax(hi_y, ly);
	}
	*bx = lo_x - 6.0;
	*by = lo_y - py;
	*bw = hi_x - lo_x;
	*bh = hi_y - lo_y;
}

/* ---- the clock's page (2026-12-16) ----
 *
 * The clock from above, as big as the drawing has room for: its case, the well in its top, the display's
 * window and its four keys, what each is printed on it; under it the clock from the front, of what it is made;
 * under that what each key turns up. Carry a key onto another and they change places; choose one, and in the
 * column what it is. The column: what its case is made of, the light its display is lit with, what its keys
 * are, twelve hours or twenty-four, the seconds, the colon, and the WORLD page's three towns -- pressing one
 * puts up a tag of the towns there are. As shell.conf has them (clock-parts.h). */
#define CK_U 66.0                                       /* the sheet's measure for a room unit */
#define CK_CX 420.0                                     /* the clock's middle across */
#define CK_Y0 168.0                                     /* its far edge, from above */
#define CK_HXU 5.16                                     /* (draw.c ROOM_GADGETS: half its width and depth, */
#define CK_HZU 0.93                                     /* its height, the well's inset) */
#define CK_HU 0.95
#define CK_INU 0.20
#define CK_F (CK_U * 2.0 * (CK_HXU - CK_INU) / 492.0)   /* the face's pixels (draw.c CLK_W) to the sheet's */
#define CK_FX0 (CK_CX - (CK_HXU - CK_INU) * CK_U)       /* the face's top left, from above */
#define CK_FY0 (CK_Y0 + CK_INU * CK_U)
#define CK_FRONT 400.0                                  /* the clock from the front: its foot */
#define CK_PAGES 478.0                                  /* what the keys turn up: the row's top */

/* where key i is, from above (draw.c clk_key_x, clk_key_y) */
static void ck_key_box(int i, double *x, double *y, double *w, double *h)
{
	*x = CK_FX0 + (376.0 + (i & 1) * 58.0) * CK_F;
	*y = CK_FY0 + (6.0 + (i >> 1) * 35.0) * CK_F;
	*w = 54.0 * CK_F;
	*h = 29.0 * CK_F;
}

/* the key under (x, y) on the drawing, or -1 */
static int ck_key_at(double x, double y)
{
	for (int i = 0; i < 4; i++) {
		double kx, ky, kw, kh;
		ck_key_box(i, &kx, &ky, &kw, &kh);
		if (x >= kx - 6 && x < kx + kw + 6 && y >= ky - 6 && y < ky + kh + 6) {
			return i;
		}
	}
	return -1;
}

/* a key as the drawing has it: its cap, its lamp, what is printed on it (smaller, to fit) */
static void ck_key_draw(cairo_t *cr, int kind, double x, double y, double w, double h, double alpha, double lw)
{
	ink(cr, lw, alpha);
	rrect_path(cr, x, y, w, h, 4.0);
	cairo_stroke(cr);
	circle(cr, x + 8.0, y + h * 0.5, 2.6, 0.8, alpha);
	char u[64];
	upper(TR(DESK_CKK_WORDS[kind]), u, sizeof u);
	double size = 10.0, tw = text(cr, u, -1000, -1000, size, true, 0.6, 0, g_ink, 0.0);
	if (tw > w - 20.0) {
		size *= (w - 20.0) / tw;
	}
	text(cr, u, x + 12.0 + (w - 14.0) * 0.5, y + h * 0.5 - size * 0.62, size, true, 0.6, 1, g_ink, alpha);
}

/* a label at the end of a line from a point, as leader has, of words already put together */
static void ck_leader(cairo_t *cr, double px, double py, double sx, double sy, const char *u, bool right)
{
	circle(cr, px, py, 1.6, 1.0, DIM_A + 0.1);
	line(cr, px, py, sx, sy, 0.7, DIM_A);
	double tw = text(cr, u, -1000, -1000, 8.0, true, 1.0, 0, INK, 0.0);
	double ex = right ? sx + tw + 8.0 : sx - tw - 8.0;
	line(cr, sx, sy, ex, sy, 0.7, DIM_A);
	text(cr, u, right ? sx + 4.0 : ex + 4.0, sy - 11.0, 8.0, true, 1.0, 0, INK, DIM_A + 0.25);
}

/* a chip with a swatch before it, on to the next line where there is no room; its width */
static double ck_swatch_chip(cairo_t *cr, struct app *a, const char *word, const double rgb[3], double *x, double *y,
	double x0, double x1, int kind, int value, bool chosen)
{
	char u[96];
	upper(TR(word), u, sizeof u);
	double cw = text(cr, u, -1000, -1000, 10.5, true, 1.0, 0, INK, 0.0) + 18 + 18;
	if (*x + cw > x1 && *x > x0) {
		*x = x0;
		*y += 28;
	}
	cairo_new_path(cr);
	cairo_rectangle(cr, *x + 4, *y + 5, 12, 12);
	cairo_set_source_rgb(cr, rgb[0], rgb[1], rgb[2]);
	cairo_fill_preserve(cr);
	ink(cr, 0.7, 0.85);
	cairo_stroke(cr);
	double w = choice(cr, a, word, *x + 18, *y, kind, value, chosen) + 18;
	*x += w + 8;
	return w;
}

/* the name a WORLD page's town is shown by */
static void ck_town_name(const struct layout *l, int i, char *out, size_t n)
{
	if (l->ck_town[i] >= 0) {
		snprintf(out, n, "%s", DESK_CK_TOWN[l->ck_town[i]].name);
		return;
	}
	char zone[96];
	const char *z = l->ck_zone[i];
	if (!desk_ck_town(z, strlen(z), out, n, zone, sizeof zone)) {
		snprintf(out, n, "?");
	}
}

/* what a page shows, as the drawing sketches it (in the display's own letters: they are not translated) */
static void ck_page_sketch(const struct layout *l, int kind, char *a1, size_t n1, char *a2, size_t n2)
{
	char t[3][16];
	switch (kind) {
	case DESK_CKK_CLOCK:
		snprintf(a1, n1, "%s", l->ck_12h ? "12:34 PM" : "12:34");
		snprintf(a2, n2, "%s", l->ck_seconds ? "56  VOL 60" : "VOL 60");
		break;
	case DESK_CKK_DAY:
		snprintf(a1, n1, "DEC/16/2026");
		a2[0] = '\0';
		break;
	case DESK_CKK_MEDIA:
		snprintf(a1, n1, "TITLE / ARTIST");
		snprintf(a2, n2, "|<  >  >|  VOL");
		break;
	case DESK_CKK_PC:
		snprintf(a1, n1, "BATT POWER CPU");
		snprintf(a2, n2, "RAM NET");
		break;
	case DESK_CKK_WORLD:
		for (int i = 0; i < DESK_CK_TOWNS; i++) {
			ck_town_name(l, i, t[i], sizeof t[i]);
		}
		snprintf(a1, n1, "%s  %s", t[0], t[1]);
		snprintf(a2, n2, "%s", t[2]);
		break;
	case DESK_CKK_ALARM:
		snprintf(a1, n1, "%s", l->ck_12h ? "7:00 AM  ON" : "07:00  ON");
		snprintf(a2, n2, "BELL  ZZ");
		break;
	default:
		snprintf(a1, n1, "05:00  SET");
		snprintf(a2, n2, ">  []");
		break;
	}
}

/* the tag of the towns, for the WORLD page's town ck_tag: tied to the column, a town to a line in three
 * columns, the one it is ringed, and done */
#define CKT_X0 838.0
#define CKT_Y0 84.0
#define CKT_X1 1324.0
#define CKT_Y1 520.0
static void ck_town_tag(cairo_t *cr, struct app *a)
{
	const struct layout *l = &a->now;
	int row = a->ck_tag;
	g_ink = TAG_PENCIL;
	cairo_save(cr);
	double x0 = CKT_X0, y0 = CKT_Y0, x1 = CKT_X1, y1 = CKT_Y1, cut = 30;
	for (int i = 6; i > 0; i--) {
		cairo_new_path(cr);
		cairo_set_source_rgba(cr, 0, 0, 0, 0.03 * (1.0 - i / 6.0) * 2.0);
		cairo_rectangle(cr, x0 + 3 - i, y0 + 5 - i, x1 - x0 + 2 * i, y1 - y0 + 2 * i);
		cairo_fill(cr);
	}
	cairo_new_path(cr);
	cairo_move_to(cr, x0 + cut, y0);
	cairo_line_to(cr, x1, y0);
	cairo_line_to(cr, x1, y1);
	cairo_line_to(cr, x0, y1);
	cairo_line_to(cr, x0, y0 + cut);
	cairo_close_path(cr);
	cairo_set_source_rgb(cr, TAG_PAPER[0], TAG_PAPER[1], TAG_PAPER[2]);
	cairo_fill_preserve(cr);
	cairo_set_source_rgba(cr, 0.45, 0.36, 0.20, 0.8);
	cairo_set_line_width(cr, 1.2);
	cairo_stroke(cr);
	double ex = x0 + 20, ey = y0 + 20;
	cairo_new_path(cr);
	cairo_arc(cr, ex, ey, 10, 0, 2 * M_PI);
	cairo_set_source_rgb(cr, 0.80, 0.66, 0.36);
	cairo_fill(cr);
	cairo_new_path(cr);
	cairo_arc(cr, ex, ey, 5, 0, 2 * M_PI);
	cairo_set_source_rgb(cr, 0.09, 0.24, 0.48);
	cairo_fill(cr);
	char head[160], u[220];
	snprintf(head, sizeof head, TR("The WORLD page's town %d"), row + 1);
	upper(head, u, sizeof u);
	text(cr, u, x0 + 44, y0 + 12, 12, true, 1.0, 0, g_ink, 0.95);
	/* a zone of the user's own, written in shell.conf: shown, and kept while it is the one */
	double ty = y0 + 46;
	if (l->ck_town[row] < 0) {
		char nm[16];
		ck_town_name(l, row, nm, sizeof nm);
		snprintf(head, sizeof head, "%s (%s)", nm, l->ck_zone[row]);
		text(cr, head, x0 + 20, ty, 9, true, 0.6, 0, g_ink, 0.85);
		ty += 20;
	}
	const int rows = (DESK_CK_TOWN_COUNT + 2) / 3;
	const double cw = (x1 - x0 - 40) / 3.0, rh = (y1 - 52 - ty) / rows;
	for (int i = 0; i < DESK_CK_TOWN_COUNT; i++) {
		double cx = x0 + 20 + (i / rows) * cw, cy = ty + (i % rows) * rh;
		bool chosen = l->ck_town[row] == i;
		if (is_hot(a, HIT_CKTOWN, i)) {
			cairo_new_path(cr);
			cairo_set_source_rgba(cr, g_ink[0], g_ink[1], g_ink[2], 0.10);
			cairo_rectangle(cr, cx, cy, cw - 8, rh - 2);
			cairo_fill(cr);
		}
		if (chosen) {
			ink(cr, 1.3, 0.9);
			rrect_path(cr, cx + 1, cy + 1, cw - 10, rh - 4, 6.0);
			cairo_stroke(cr);
		}
		text(cr, DESK_CK_TOWN[i].name, cx + 8, cy + (rh - 11) * 0.5, 9.5, chosen, 0.6, 0, g_ink, chosen ? 1.0 : 0.85);
		hit_add(a, cx, cy, cw - 8, rh - 2, HIT_CKTOWN, i);
	}
	char du[64];
	upper(TR("Done"), du, sizeof du);
	double dw = text(cr, du, -1000, -1000, 10.5, true, 1.0, 0, g_ink, 0.0) + 18;
	choice(cr, a, "Done", x1 - 20 - dw, y1 - 36, HIT_CKTOWNDONE, 0, false);
	/* (the rest of it the tag's: what is under it is not pressed through it -- last, for the first hit found
	 * is the one) */
	hit_add(a, x0, y0, x1 - x0, y1 - y0, HIT_TAGREST, 0);
	cairo_restore(cr);
	g_ink = INK;
}

static void draw_clock(cairo_t *cr, struct app *a, double PX, double PW)
{
	const struct layout *l = &a->now;
	/* ---- from above ---- */
	say(cr, "From above", 80, 120, 10, false, 0, 0.9);
	double x0 = CK_CX - CK_HXU * CK_U, x1 = CK_CX + CK_HXU * CK_U;
	double y0 = CK_Y0, y1 = CK_Y0 + 2.0 * CK_HZU * CK_U;
	ink(cr, 1.8, 0.92);
	rrect_path(cr, x0, y0, x1 - x0, y1 - y0, 0.14 * CK_U);
	cairo_stroke(cr);
	/* the well */
	ink(cr, 1.0, 0.8);
	rrect_path(cr, x0 + CK_INU * CK_U, y0 + CK_INU * CK_U, x1 - x0 - 2.0 * CK_INU * CK_U, y1 - y0 - 2.0 * CK_INU * CK_U,
		0.05 * CK_U);
	cairo_stroke(cr);
	dim_h(cr, x0, x1, y0 - 26, y0, y0, (int)lround(2.0 * CK_HXU * 50.0));
	dim_v(cr, y0, y1, x1 + 26, x1, x1, (int)lround(2.0 * CK_HZU * 50.0));
	/* the display's window: lit the colour it is lit, the time sketched on it */
	double wx = CK_FX0 + 8.0 * CK_F, wy = CK_FY0 + 6.0 * CK_F, ww = 356.0 * CK_F, wh = 64.0 * CK_F;
	const double *lit = DESK_CKD_RGB[l->ck_display];
	cairo_new_path(cr);
	rrect_path(cr, wx, wy, ww, wh, 5.0);
	cairo_set_source_rgba(cr, lit[0], lit[1], lit[2], 0.20);
	cairo_fill(cr);
	ink(cr, 1.2, 0.9);
	rrect_path(cr, wx, wy, ww, wh, 5.0);
	cairo_stroke(cr);
	if (l->ck_display == DESK_CKD_VFD) {
		/* (a fluorescent display: its grid, hatched) */
		cairo_save(cr);
		rrect_path(cr, wx, wy, ww, wh, 5.0);
		cairo_clip(cr);
		ink(cr, 0.5, 0.30);
		for (double d = -wh; d < ww; d += 7.0) {
			cairo_move_to(cr, wx + d, wy);
			cairo_line_to(cr, wx + d + wh * 0.6, wy + wh);
		}
		cairo_stroke(cr);
		cairo_restore(cr);
	}
	{
		static const int DIG[4] = { 1, 2, 3, 4 };
		double dh = wh * 0.62, dw = dh * 0.52, dx = wx + 22.0, dy = wy + (wh - dh) * 0.5;
		for (int i = 0; i < 4; i++) {
			seg_digit(cr, dx + i * (dw + 10.0) + (i >= 2 ? 12.0 : 0.0), dy, dw, dh, DIG[i], 2.2);
		}
		circle(cr, dx + 2 * (dw + 10.0) + 2.0, dy + dh * 0.32, 1.6, 1.6, 0.9);
		circle(cr, dx + 2 * (dw + 10.0) + 2.0, dy + dh * 0.70, 1.6, 1.6, 0.9);
		if (l->ck_seconds) {
			seg_digit(cr, dx + 4 * (dw + 10.0) + 26.0, dy + dh * 0.45, dw * 0.45, dh * 0.55, 5, 1.6);
			seg_digit(cr, dx + 4 * (dw + 10.0) + 26.0 + dw * 0.55, dy + dh * 0.45, dw * 0.45, dh * 0.55, 6, 1.6);
		}
	}
	if (l->ck_display != a->was.ck_display || l->ck_seconds != a->was.ck_seconds || l->ck_colon != a->was.ck_colon
		|| l->ck_12h != a->was.ck_12h) {
		cloud(cr, wx - 8, wy - 8, ww + 16, wh + 16, 7);
	}
	{
		char u[96], wd[64];
		upper(TR(DESK_CKD_WORDS[l->ck_display]), wd, sizeof wd);
		snprintf(u, sizeof u, "%s", wd);
		ck_leader(cr, wx + ww * 0.62, wy + wh * 0.86, wx + ww * 0.70, y1 + 22, u, true);
	}
	/* the keys */
	for (int i = 0; i < 4; i++) {
		double kx, ky, kw, kh;
		ck_key_box(i, &kx, &ky, &kw, &kh);
		if (a->ck_carry == i) {
			ink(cr, 1.0, 0.55);
			dashed(cr, 5, 4);
			rrect_path(cr, kx, ky, kw, kh, 4.0);
			cairo_stroke(cr);
			cairo_set_dash(cr, NULL, 0, 0);
			continue;
		}
		bool sel = a->ck_sel == i;
		if (is_hot(a, HIT_CKKEY, i) && a->ck_carry < 0) {
			cairo_new_path(cr);
			cairo_set_source_rgba(cr, 1, 1, 1, 0.10);
			rrect_path(cr, kx, ky, kw, kh, 4.0);
			cairo_fill(cr);
		}
		ck_key_draw(cr, l->ck_keys[i], kx, ky, kw, kh, 0.95, sel ? 2.4 : 1.2);
		if (sel) {
			ink(cr, 1.0, 0.8);
			dashed(cr, 3, 3);
			rrect_path(cr, kx - 5, ky - 5, kw + 10, kh + 10, 7.0);
			cairo_stroke(cr);
			cairo_set_dash(cr, NULL, 0, 0);
		}
		hit_add(a, kx - 3, ky - 3, kw + 6, kh + 6, HIT_CKKEY, i);
		if (l->ck_keys[i] != a->was.ck_keys[i]) {
			cloud(cr, kx - 7, ky - 7, kw + 14, kh + 14, 6);
		}
	}
	if (a->ck_carry >= 0) {
		/* in the hand: where it would go ringed, it over the drawing */
		double kx, ky, kw, kh;
		ck_key_box(0, &kx, &ky, &kw, &kh);
		int to = ck_key_at(a->ck_cx, a->ck_cy);
		if (to >= 0 && to != a->ck_carry) {
			double tx, ty, tw, th;
			ck_key_box(to, &tx, &ty, &tw, &th);
			ink(cr, 1.4, 0.85);
			dashed(cr, 3, 3);
			rrect_path(cr, tx - 5, ty - 5, tw + 10, th + 10, 7.0);
			cairo_stroke(cr);
			cairo_set_dash(cr, NULL, 0, 0);
		}
		ck_key_draw(cr, l->ck_keys[a->ck_carry], a->ck_cx - kw * 0.5, a->ck_cy - kh * 0.5 - 6, kw, kh, 0.95, 1.6);
	}
	/* ---- from the front: of what it is made ---- */
	say(cr, "From the front", 80, CK_FRONT - CK_HU * CK_U - 30, 10, false, 0, 0.9);
	double fy0 = CK_FRONT - CK_HU * CK_U;
	const double *cc = DESK_CKC_RGB[l->ck_case];
	cairo_new_path(cr);
	rrect_path(cr, x0, fy0, x1 - x0, CK_FRONT - fy0, 0.14 * CK_U);
	cairo_set_source_rgba(cr, cc[0], cc[1], cc[2], 0.35);
	cairo_fill(cr);
	cairo_save(cr);
	rrect_path(cr, x0, fy0, x1 - x0, CK_FRONT - fy0, 0.14 * CK_U);
	cairo_clip(cr);
	/* hatched as a drawing has what a thing is made of: the grain along it for teak, the brushing for
	 * aluminium, a stipple for the plastics */
	if (l->ck_case == DESK_CKC_TEAK) {
		ink(cr, 0.6, 0.45);
		for (int k = 0; k < 7; k++) {
			double yy = fy0 + 6 + k * 8.0;
			cairo_move_to(cr, x0, yy);
			for (double xx = x0; xx <= x1; xx += 12.0) {
				cairo_line_to(cr, xx, yy + 2.2 * sin(xx * 0.021 + k * 1.7) + 1.2 * sin(xx * 0.07 + k));
			}
		}
		cairo_stroke(cr);
	} else if (l->ck_case == DESK_CKC_ALUMINIUM) {
		ink(cr, 0.4, 0.40);
		for (double yy = fy0 + 3; yy < CK_FRONT; yy += 3.0) {
			cairo_move_to(cr, x0, yy);
			cairo_line_to(cr, x1, yy);
		}
		cairo_stroke(cr);
	} else {
		cairo_set_source_rgba(cr, INK[0], INK[1], INK[2], l->ck_case == DESK_CKC_IVORY ? 0.40 : 0.28);
		unsigned seed = 1216u;
		for (int k = 0; k < 260; k++) {
			seed = seed * 1103515245u + 12345u;
			double xx = x0 + (double)((seed >> 8) % 10000u) / 10000.0 * (x1 - x0);
			seed = seed * 1103515245u + 12345u;
			double yy = fy0 + (double)((seed >> 8) % 10000u) / 10000.0 * (CK_FRONT - fy0);
			cairo_rectangle(cr, xx, yy, 1.1, 1.1);
		}
		cairo_fill(cr);
	}
	cairo_restore(cr);
	ink(cr, 1.8, 0.92);
	rrect_path(cr, x0, fy0, x1 - x0, CK_FRONT - fy0, 0.14 * CK_U);
	cairo_stroke(cr);
	line(cr, x0 - 30, CK_FRONT, x1 + 30, CK_FRONT, 1.4, 0.8);
	dim_v(cr, fy0, CK_FRONT, x1 + 26, x1, x1, (int)lround(CK_HU * 50.0));
	{
		char u[96];
		upper(TR(DESK_CKC_WORDS[l->ck_case]), u, sizeof u);
		ck_leader(cr, x0 + (x1 - x0) * 0.78, fy0 + (CK_FRONT - fy0) * 0.5, x0 + (x1 - x0) * 0.86, CK_FRONT + 26, u,
			true);
	}
	if (l->ck_case != a->was.ck_case) {
		cloud(cr, x0 - 9, fy0 - 9, x1 - x0 + 18, CK_FRONT - fy0 + 18, 8);
	}
	/* ---- what each key turns up ---- */
	say(cr, "What each key turns up", 80, CK_PAGES - 24, 10, false, 0, 0.9);
	for (int i = 0; i < 4; i++) {
		double bx = 80 + i * 172.0, by = CK_PAGES + 18, bw = 160.0, bh = 50.0;
		char u[64], s1[64], s2[64];
		upper(TR(DESK_CKK_WORDS[l->ck_keys[i]]), u, sizeof u);
		text(cr, u, bx, CK_PAGES, 9.5, true, 0.8, 0, INK, 0.9);
		cairo_new_path(cr);
		rrect_path(cr, bx, by, bw, bh, 4.0);
		cairo_set_source_rgba(cr, lit[0], lit[1], lit[2], 0.14);
		cairo_fill(cr);
		ink(cr, 1.0, 0.8);
		rrect_path(cr, bx, by, bw, bh, 4.0);
		cairo_stroke(cr);
		ck_page_sketch(l, l->ck_keys[i], s1, sizeof s1, s2, sizeof s2);
		text_printed(cr, s1, bx + 8, by + 8, 10, false, 0.4, 0, INK, 0.85);
		text_printed(cr, s2, bx + 8, by + 28, 10, false, 0.4, 0, INK, 0.7);
	}
	say_wrap(cr, "Carry a key onto another and they change places; choose one, then what it is in the column. WORLD "
		"keeps the time in three towns; TIMER is a kitchen timer: the wheel over it sets the minutes, a press "
		"starts it; ALARM rings every day at its time: the wheel over its hours or minutes sets it, the bell puts "
		"it on or off. On the desk, the clock's right button brings this page.", 80, CK_PAGES + 92, 9.5, 640, 0.8);

	/* ---- the column ---- */
	if (a->ck_tag >= 0) {
		ck_town_tag(cr, a);
		return;
	}
	double y = 92;
	say(cr, "The clock", PX, y, 15, true, 0, 1.0);
	line(cr, PX, y + 24, PX + PW, y + 24, 1.2, 0.92);
	y += 34;
	say(cr, "Its case", PX, y, 9.5, true, 0, 0.85);
	y += 18;
	double x = PX;
	for (int i = 0; i < DESK_CKC_COUNT; i++) {
		ck_swatch_chip(cr, a, DESK_CKC_WORDS[i], DESK_CKC_RGB[i], &x, &y, PX, PX + PW - 10, HIT_CKCASE, i,
			l->ck_case == i);
	}
	y += 36;
	say(cr, "Its display", PX, y, 9.5, true, 0, 0.85);
	y += 18;
	x = PX;
	for (int i = 0; i < DESK_CKD_COUNT; i++) {
		ck_swatch_chip(cr, a, DESK_CKD_WORDS[i], DESK_CKD_RGB[i], &x, &y, PX, PX + PW - 10, HIT_CKDISP, i,
			l->ck_display == i);
	}
	y += 36;
	say(cr, a->ck_sel >= 0 ? "What the chosen key is" : "Its keys: choose one on the drawing", PX, y, 9.5, true, 0,
		0.85);
	y += 18;
	x = PX;
	for (int k = 0; k < DESK_CKK_COUNT; k++) {
		bool on = false;
		for (int i = 0; i < 4; i++) {
			on |= l->ck_keys[i] == k;
		}
		char u[64];
		upper(TR(DESK_CKK_WORDS[k]), u, sizeof u);
		double cw = text(cr, u, -1000, -1000, 10.5, true, 1.0, 0, INK, 0.0) + 18;
		if (x + cw > PX + PW - 10 && x > PX) {
			x = PX;
			y += 28;
		}
		bool is_sel = a->ck_sel >= 0 && l->ck_keys[a->ck_sel] == k;
		x += choice(cr, a, DESK_CKK_WORDS[k], x, y, HIT_CKKIND, k, is_sel) + 8;
		if (on && !is_sel) {
			/* (on the clock already: a dot under it) */
			cairo_new_path(cr);
			cairo_arc(cr, x - 8 - cw * 0.5, y + 26, 1.8, 0, 2 * M_PI);
			cairo_set_source_rgba(cr, INK[0], INK[1], INK[2], 0.8);
			cairo_fill(cr);
		}
	}
	y += 40;
	{
		/* the three pairs, side by side */
		static const char *const HEAD[3] = { "Hours", "Seconds", "The colon" };
		static const char *const WORD[3][2] = { { "24-hour", "12-hour" }, { "Shown", "Hidden" },
			{ "Beats", "Steady" } };
		const int kind[3] = { HIT_CKHOURS, HIT_CKSEC, HIT_CKCOLON };
		const bool first[3] = { !l->ck_12h, l->ck_seconds, l->ck_colon };
		double colw = PW / 3.0;
		for (int c = 0; c < 3; c++) {
			double cx = PX + c * colw;
			say(cr, HEAD[c], cx, y, 9.5, true, 0, 0.85);
			choice(cr, a, WORD[c][0], cx, y + 18, kind[c], c == 0 ? 0 : 1, first[c]);
			choice(cr, a, WORD[c][1], cx, y + 46, kind[c], c == 0 ? 1 : 0, !first[c]);
		}
	}
	y += 84;
	say(cr, "The WORLD page's towns", PX, y, 9.5, true, 0, 0.85);
	y += 18;
	x = PX;
	for (int i = 0; i < DESK_CK_TOWNS; i++) {
		char nm[16], u[40];
		ck_town_name(l, i, nm, sizeof nm);
		snprintf(u, sizeof u, "%d %s", i + 1, nm);
		double cw = text(cr, u, -1000, -1000, 10.5, true, 1.0, 0, INK, 0.0) + 18;
		if (x + cw > PX + PW - 10 && x > PX) {
			x = PX;
			y += 28;
		}
		/* (choice() would look the town up to translate it: drawn as a choice is, by hand) */
		if (is_hot(a, HIT_CKTOWNROW, i)) {
			cairo_new_path(cr);
			cairo_set_source_rgba(cr, INK[0], INK[1], INK[2], 0.10);
			cairo_rectangle(cr, x, y, cw, 22);
			cairo_fill(cr);
		}
		rect(cr, x, y, cw, 22, 0.8, 0.55);
		text(cr, u, x + cw / 2, y + 4, 10.5, true, 1.0, 1, INK, 0.85);
		hit_add(a, x, y, cw, 22, HIT_CKTOWNROW, i);
		if (l->ck_town[i] != a->was.ck_town[i] || strcmp(l->ck_zone[i], a->was.ck_zone[i])) {
			cloud(cr, x - 5, y - 5, cw + 10, 32, 5);
		}
		x += cw + 8;
	}
	y += 36;
	{
		bool made = l->ck_case == DESK_CKC_BAKELITE && l->ck_display == DESK_CKD_RED && desk_ck_keys_made(l->ck_keys)
			&& l->ck_seconds && l->ck_colon;
		say(cr, "As it was made", PX, y, 9.5, true, 0, 0.85);
		choice(cr, a, "The clock", PX + 150, y - 4, HIT_CKHOME, 0, made);
	}
}

/* ---- the signature (2026-12-21) ----
 *
 * The sheet is signed with the name of whoever is at the desk -- the account's own name, or its login when it
 * has none (desk_lock_user, as the front door writes it) -- in pencil, in the hand face, as a signature is
 * written: leaning (not Chinese, Japanese or Korean, nor a script written right to left), its line not quite
 * straight, a stroke under it at the end, and written out from where the pen starts as the time goes. */

/* how long the name takes to write: as long as the squiggle took (0.8 s), a long name a little longer */
static double sign_duration(const char *name)
{
	size_t n = 0;
	for (const unsigned char *p = (const unsigned char *)name; *p; p++) {
		n += (*p & 0xc0) != 0x80;
	}
	return fmin(1.4, fmax(0.8, 0.45 + 0.06 * (double)n));
}

/* is a name written right to left: its first letter that has a way (Hebrew, Arabic and the scripts written
 * with them, or any other) */
static bool name_rtl(const char *name)
{
	for (size_t i = 0, n = strlen(name); i < n;) {
		uint32_t c = utf8_next(name, n, &i);
		if ((c >= 0x0590 && c <= 0x08FF) || (c >= 0xFB1D && c <= 0xFDFF) || (c >= 0xFE70 && c <= 0xFEFF)) {
			return true;
		}
		if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c >= 0x00C0) {
			return false;
		}
	}
	return false;
}

/* the name, its foot at y from x (x is where the pen starts: its right end for a name written right to left),
 * fitted into w, as far as the hand has got (u, 0..1) */
static void sign_name(cairo_t *cr, const char *name, double x, double y, double w, double u)
{
	if (!name || !name[0] || u <= 0.0) {
		return;
	}
	bool wide = false;
	for (size_t i = 0, n = strlen(name); i < n;) {
		uint32_t c = utf8_next(name, n, &i);
		wide |= (c >= 0x2E80 && c <= 0x9FFF) || (c >= 0xAC00 && c <= 0xD7AF) || (c >= 0xF900 && c <= 0xFAFF)
			|| (c >= 0xFF00 && c <= 0xFFEF);
	}
	bool rtl = name_rtl(name);
	PangoLayout *lay = pango_cairo_create_layout(cr);
	PangoFontDescription *fd = pango_font_description_new();
	pango_font_description_set_family(fd, desk_font_family_wide(DESK_FONT_HAND, name));
	double size = 30.0;
	pango_font_description_set_absolute_size(fd, size * PANGO_SCALE);
	pango_font_description_set_weight(fd, PANGO_WEIGHT_SEMIBOLD);
	pango_layout_set_font_description(lay, fd);
	pango_layout_set_text(lay, name, -1);
	int lw, lh;
	pango_layout_get_pixel_size(lay, &lw, &lh);
	/* a long name smaller (to 18), and what is still too long, narrower */
	if (lw > w && size * w / lw < 18.0) {
		size = 18.0;
	} else if (lw > w) {
		size = size * w / lw;
	}
	pango_font_description_set_absolute_size(fd, size * PANGO_SCALE);
	pango_layout_set_font_description(lay, fd);
	pango_font_description_free(fd);
	pango_layout_get_pixel_size(lay, &lw, &lh);
	double squeeze = lw > w ? w / lw : 1.0;
	double base = pango_layout_get_baseline(lay) / (double)PANGO_SCALE;
	uint32_t seed = words_seed(name, strlen(name));
	double ph1 = (seed & 1023) / 1023.0 * 6.283, ph2 = ((seed >> 10) & 1023) / 1023.0 * 6.283;

	cairo_save(cr);
	cairo_translate(cr, rtl ? x - lw * squeeze : x, y);
	cairo_rotate(cr, rtl ? 0.03 : -0.035);
	if (!wide && !rtl) {
		cairo_matrix_t lean;
		cairo_matrix_init(&lean, 1.0, 0.0, -0.24, 1.0, 0.0, 0.0);
		cairo_transform(cr, &lean);
	}
	cairo_scale(cr, squeeze, 1.0);
	/* the letters as a path, their line not quite straight: a hand does not keep to the ruler */
	cairo_new_path(cr);
	cairo_move_to(cr, 0.0, -base);
	pango_cairo_layout_path(cr, lay);
	cairo_path_t *path = cairo_copy_path(cr);
	for (int i = 0; i < path->num_data; i += path->data[i].header.length) {
		cairo_path_data_t *d = &path->data[i];
		for (int k = 1; k < d->header.length; k++) {
			double px = d[k].point.x;
			d[k].point.y += 1.3 * sin(px * 0.041 + ph1) + 0.5 * sin(px * 0.137 + ph2) + px * 0.012;
		}
	}
	cairo_new_path(cr);
	/* as far as the pen has got: most of the time for the letters, the rest for the stroke under them */
	double uw = fmin(1.0, u / 0.82), reach = uw * (lw + 4.0);
	cairo_save(cr);
	if (rtl) {
		cairo_rectangle(cr, lw + 2.0 - reach, -lh * 2.0, reach + 2.0, lh * 4.0);
	} else {
		cairo_rectangle(cr, -lh, -lh * 2.0, reach + lh, lh * 4.0);
	}
	cairo_clip(cr);
	cairo_append_path(cr, path);
	cairo_set_source_rgba(cr, g_ink[0], g_ink[1], g_ink[2], 0.95);
	cairo_fill(cr);
	cairo_restore(cr);
	cairo_path_destroy(path);
	/* and a stroke under it, from the end back, a little rising */
	if (u > 0.82) {
		double f = fmin(1.0, (u - 0.82) / 0.18);
		double x0 = rtl ? 0.0 : lw * 0.98, x1 = rtl ? lw * 1.02 : lw * 0.04;
		double y0 = 6.0 + lw * 0.012, y1 = 4.0;
		ink(cr, 1.7, 0.85);
		int steps = (int)(24 * f);
		for (int i = 0; i <= steps; i++) {
			double k = i / 24.0;
			double xx = x0 + (x1 - x0) * k, yy = y0 + (y1 - y0) * k + sin(k * 3.14159) * 4.0;
			if (i == 0) {
				cairo_move_to(cr, xx, yy);
			} else {
				cairo_line_to(cr, xx, yy);
			}
		}
		cairo_stroke(cr);
	}
	cairo_restore(cr);
	g_object_unref(lay);
}

static void draw_sheet(cairo_t *cr, struct app *a)
{
	a->nhits = 0;
	double W = VW - 12, H = VH - SHEET_M;
	cairo_save(cr);
	cairo_translate(cr, 6, SHEET_M * 0.5);
	rect(cr, 12, 12, W - 24, H - 24, 1.8, 0.92);
	rect(cr, 18, 18, W - 36, H - 36, 0.8, 0.8);
	say(cr, "ROOM LAYOUT", 36, 26, 24, true, 0, 1.0);
	/* its page's name on its tab (2026-12-14: they were boxes in a row here, one ringed); the others' tabs,
	 * standing up behind its edge, to take theirs out from under the pile and put it on top */
	{
		char u[96];
		upper(TR(PAGE_WORD[a->page]), u, sizeof u);
		text(cr, u, (g_tab_x0[a->page] + g_tab_x1[a->page]) * 0.5 - 6.0, -TAB_H + 5.5, 10.5, true, 1.0, 1, g_ink,
			0.95);
		for (int k = 0; k < N_PAGE; k++) {
			if (k != a->page) {
				double bx, by, bw, bh;
				tab_box(a, k, &bx, &by, &bw, &bh);
				hit_add(a, bx, by, bw, bh, HIT_PAGE, k);
			}
		}
	}
	char u1[96];
	upper(TR("What stands where"), u1, sizeof u1);
	text(cr, u1, 38, 60, 10.5, false, 1.6, 0, INK, 0.85);
	const double PX0 = 848, PW0 = W - 32 - PX0;
	const double PX = PX0, PW = PW0;
	if (a->page == 1) {
		draw_bookcase(cr, a, PX0, PW0);
		goto title;
	}
	if (a->page == 2) {
		draw_console(cr, a, PX0, PW0);
		goto title;
	}
	if (a->page == 3) {
		draw_clock(cr, a, PX0, PW0);
		goto title;
	}

	/* ---- A: the back of the desk, from in front ---- */
	const double L = 60, R = 780, base = 226;
	line(cr, L - 14, base, R + 14, base, 2.0, 0.92);
	st_bookcase(cr, L + 85, 84, R - L - 170, 58);
	/* each of the four where it is drawn now, on its way to where it goes (glide_step; 2026-12-22: the
	 * plate is the fourth along the back, and what stands moves over for it) -- and where each was, for the
	 * pencil's clouds round what has moved */
	double was_mid[4];
	row_middles(a->was.back, a->was.plate, was_mid);
	for (int k = 0; k < BACK_N; k++) {
		double cx = DESK_X(a->glide[k]);
		double w = BACK_W[k] / 32.0 * (R - L), h = THING_H[k];
		if (a->carry == k) {
			/* where it goes if it is put down here: empty, dashed */
			double tx = DESK_X(a->glide_to[k]);
			ink(cr, 1.0, 0.55);
			dashed(cr, 5, 4);
			cairo_rectangle(cr, tx - w / 2, base - h, w, h);
			cairo_stroke(cr);
			continue;
		}
		st_thing(cr, k, cx, base);
		hit_add(a, cx - w / 2, base - h, w, h, HIT_BACK, k);
		if (is_hot(a, HIT_BACK, k) && a->carry < 0) {
			cairo_set_source_rgba(cr, 1, 1, 1, 0.08);
			cairo_rectangle(cr, cx - w / 2, base - h, w, h);
			cairo_fill(cr);
		}
		if (fabs(a->glide_to[k] - was_mid[k]) > 0.01) {
			cloud(cr, cx - w / 2 - 8, base - h - 9, w + 16, h + 14, 8);
		}
	}
	if (a->carry >= 0 && a->carry < BACK_N) {
		/* and it in the hand, lifted off the line where the hand has it */
		cairo_save(cr);
		cairo_translate(cr, 0, -10);
		st_thing(cr, a->carry, a->carry_x, base);
		cairo_restore(cr);
	}
	say(cr, "The back", L + 260, base + 10, 10, false, 0, 0.9);

	/* ---- B: the desk top, from above ---- */
	const double T = 268, F = 712;
	line(cr, L - 14, T, R + 14, T, 2.0, 0.92);
	rect(cr, L, T, R - L, F - T, 1.8, 0.92);
	ink(cr, 1.4, 0.92);
	for (int k = 0; k < BACK_N; k++) {
		/* (what is in the hand, where it goes) */
		double cx = DESK_X(a->carry == k ? a->glide_to[k] : a->glide[k]);
		double w = BACK_W[k] / 32.0 * (R - L);
		if (a->carry != k) {
			cairo_rectangle(cr, cx - w / 2, T + 4 + (40 - BACK_DEEP[k]) * 0.5, w, BACK_DEEP[k]);
		}
	}
	cairo_stroke(cr);
	if (a->carry >= 0 && a->carry < BACK_N) {
		double w = BACK_W[a->carry] / 32.0 * (R - L);
		ink(cr, 1.0, 0.55);
		dashed(cr, 5, 4);
		cairo_rectangle(cr, DESK_X(a->glide_to[a->carry]) - w / 2, T + 4 + (40 - BACK_DEEP[a->carry]) * 0.5, w,
			BACK_DEEP[a->carry]);
		cairo_stroke(cr);
	}
	/* the ALL APPS plate, the fourth along the back (2026-12-19; 2026-12-22): at the back edge, where it goes
	 * among the three; in the hand, where the hand has it, and where it goes dashed */
	{
		bool held = a->carry == ROW_PLATE;
		double pb[4];
		plate_box(held ? a->carry_x : DESK_X(a->glide[ROW_PLATE]), T, pb);
		if (held) {
			/* (lifted off the desk in the hand, over its back edge: on nothing as it goes) */
			pb[1] -= 20;
			/* and where it goes, dashed, in the room the others leave it */
			double gb[4];
			plate_box(DESK_X(a->glide_to[ROW_PLATE]), T, gb);
			ink(cr, 0.9, 0.55);
			dashed(cr, 3, 3);
			cairo_rectangle(cr, gb[0], gb[1], gb[2], gb[3]);
			cairo_stroke(cr);
			cairo_set_dash(cr, NULL, 0, 0);
		}
		bool hot = is_hot(a, HIT_PLATE, 0) || held;
		if (hot) {
			cairo_set_source_rgba(cr, 1, 1, 1, 0.14);
			cairo_rectangle(cr, pb[0] - 3, pb[1] - 3, pb[2] + 6, pb[3] + 6);
			cairo_fill(cr);
		}
		ink(cr, 1.2, 0.95);
		cairo_new_path(cr);
		double r = 3.0;
		cairo_arc(cr, pb[0] + pb[2] - r, pb[1] + r, r, -M_PI / 2, 0);
		cairo_arc(cr, pb[0] + pb[2] - r, pb[1] + pb[3] - r, r, 0, M_PI / 2);
		cairo_arc(cr, pb[0] + r, pb[1] + pb[3] - r, r, M_PI / 2, M_PI);
		cairo_arc(cr, pb[0] + r, pb[1] + r, r, M_PI, 3 * M_PI / 2);
		cairo_close_path(cr);
		cairo_stroke(cr);
		/* its two screws, and its word */
		for (int i = 0; i < 2; i++) {
			cairo_new_path(cr);
			cairo_arc(cr, i ? pb[0] + pb[2] - 4.5 : pb[0] + 4.5, pb[1] + pb[3] * 0.5, 1.3, 0, 2 * M_PI);
			cairo_fill(cr);
		}
		char u[64];
		upper(TR("ALL APPS"), u, sizeof u);
		double fs = 6.5, tw = text(cr, u, -1000, -1000, fs, true, 0.3, 0, INK, 0.0);
		if (tw > pb[2] - 14) {
			fs *= (pb[2] - 14) / tw;
		}
		text(cr, u, pb[0] + pb[2] * 0.5, pb[1] + 2.6, fs, true, 0.3, 1, INK, 0.92);
		hit_add(a, pb[0] - 6, pb[1] - 6, pb[2] + 12, pb[3] + 12, HIT_PLATE, 0);
		if (!held && fabs(a->glide_to[ROW_PLATE] - was_mid[ROW_PLATE]) > 0.01) {
			cloud(cr, pb[0] - 9, pb[1] - 8, pb[2] + 18, pb[3] + 16, 5);
		}
	}
	if (a->now.desks > 1) {
		line(cr, L, T + 52, R, T + 52, 0.9, 0.8);
		line(cr, L, T + 56, R, T + 56, 0.9, 0.8);
	}
	/* the desks' tabs on the left edge */
	for (int i = 0; i < a->now.desks; i++) {
		rect(cr, L - 10, T + 200 + i * 22, 10, 16, 1.1, 0.92);
		char d[12];
		snprintf(d, sizeof d, "%d", i + 1);
		text(cr, d, L - 5, T + 201 + i * 22, 9, true, 0, 1, INK, 0.95);
	}
	/* the mat */
	if (a->now.mat > 0) {
		static const double SZ[4] = { 0.42, 0.60, 0.80, 0.96 };
		double s = a->now.mat == 9 ? 0.96 : SZ[a->now.matsz];
		double mw = (R - L) * s, mh = (F - T - 70) * s;
		double mx = L + (R - L - mw) / 2, my = T + 64 + (F - T - 70 - mh) / 2;
		ink(cr, 1.2, 0.85);
		dashed(cr, 14, 4);
		cairo_rectangle(cr, mx, my, mw, mh);
		cairo_stroke(cr);
		char u[96];
		upper(TR(MAT_WORDS[a->now.mat]), u, sizeof u);
		text(cr, u, mx + 8, my + mh - 18, 9.5, true, 1.2, 0, INK, 0.85);
		if (a->now.mat != a->was.mat || a->now.matsz != a->was.matsz) {
			cloud(cr, mx - 6, my - 6, mw + 12, mh + 12, 9);
		}
	} else if (a->was.mat > 0) {
		/* taken away: where it was, in pencil */
		cloud(cr, L + 40, T + 90, R - L - 80, F - T - 130, 9);
	}
	if (a->now.desks != a->was.desks) {
		cloud(cr, L - 18, T + 192, 26, a->now.desks * 22 + 10, 6);
	}
	/* the drawer, under its front: its ends and its front edge to be taken in the hand and pulled
	 * out or pushed in (2026-12-13) */
	{
		double hw = (R - L - 144) * 0.5 * a->now.drawer_len, dh = 45.0 * a->now.drawer_deep;
		double cx = (L + R) * 0.5, top = F - 1 - dh;
		ink(cr, 1.1, 0.8);
		dashed(cr, 5, 3);
		cairo_rectangle(cr, cx - hw, top, 2 * hw, dh);
		cairo_stroke(cr);
		cairo_set_dash(cr, NULL, 0, 0);
		/* the handles: a little square at either end and on its inner edge */
		const double hx[3] = { cx - hw, cx + hw, cx }, hy[3] = { top + dh * 0.5, top + dh * 0.5, top };
		for (int i = 0; i < 3; i++) {
			bool hot = is_hot(a, HIT_DRAWER, i) || a->drag_drawer == i;
			if (hot) {
				cairo_set_source_rgba(cr, 1, 1, 1, 0.25);
				cairo_rectangle(cr, hx[i] - 6, hy[i] - 6, 12, 12);
				cairo_fill(cr);
			}
			rect(cr, hx[i] - 5, hy[i] - 5, 10, 10, 1.3, 0.95);
			hit_add(a, hx[i] - 10, hy[i] - 10, 20, 20, HIT_DRAWER, i);
		}
		/* its measure, as the hand has it */
		char m[160], u[160];
		snprintf(m, sizeof m, "%s  %d%% × %d%%", TR("Drawer"), (int)lround(a->now.drawer_len * 100.0),
			(int)lround(a->now.drawer_deep * 100.0));
		upper(m, u, sizeof u);
		text(cr, u, cx, top - 18, 9, true, 1.0, 1, INK, 0.85);
		if (fabs(a->now.drawer_len - a->was.drawer_len) > 0.004 || fabs(a->now.drawer_deep - a->was.drawer_deep) > 0.004) {
			cloud(cr, cx - hw - 8, top - 22, 2 * hw + 16, dh + 26, 8);
		}
	}
	say(cr, "The desk top", L + 8, F + 14, 10, false, 0, 0.9);
	/* its measures: across under it, and in from the front at its right (the desk as drawn, 32 units
	 * across), and the drawer's width under that */
	dim_h(cr, L, R, F + 40, F, F, 1600);
	dim_v(cr, T, F, R + 34, R, R, (int)lround((F - T) / (R - L) * 1600.0 / 10.0) * 10);

	/* ---- C: the wall on the right, the game space ---- */
	say(cr, "The wall on the right", PX, 26, 12, true, 0, 1.0);
	line(cr, PX, 46, PX + PW, 46, 1.0, 0.9);
	double cx = PX + PW * 0.5;
	double by = 214;
	line(cr, PX, by + 22, PX + PW, by + 22, 1.6, 0.92);
	rect(cr, cx - 150, by - 26, 300, 48, 1.4, 0.92);
	for (int i = 1; i < 3; i++) {
		line(cr, cx - 150 + i * 100, by - 26, cx - 150 + i * 100, by + 22, 1.0, 0.92);
	}
	double tw = a->now.tv == 1 ? 120 : a->now.tv == 2 ? 150 : 170;
	double th = a->now.tv == 1 ? 108 : a->now.tv == 2 ? 104 : 104;
	st_tv(cr, a->now.tv, cx - tw / 2, by - 26 - th, tw, th);
	rect(cr, cx + 104, by - 34, 40, 8, 1.0, 0.92);
	circle(cr, cx, 74, 15, 1.2, 0.92);
	line(cr, cx, 74, cx + 6, 66, 1.2, 0.92);
	line(cr, cx, 74, cx, 63, 1.0, 0.92);
	if (a->now.tv != a->was.tv) {
		cloud(cr, cx - tw / 2 - 8, by - 34 - th, tw + 16, th + 14, 8);
	}
	/* the board back to ALL APPS where it hangs, and where else it could (dashed: choose one) */
	for (int i = 0; i < N_GSIGN; i++) {
		static const double AT[N_GSIGN][2] = { { -150, 92 }, { -152, 150 }, { 142, 150 } };
		double sx = cx + AT[i][0], sy = AT[i][1], sw = 50, sh = 20;
		bool here = a->now.gsign == i;
		if (here) {
			/* (its twine from a nail, an arrow board pointing back) */
			line(cr, sx, sy - 12, sx - 14, sy, 0.8, 0.8);
			line(cr, sx, sy - 12, sx + 14, sy, 0.8, 0.8);
			ink(cr, 1.2, 0.92);
			cairo_new_path(cr);
			cairo_move_to(cr, sx - sw / 2 - 8, sy + sh / 2);
			cairo_line_to(cr, sx - sw / 2, sy);
			cairo_line_to(cr, sx + sw / 2, sy);
			cairo_line_to(cr, sx + sw / 2, sy + sh);
			cairo_line_to(cr, sx - sw / 2, sy + sh);
			cairo_close_path(cr);
			cairo_stroke(cr);
			char u[64];
			upper(TR("ALL APPS"), u, sizeof u);
			double k = text(cr, u, -1000, -1000, 7.0, true, 0.3, 0, INK, 0.0);
			text(cr, u, sx - k / 2 + 2, sy + 5, 7.0, true, 0.3, 0, INK, 0.9);
		} else {
			ink(cr, 0.9, 0.45);
			dashed(cr, 3, 3);
			cairo_rectangle(cr, sx - sw / 2 - 8, sy, sw + 8, sh);
			cairo_stroke(cr);
			cairo_set_dash(cr, NULL, 0, 0);
		}
		hit_add(a, sx - sw / 2 - 10, sy - 14, sw + 12, sh + 16, HIT_GSIGN, i);
		if (is_hot(a, HIT_GSIGN, i) && !here) {
			cairo_set_source_rgba(cr, 1, 1, 1, 0.08);
			cairo_rectangle(cr, sx - sw / 2 - 10, sy - 14, sw + 12, sh + 16);
			cairo_fill(cr);
		}
		if (here && a->now.gsign != a->was.gsign) {
			cloud(cr, sx - sw / 2 - 14, sy - 18, sw + 22, sh + 24, 6);
		}
	}

	/* ---- the parts ---- */
	double y = 270;
	say(cr, "Parts", PX, y, 15, true, 0, 1.0);
	line(cr, PX, y + 24, PX + PW, y + 24, 1.2, 0.92);
	y += 34;
	say(cr, "The TV in the game space", PX, y, 9.5, true, 0, 0.85);
	y += 18;
	double x = PX;
	for (int i = 0; i < N_TV; i++) {
		x += choice(cr, a, TV_WORDS[i], x, y, HIT_TV, i, a->now.tv == i) + 8;
	}
	y += 36;
	say(cr, "Desk mat", PX, y, 9.5, true, 0, 0.85);
	y += 18;
	x = PX;
	for (int i = 0; i < N_MAT; i++) {
		char u[96];
		upper(TR(MAT_WORDS[i]), u, sizeof u);
		double cw = text(cr, u, -1000, -1000, 10.5, true, 1.0, 0, INK, 0.0) + 18;
		if (x + cw > PX + PW) {
			x = PX;
			y += 28;
		}
		x += choice(cr, a, MAT_WORDS[i], x, y, HIT_MAT, i, a->now.mat == i) + 8;
	}
	y += 36;
	say(cr, "Size of the desk mat", PX, y, 9.5, true, 0, 0.85);
	y += 18;
	x = PX;
	for (int i = 0; i < N_MATSZ; i++) {
		x += choice(cr, a, MATSZ_WORDS[i], x, y, HIT_MATSZ, i, a->now.matsz == i) + 8;
	}
	y += 36;
	say(cr, "Desks", PX, y, 9.5, true, 0, 0.85);
	/* (2026-12-19) and beside them the ALL APPS plate: pulled along the back on the desk top, or put back
	 * where it was made -- on the desks' row, so that the changes listed over the title block have the
	 * room they had */
	say(cr, "The ALL APPS plate", PX + 200, y, 9.5, true, 0, 0.85);
	y += 18;
	x = PX;
	static const char *const NUM[4] = { "1", "2", "3", "4" };
	for (int i = 0; i < 4; i++) {
		x += choice(cr, a, NUM[i], x, y, HIT_DESKS, i + 1, a->now.desks == i + 1) + 8;
	}
	choice(cr, a, "Where it was made", PX + 200, y, HIT_PLATE_HOME, 0, a->now.plate == 3);

	/* ---- what has been changed, and the title block ---- */
title:;
	double ty = H - 32 - 132;
	int nrev = 0;
	char rev[7][200];
	if (a->now.gsign != a->was.gsign && nrev < 6) {
		snprintf(rev[nrev++], sizeof rev[0], "%s: %s", TR("The board back to ALL APPS"),
			TR(GSIGN_WORDS[a->now.gsign]));
	}
	if (a->now.tv != a->was.tv) {
		snprintf(rev[nrev++], sizeof rev[0], "%s: %s", TR("The TV in the game space"), TR(TV_WORDS[a->now.tv]));
	}
	if (a->now.mat != a->was.mat) {
		snprintf(rev[nrev++], sizeof rev[0], "%s: %s", TR("Desk mat"), TR(MAT_WORDS[a->now.mat]));
	}
	if (a->now.matsz != a->was.matsz) {
		snprintf(rev[nrev++], sizeof rev[0], "%s: %s", TR("Size of the desk mat"), TR(MATSZ_WORDS[a->now.matsz]));
	}
	if (a->now.desks != a->was.desks) {
		snprintf(rev[nrev++], sizeof rev[0], "%s: %d", TR("Desks"), a->now.desks);
	}
	if ((memcmp(a->now.back, a->was.back, sizeof a->now.back) || a->now.plate != a->was.plate) && nrev < 6) {
		/* the three in their order, and the plate among them where it is not last (2026-12-22) */
		size_t k = (size_t)snprintf(rev[nrev], sizeof rev[0], "%s:", TR("The back"));
		for (int i = 0; i < 4 && k < sizeof rev[0]; i++) {
			if (i == a->now.plate && i < 3) {
				k += (size_t)snprintf(rev[nrev] + k, sizeof rev[0] - k, "%s%s", i ? " · " : " ", TR("ALL APPS"));
			}
			if (i < 3 && k < sizeof rev[0]) {
				k += (size_t)snprintf(rev[nrev] + k, sizeof rev[0] - k, "%s%s", i || a->now.plate == 0 ? " · " : " ",
					TR(BACK_WORDS[a->now.back[i]]));
			}
		}
		nrev++;
	}
	if ((memcmp(a->now.books, a->was.books, sizeof a->now.books) || a->now.row_fav != a->was.row_fav
			|| a->now.row_book != a->was.row_book) && nrev < 6) {
		snprintf(rev[nrev++], sizeof rev[0], "%s", TR("The binders, in another order"));
	}
	int recoloured = 0, which = -1;
	for (int i = 0; i <= N_SHELF; i++) {
		if (a->now.covers[i] != a->was.covers[i]) {
			recoloured++;
			which = i;
		}
	}
	if (recoloured == 1 && nrev < 6) {
		snprintf(rev[nrev++], sizeof rev[0], "%s: %s", TR(SHELF_WORDS[which]), TR(COVER_WORDS[a->now.covers[which]]));
	} else if (recoloured > 1 && nrev < 6) {
		snprintf(rev[nrev++], sizeof rev[0], TR("%d binders bound again"), recoloured);
	}
	if ((fabs(a->now.drawer_len - a->was.drawer_len) > 0.004 || fabs(a->now.drawer_deep - a->was.drawer_deep) > 0.004)
		&& nrev < 6) {
		snprintf(rev[nrev++], sizeof rev[0], "%s: %d%% × %d%%", TR("Drawer"), (int)lround(a->now.drawer_len * 100.0),
			(int)lround(a->now.drawer_deep * 100.0));
	}
	if (memcmp(a->now.things, a->was.things, sizeof a->now.things) && nrev < 6) {
		const char *w[N_PLACE];
		for (int i = 0; i < N_PLACE; i++) {
			w[i] = a->now.things[i] >= 0 ? TR(THING_WORDS[a->now.things[i]]) : "—";
		}
		snprintf(rev[nrev++], sizeof rev[0], "%s: %s · %s · %s | %s · %s · %s", TR("The lower shelf"), w[0], w[1],
			w[2], w[3], w[4], w[5]);
	}
	/* the Control Panel */
	if (a->now.cc_left != a->was.cc_left && nrev < 7) {
		snprintf(rev[nrev++], sizeof rev[0], "%s", TR(a->now.cc_left ? "The Control Panel's lid at the left"
			: "The Control Panel's lid at the right"));
	}
	if (memcmp(a->now.cc_place, a->was.cc_place, sizeof a->now.cc_place) && nrev < 7) {
		snprintf(rev[nrev++], sizeof rev[0], "%s: %s · %s", TR("The switches' places"),
			TR(CCPART_WORDS[a->now.cc_place[0]]), TR(CCPART_WORDS[a->now.cc_place[1]]));
	}
	if (memcmp(a->now.cc_lid, a->was.cc_lid, sizeof a->now.cc_lid) && nrev < 7) {
		snprintf(rev[nrev++], sizeof rev[0], "%s", TR("The buttons on the lid, changed"));
	}
	if (memcmp(a->now.cc_under, a->was.cc_under, sizeof a->now.cc_under) && nrev < 7) {
		snprintf(rev[nrev++], sizeof rev[0], "%s", TR("The buttons under the lid, changed"));
	}
	{
		bool written = false;
		for (int k = 0; k < DESK_CC_CUSTOMS + DESK_CC_CUSTOM_SWS; k++) {
			written |= own_changed(a, k);
		}
		if (written && nrev < 7) {
			snprintf(rev[nrev++], sizeof rev[0], "%s", TR("Your own parts' tags, written"));
		}
	}
	if (a->now.cc_size != a->was.cc_size && nrev < 7) {
		snprintf(rev[nrev++], sizeof rev[0], "%s: %s", TR("Size of the Control Panel"),
			TR(CCSIZE_WORDS[a->now.cc_size]));
	}
	{
		bool moved = a->now.cc_at_set != a->was.cc_at_set || cp_tp(&a->now) != cp_tp(&a->was);
		for (int k = 0; k < DESK_CCT_COUNT && !moved; k++) {
			moved = ((a->now.cc_at_set >> k) & 1) && (a->now.cc_at_u[k] != a->was.cc_at_u[k]
				|| a->now.cc_at_s[k] != a->was.cc_at_s[k]);
		}
		if (moved && nrev < 7) {
			snprintf(rev[nrev++], sizeof rev[0], "%s", TR(a->now.cc_at_set ? "The tower's parts, moved"
				: "The tower's parts, where they were made"));
		}
	}
	if (memcmp(a->now.cc_scale, a->was.cc_scale, sizeof a->now.cc_scale) && nrev < 7) {
		bool any = false;
		for (int k = 0; k < DESK_CCZ_COUNT; k++) {
			any |= a->now.cc_scale[k] != 0;
		}
		snprintf(rev[nrev++], sizeof rev[0], "%s", TR(any ? "The parts' sizes, changed"
			: "The parts as big as they were made"));
	}
	if (a->now.cc_left == a->was.cc_left) {
		bool moved = a->now.cc_pat_set != a->was.cc_pat_set;
		for (int k = 0; k < DESK_CCN_COUNT && !moved; k++) {
			moved = ((a->now.cc_pat_set >> k) & 1) && (a->now.cc_pat_u[k] != a->was.cc_pat_u[k]
				|| a->now.cc_pat_s[k] != a->was.cc_pat_s[k]);
		}
		if (moved && nrev < 7) {
			snprintf(rev[nrev++], sizeof rev[0], "%s", TR(a->now.cc_pat_set ? "The lid and the panel's parts, moved"
				: "The lid and the panel's parts, where they were made"));
		}
	}
	if ((a->now.cc_finish != a->was.cc_finish || a->now.cc_wood != a->was.cc_wood) && nrev < 7) {
		snprintf(rev[nrev++], sizeof rev[0], "%s: %s · %s", TR("The Control Panel"),
			TR(CCFIN_WORDS[a->now.cc_finish]), TR(CCWOOD_WORDS[a->now.cc_wood]));
	}
	/* (2026-12-16) the clock */
	{
		const struct layout *n = &a->now, *w = &a->was;
		if ((n->ck_case != w->ck_case || n->ck_display != w->ck_display) && nrev < 7) {
			snprintf(rev[nrev++], sizeof rev[0], "%s: %s · %s", TR("The clock"), TR(DESK_CKC_WORDS[n->ck_case]),
				TR(DESK_CKD_WORDS[n->ck_display]));
		}
		if (memcmp(n->ck_keys, w->ck_keys, sizeof n->ck_keys) && nrev < 7) {
			snprintf(rev[nrev++], sizeof rev[0], "%s: %s · %s · %s · %s", TR("The clock's keys"),
				TR(DESK_CKK_WORDS[n->ck_keys[0]]), TR(DESK_CKK_WORDS[n->ck_keys[1]]),
				TR(DESK_CKK_WORDS[n->ck_keys[2]]), TR(DESK_CKK_WORDS[n->ck_keys[3]]));
		}
		if ((n->ck_12h != w->ck_12h || n->ck_seconds != w->ck_seconds || n->ck_colon != w->ck_colon) && nrev < 7) {
			snprintf(rev[nrev++], sizeof rev[0], "%s: %s · %s · %s", TR("The clock's time"),
				TR(n->ck_12h ? "12-hour" : "24-hour"), TR(n->ck_seconds ? "Seconds shown" : "No seconds"),
				TR(n->ck_colon ? "The colon beats" : "The colon steady"));
		}
		if ((memcmp(n->ck_town, w->ck_town, sizeof n->ck_town) || memcmp(n->ck_zone, w->ck_zone, sizeof n->ck_zone))
			&& nrev < 7) {
			char t[DESK_CK_TOWNS][16];
			for (int i = 0; i < DESK_CK_TOWNS; i++) {
				ck_town_name(n, i, t[i], sizeof t[i]);
			}
			snprintf(rev[nrev++], sizeof rev[0], "%s: %s · %s · %s", TR("The WORLD page's towns"), t[0], t[1], t[2]);
		}
	}
	for (int i = 0; i < nrev; i++) {
		char u[200];
		upper(rev[i], u, sizeof u);
		/* a triangle with its number, and the change */
		double rx = PX + 8, ry = ty - 20 - (nrev - i) * 18;
		cairo_new_path(cr);
		cairo_set_source_rgba(cr, RED[0], RED[1], RED[2], 0.95);
		cairo_set_line_width(cr, 1.3);
		cairo_move_to(cr, rx, ry);
		cairo_line_to(cr, rx + 7, ry + 12);
		cairo_line_to(cr, rx - 7, ry + 12);
		cairo_close_path(cr);
		cairo_stroke(cr);
		char d[12];
		snprintf(d, sizeof d, "%d", i + 1);
		text(cr, d, rx, ry + 2, 7.5, true, 0, 1, RED, 1.0);
		text(cr, u, rx + 16, ry, 9, false, 0.8, 0, RED, 1.0);
	}
	rect(cr, PX, ty, PW, 132, 1.6, 0.92);
	line(cr, PX, ty + 48, PX + PW, ty + 48, 1.0, 0.92);
	line(cr, PX + 118, ty, PX + 118, ty + 48, 1.0, 0.92);
	/* (printed on the sheet: the title block's name, and what to sign; the rest filled in by hand) */
	text_printed(cr, "DEsk", PX + 59, ty + 8, 27, true, 1.0, 1, INK, 1.0);
	say(cr, "Room layout", PX + 130, ty + 9, 13, true, 0, 1.0);
	time_t t = time(NULL);
	struct tm tm;
	localtime_r(&t, &tm);
	char date[64];
	snprintf(date, sizeof date, "%04d · %02d · %02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
	text(cr, date, PX + 130, ty + 28, 9.5, false, 1.2, 0, INK, 0.9);
	{
		char ap[96];
		upper(TR("Approved: sign here to build"), ap, sizeof ap);
		text_printed(cr, ap, PX + 6, ty + 52, 7.5, false, 1.2, 0, g_ink, 0.8);
	}
	double sx = PX + 14, sy = ty + 112, sw = PW - 28;
	bool changed = nrev > 0;
	/* (not with the tower's parts on each other) */
	double cu[DESK_CCT_COUNT], cs[DESK_CCT_COUNT];
	cp_tower(&a->now, cu, cs);
	double czt[DESK_CCT_COUNT], czn[DESK_CCN_COUNT];
	cp_zt(&a->now, czt);
	cp_zn(&a->now, czn);
	bool tower_ok = cp_tower_fits(&a->now, cu, cs, czt);
	double nu5[DESK_CCN_COUNT], ns5[DESK_CCN_COUNT];
	cp_panel(&a->now, nu5, ns5);
	bool panel_ok = desk_ccn_fits(nu5, ns5, czn, a->now.cc_left) && cp_lid_ok(&a->now);
	if (!tower_ok || !panel_ok) {
		changed = false;
		char u[200];
		upper(TR(!tower_ok ? "Some parts of the tower are on each other: move them apart to sign."
			: "Some parts of the panel will not go where they are: move them to sign."), u, sizeof u);
		text(cr, u, PX + 6, ty - 18, 8.5, true, 0.6, 0, RED, 1.0);
	}
	ink(cr, 0.8, changed ? 0.85 : 0.35);
	dashed(cr, 2, 3);
	cairo_move_to(cr, sx, sy);
	cairo_line_to(cr, sx + sw, sy);
	cairo_stroke(cr);
	text_printed(cr, "×", sx, sy - 18, 13, false, 0, 0, INK, changed ? 0.9 : 0.35);
	if (changed && !a->sign_at) {
		hit_add(a, PX, ty + 48, PW, 84, HIT_SIGN, 0);
		if (is_hot(a, HIT_SIGN, 0)) {
			cairo_set_source_rgba(cr, 1, 1, 1, 0.06);
			cairo_rectangle(cr, PX + 1, ty + 49, PW - 2, 82);
			cairo_fill(cr);
		}
	}
	/* the signature going on, in pencil -- the name of whoever is at the desk (sign_name) -- and the stamp */
	if (a->sign_at > 0) {
		double u = fmin(1.0, (now_s() - a->sign_at) / (a->sign_dur > 0 ? a->sign_dur : 0.8));
		bool rtl = name_rtl(a->signer);
		/* (in as much room as the squiggle had: the stamp comes down to the right of it) */
		sign_name(cr, a->signer, rtl ? sx + 20 + sw * 0.6 : sx + 20, sy - 7, sw * 0.6, u);
		if (u >= 1.0) {
			cairo_save(cr);
			cairo_translate(cr, PX + PW * 0.78, ty + 82);
			cairo_rotate(cr, -0.18);
			cairo_new_path(cr);
			cairo_set_source_rgba(cr, 0.92, 0.25, 0.22, 0.85);
			cairo_set_line_width(cr, 2.2);
			rrect_path(cr, -50, -18, 100, 36, 5);
			cairo_stroke(cr);
			char bu[64];
			upper(TR("Built"), bu, sizeof bu);
			text_printed(cr, bu, 0, -13, 20, true, 3, 1, (double[3]){ 0.92, 0.25, 0.22 }, 0.85);
			cairo_restore(cr);
		}
	}
	cairo_restore(cr);
}

/* ---- the window ---- */

static int shm_file(size_t size)
{
	int fd = memfd_create("desk-blueprint", MFD_CLOEXEC);
	if (fd < 0) {
		return -1;
	}
	if (ftruncate(fd, (off_t)size) != 0) {
		close(fd);
		return -1;
	}
	return fd;
}

static void draw(struct app *a);
static void buffer_release(void *data, struct wl_buffer *wl)
{
	(void)wl;
	struct buffer *b = data;
	b->busy = false;
	/* (a drawing that waited for a free buffer: now) */
	if (b->app && b->app->dirty && !b->app->frame) {
		draw(b->app);
	}
}

static const struct wl_buffer_listener buffer_listener = { .release = buffer_release };

static void buffer_free(struct buffer *b)
{
	if (b->wl) {
		wl_buffer_destroy(b->wl);
	}
	if (b->surface) {
		cairo_surface_destroy(b->surface);
	}
	if (b->data) {
		munmap(b->data, b->size);
	}
	memset(b, 0, sizeof *b);
}

static bool buffer_make(struct app *a, struct buffer *b, int w, int h)
{
	buffer_free(b);
	int stride = w * 4;
	size_t size = (size_t)stride * h;
	int fd = shm_file(size);
	if (fd < 0) {
		return false;
	}
	void *data = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	if (data == MAP_FAILED) {
		close(fd);
		return false;
	}
	struct wl_shm_pool *pool = wl_shm_create_pool(a->shm, fd, (int32_t)size);
	b->wl = wl_shm_pool_create_buffer(pool, 0, w, h, stride, WL_SHM_FORMAT_ARGB8888);
	wl_shm_pool_destroy(pool);
	close(fd);
	wl_buffer_add_listener(b->wl, &buffer_listener, b);
	b->app = a;
	b->data = data;
	b->size = size;
	b->w = w;
	b->h = h;
	b->surface = cairo_image_surface_create_for_data(data, CAIRO_FORMAT_ARGB32, w, h, stride);
	return true;
}

static void frame_done(void *data, struct wl_callback *cb, uint32_t time);
static const struct wl_callback_listener frame_listener = { .done = frame_done };

/* where the sheet is in the window: scaled to fit, centred, PAD round it */
static void sheet_xf(const struct app *a, double *s, double *ox, double *oy)
{
	*s = fmin(a->w / (VW + 2.0 * PAD), a->h / (VH + 2.0 * PAD));
	*ox = (a->w - VW * *s) * 0.5;
	*oy = (a->h - VH * *s) * 0.5;
}

/* (the set put down, and taken up: see put_draw, take_draw) */
#define PUT_STEP 0.20   /* one sheet put down after another */
#define PUT_FALL 0.20   /* each, from a little way up till it is down */
#define PUT_BOUNCE 0.08 /* and the last, its little bounce on the air under it */
#define PUT_Z 1.5       /* how far up each comes from */
#define PUT_END (2.0 * PUT_STEP + PUT_FALL + PUT_BOUNCE)
#define TAKE_TAP 0.08   /* squared up: tapped on the desk twice, each this long */
#define TAKE_SQ 0.78    /* (how far into line: squared up by hand, never quite -- 2026-12-15) */
/* (2026-12-15) then rolled up toward the hand, in two
 * goes of the hands, and taken up as the last of it goes round (see roll_draw) */
#define ROLL_GO1 0.30     /* the first go: its far edge turned over, and rolled some half of the way */
#define ROLL_GO2 0.30     /* the second, the rest of the way */
#define ROLL_HALF 0.52    /* (of its length, rolled in the first) */
#define ROLL_OVER 0.07    /* (the second begun before the first is done: the hands do not stop between) */
#define ROLL_TAKE_AT 0.42 /* taken up from this far into the rolling: most of it round by then */
#define ROLL_TAKE 0.34    /* lifted, and gone, in this long */
#define ROLL_END (2.0 * TAKE_TAP + ROLL_TAKE_AT + ROLL_TAKE)
#define ROLL_R0 7.0       /* the roll, its far edge just turned over (the sheet's units) */
#define ROLL_R1 31.0      /* and all of the set round it: loose, as by hand */
#define ROLL_Z 70.0       /* how high it is taken */
#define ROLL_N 30         /* strips round the half of it the eye sees, and a little over */

static bool moving(const struct app *a)
{
	double t = now_s();
	return t - a->opened_at < PUT_END + 0.05 || !a->down || (a->sign_at > 0 && !a->close_at) || a->close_at > 0
		|| (!a->tray_drag && a->tray != a->tray_to) || a->move >= 0 || gliding(a);
}

/* the parts drawer on its way: where it has got to */
#define TRAY_S_MOVE 0.30
static void tray_step(struct app *a)
{
	if (a->tray_drag) {
		return;
	}
	double u = (now_s() - a->tray_at) / TRAY_S_MOVE;
	a->tray = u >= 1.0 ? a->tray_to : a->tray_from + (a->tray_to - a->tray_from) * fmax(0.0, u);
}

static void tray_go(struct app *a, bool out)
{
	tray_step(a);
	double to = out ? 1.0 : 0.0;
	if (fabs(to - a->tray) > 0.01) {
		desk_sound_play(out ? DESK_SND_DRAWER_RUN_OUT_QUICK : DESK_SND_DRAWER_RUN_IN_QUICK, 0.6, 0.30, 0.0);
	}
	a->tray_from = a->tray;
	a->tray_to = to;
	a->tray_at = now_s();
}

/* ---- the pages as sheets, in a pile (2026-12-13) ----
 *
 * Each page is a sheet of its own, and the set lies in a pile on the desk: each has slid a little across
 * and turned a little about the middle of its top edge, as sheets do, and those under the top one show at
 * its edges, their tabs standing up behind its top edge. A page chosen (its tab pressed) is its sheet
 * pulled out from under the pile -- out to the right, from under the one on top -- lifted, carried back
 * over the pile, bending as paper does in the air, and let fall: it lands, lifts a hair on the air under
 * it, and lies where it comes to rest, never quite where it lay before. (Till 2026-12-14 the set was a roll
 * under a bar along the top, which held their top edges in line.) */
#define MOVE_T 0.90       /* a sheet pulled out and put on top */
#define MOVE_OUT 0.34     /* of which, pulled out from under */

static unsigned sheet_seed(int page)
{
	return 77u + 131u * (unsigned)page;
}

/* as a sheet lies: slid across by dx (and down by dy, on its way), turned by th about the middle of its top
 * edge */
static void lie_xfy(cairo_t *cr, double dx, double dy, double th)
{
	double px = VW * 0.5, py = SHEET_M * 0.5;
	cairo_translate(cr, px + dx, py + dy);
	cairo_rotate(cr, th);
	cairo_translate(cr, -px, -py);
}

/* as sheet k lies now */
static void lie_of(cairo_t *cr, const struct app *a, int k)
{
	lie_xfy(cr, a->lie_dx[k], a->lie_dy[k], a->lie_th[k]);
}

/* A sheet's shadow on what is under it, as it lies, lifted by z (0 down, 1 at its highest): further off,
 * wider and fainter the higher it is. Laid from two pictures of the sheet's outline made once, small and
 * blurred -- the near shadow of a sheet lying on another, and the wide one of a sheet in the air -- the
 * one going over into the other as it rises (filling the outline over and over every frame was most of
 * a frame). */
#define SHADE_M 40.0   /* room round the outline in them (sheet units) */

/* a box blur along a line of n, step apart, r either side (what is past the ends nothing) */
static void box_line(unsigned char *p, size_t step, int n, int r, unsigned char *tmp)
{
	for (int i = 0; i < n; i++) {
		tmp[i] = p[(size_t)i * step];
	}
	int sum = 0, win = 2 * r + 1;
	for (int i = 0; i <= r && i < n; i++) {
		sum += tmp[i];
	}
	for (int i = 0; i < n; i++) {
		p[(size_t)i * step] = (unsigned char)(sum / win);
		int out = i - r, in = i + r + 1;
		if (out >= 0) {
			sum -= tmp[out];
		}
		if (in < n) {
			sum += tmp[in];
		}
	}
}

/* three times over, across and down: near enough a Gaussian */
static void blur_a8(cairo_surface_t *im, int r)
{
	cairo_surface_flush(im);
	unsigned char *d = cairo_image_surface_get_data(im);
	int w = cairo_image_surface_get_width(im), h = cairo_image_surface_get_height(im);
	size_t st = (size_t)cairo_image_surface_get_stride(im);
	unsigned char *tmp = d && r > 0 ? malloc((size_t)(w > h ? w : h)) : NULL;
	if (!tmp) {
		return;
	}
	for (int pass = 0; pass < 3; pass++) {
		for (int y = 0; y < h; y++) {
			box_line(d + (size_t)y * st, 1, w, r, tmp);
		}
		for (int x = 0; x < w; x++) {
			box_line(d + x, st, h, r, tmp);
		}
	}
	free(tmp);
	cairo_surface_mark_dirty(im);
}

/* the outline of page's sheet at q of the sheet's scale, blurred r of its pixels */
static cairo_surface_t *shade_make(int page, double q, int r)
{
	int w = (int)ceil((VW + 2.0 * SHADE_M) * q), h = (int)ceil((VH + 2.0 * SHADE_M) * q);
	cairo_surface_t *im = cairo_image_surface_create(CAIRO_FORMAT_A8, w, h);
	cairo_t *c = cairo_create(im);
	cairo_scale(c, q, q);
	cairo_translate(c, SHADE_M, SHADE_M);
	sheet_path(c, VH - SHEET_M, sheet_seed(page), true, page);
	cairo_set_source_rgba(c, 0, 0, 0, 1);
	cairo_fill(c);
	cairo_destroy(c);
	blur_a8(im, r);
	return im;
}

static const double SHADE_Q[2] = { 0.5, 0.25 };   /* near, wide: of the sheet's scale */

static void shade_ready(struct app *a, int page, double s)
{
	if (a->shade_s != s) {
		for (int i = 0; i < N_PAGE; i++) {
			for (int k = 0; k < 2; k++) {
				if (a->shade[i][k]) {
					cairo_surface_destroy(a->shade[i][k]);
					a->shade[i][k] = NULL;
				}
			}
		}
		a->shade_s = s;
	}
	if (!a->shade[page][0]) {
		a->shade[page][0] = shade_make(page, s * SHADE_Q[0], 1);
		a->shade[page][1] = shade_make(page, s * SHADE_Q[1], 3);
	}
}

/* (cr placed as the sheet lies) */
static void sheet_shadow(cairo_t *cr, struct app *a, int page, double z, double fade)
{
	shade_ready(a, page, a->pic_s);
	double wide = fmin(1.0, z / 0.45);
	wide = wide * wide * (3.0 - 2.0 * wide);
	for (int k = 0; k < 2; k++) {
		double alpha = (k ? 0.30 * wide * (1.0 - 0.45 * fmin(1.0, z)) : 0.34 * (1.0 - wide)) * fade;
		if (alpha < 0.004) {
			continue;
		}
		double q = a->pic_s * SHADE_Q[k], g = 1.0 + 0.010 * z;
		cairo_save(cr);
		cairo_translate(cr, -(0.5 + 15.0 * z), 1.0 + 24.0 * z);
		cairo_translate(cr, VW * 0.5, VH * 0.5);
		cairo_scale(cr, g, g);
		cairo_translate(cr, -VW * 0.5 - SHADE_M, -VH * 0.5 - SHADE_M);
		cairo_scale(cr, 1.0 / q, 1.0 / q);
		cairo_set_source_rgba(cr, 0, 0, 0.02, alpha);
		cairo_pattern_t *mk = cairo_pattern_create_for_surface(a->shade[page][k]);
		cairo_pattern_set_filter(mk, CAIRO_FILTER_BILINEAR);
		cairo_mask(cr, mk);
		cairo_pattern_destroy(mk);
		cairo_restore(cr);
	}
}

/* A page as a picture of its sheet, at scale s: its paper (its own handled edges), what is drawn on it,
 * and its folded corner. Drawn with the hand's state as it is, and no hits taken. */
static void draw_sheet(cairo_t *cr, struct app *a);
static cairo_surface_t *sheet_picture(struct app *a, int page, double s, bool drawn)
{
	int pw = (int)ceil(VW * s) + 2, ph = (int)ceil((VH + PIC_TOP) * s) + 2;
	cairo_surface_t *pic = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, pw, ph);
	cairo_t *pc = cairo_create(pic);
	cairo_scale(pc, s, s);
	cairo_translate(pc, 0.0, PIC_TOP);   /* (its tab over the top) */
	cairo_save(pc);
	sheet_path(pc, VH - SHEET_M, sheet_seed(page), true, page);
	cairo_clip(pc);
	paper_face(pc, VH - SHEET_M, 1.0, page);
	if (drawn) {
		int was = a->page, nh = a->nhits;
		bool nohit = a->no_hits;
		a->page = page;
		a->no_hits = true;
		draw_sheet(pc, a);
		a->page = was;
		a->nhits = nh;
		a->no_hits = nohit;
		paper_lit(pc, page);
	}
	cairo_restore(pc);
	if (drawn) {
		paper_fold(pc, page);   /* (the top one's own is laid over what is drawn on it, live) */
	}
	cairo_destroy(pc);
	return pic;
}

static void still_drop(struct app *a);
static void pic_drop(struct app *a, int page)
{
	if (a->pic[page]) {
		cairo_surface_destroy(a->pic[page]);
		a->pic[page] = NULL;
		still_drop(a);
	}
}

/* a picture laid as its sheet lies */
static void pic_lay(cairo_t *cr, cairo_surface_t *pic, double s, double dx, double dy, double th)
{
	cairo_save(cr);
	lie_xfy(cr, dx, dy, th);
	cairo_translate(cr, 0.0, -PIC_TOP);
	cairo_scale(cr, 1.0 / s, 1.0 / s);
	cairo_set_source_surface(cr, pic, 0, 0);
	cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
	cairo_paint(cr);
	cairo_restore(cr);
}

/* (the pictures of the sheets lying still made again: those that were made from them too) */
static void still_drop(struct app *a)
{
	for (int i = 0; i < STILL_N; i++) {
		if (a->still[i]) {
			cairo_surface_destroy(a->still[i]);
			a->still[i] = NULL;
		}
	}
}

/* The sheets pages[0..n-1] (from the bottom up) lying still as they lie, their shadows on what is under
 * them, and the shadow of page shadow_of (-1 none) as it lies, made once into a picture the buffer's
 * size placed as the sheet is (s, ox, oy) -- made again when any of that changes -- and laid on cr
 * (NULL: only made). */
static void still_lay(cairo_t *cr, struct app *a, int which, const int *pages, int n, int shadow_of, double s,
	double ox, double oy)
{
	double key[STILL_KEY] = { s, ox, oy, a->w, a->h, n, shadow_of,
		shadow_of >= 0 ? a->lie_dx[shadow_of] : 0.0, shadow_of >= 0 ? a->lie_dy[shadow_of] : 0.0,
		shadow_of >= 0 ? a->lie_th[shadow_of] : 0.0 };
	for (int i = 0; i < n && i < N_PAGE - 1; i++) {
		key[10 + i * 4] = pages[i];
		key[11 + i * 4] = a->lie_dx[pages[i]];
		key[12 + i * 4] = a->lie_dy[pages[i]];
		key[13 + i * 4] = a->lie_th[pages[i]];
	}
	bool same = a->still[which] != NULL;
	for (int i = 0; same && i < STILL_KEY; i++) {
		same = a->still_key[which][i] == key[i];
	}
	if (!same) {
		if (a->still[which]) {
			cairo_surface_destroy(a->still[which]);
		}
		cairo_surface_t *im = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, a->w, a->h);
		cairo_t *c = cairo_create(im);
		cairo_translate(c, ox, oy);
		cairo_scale(c, s, s);
		for (int i = 0; i < n; i++) {
			int pg = pages[i];
			if (!a->pic[pg]) {
				a->pic[pg] = sheet_picture(a, pg, s, true);
			}
			cairo_save(c);
			lie_of(c, a, pg);
			sheet_shadow(c, a, pg, 0.0, 1.0);
			cairo_restore(c);
			pic_lay(c, a->pic[pg], s, a->lie_dx[pg], a->lie_dy[pg], a->lie_th[pg]);
		}
		if (shadow_of >= 0) {
			cairo_save(c);
			lie_of(c, a, shadow_of);
			sheet_shadow(c, a, shadow_of, 0.0, 1.0);
			cairo_restore(c);
		}
		cairo_destroy(c);
		a->still[which] = im;
		memcpy(a->still_key[which], key, sizeof key);
	}
	if (cr && (n > 0 || shadow_of >= 0)) {
		cairo_save(cr);
		cairo_identity_matrix(cr);
		cairo_set_source_surface(cr, a->still[which], 0, 0);
		cairo_paint(cr);
		cairo_restore(cr);
	}
}

/* those under page in the pile (from the bottom), and those over it */
static void pile_split(const struct app *a, int page, int under[N_PAGE - 1], int *nu, int over[N_PAGE - 1], int *no)
{
	*nu = *no = 0;
	bool past = false;
	for (int k = 0; k < N_PAGE; k++) {
		if (a->pile[k] == page) {
			past = true;
		} else if (!past && *nu < N_PAGE - 1) {
			under[(*nu)++] = a->pile[k];
		} else if (past && *no < N_PAGE - 1) {
			over[(*no)++] = a->pile[k];
		}
	}
}

/* A picture laid bent: across it the paper rises and falls -- h(x), the middle of the sheet z over the
 * pile and the curve bend on top of that, as the air under it bends it -- seen from above: each strip
 * of it a little nearer the eye the higher it is (bigger about the middle of the view), narrower where
 * it slopes, and lit as its slope faces the lamp (up and to the left) or away from it. */
#define BEND_N 32
static void pic_bent(cairo_t *cr, struct app *a, cairo_surface_t *pic, double s, double dx, double dy, double th,
	double z, double bend)
{
	double hx[BEND_N + 1], sx[BEND_N + 1];
	for (int i = 0; i <= BEND_N; i++) {
		double u = (double)i / BEND_N;
		/* lifted, the leading edge (the left) lower than the trailing: carried by it, in the air */
		hx[i] = z * 46.0 + bend * 30.0 * (4.0 * u * (1.0 - u) - 0.4) + bend * 14.0 * (u - 0.5);
	}
	/* across, as narrower where it slopes, from its middle out */
	double w = VW / BEND_N;
	sx[BEND_N / 2] = VW * 0.5;
	for (int i = BEND_N / 2; i < BEND_N; i++) {
		double sl = (hx[i + 1] - hx[i]) / w;
		sx[i + 1] = sx[i] + w / sqrt(1.0 + sl * sl);
	}
	for (int i = BEND_N / 2; i > 0; i--) {
		double sl = (hx[i] - hx[i - 1]) / w;
		sx[i - 1] = sx[i] - w / sqrt(1.0 + sl * sl);
	}
	const double D = 1400.0, cx = VW * 0.5, cy = VH * 0.5;   /* the eye, that far over the pile */
	/* (bent, it is laid strip by strip into a picture of its own as it is seen before it is turned as it
	 * lies -- each strip a plain scaling of its part of the page, which is cheap -- and that turned and
	 * laid once: strips cut out turned were most of a frame) */
	double kmax = 1.0;
	for (int i = 0; i <= BEND_N; i++) {
		kmax = fmax(kmax, 1.0 + hx[i] / D);
	}
	double bx0 = cx + (sx[0] - cx) * (1.0 + hx[0] / D) - 2.0;
	double bx1 = cx + (sx[BEND_N] - cx) * (1.0 + hx[BEND_N] / D) + 2.0;
	double by0 = cy - (cy + PIC_TOP) * kmax - 2.0;
	int tw = (int)ceil((bx1 - bx0) * s) + 1, th_ = (int)ceil(((VH + PIC_TOP) * kmax + 4.0) * s) + 1;
	if (!a->bent || cairo_image_surface_get_width(a->bent) < tw || cairo_image_surface_get_height(a->bent) < th_) {
		if (a->bent) {
			cairo_surface_destroy(a->bent);
		}
		a->bent = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, tw + 16, th_ + 16);
	}
	cairo_t *c = cairo_create(a->bent);
	cairo_set_operator(c, CAIRO_OPERATOR_CLEAR);
	cairo_paint(c);
	cairo_set_operator(c, CAIRO_OPERATOR_OVER);
	cairo_rectangle(c, 0, 0, tw, th_);
	cairo_clip(c);
	cairo_scale(c, s, s);
	cairo_translate(c, -bx0, -by0);
	for (int i = 0; i < BEND_N; i++) {
		double h0 = hx[i], h1 = hx[i + 1], hm = (h0 + h1) * 0.5;
		double k0 = 1.0 + h0 / D, k1 = 1.0 + h1 / D, km = 1.0 + hm / D;
		double x0 = cx + (sx[i] - cx) * k0, x1 = cx + (sx[i + 1] - cx) * k1;
		double u0 = i * w, u1 = (i + 1) * w;
		cairo_save(c);
		cairo_new_path(c);
		cairo_rectangle(c, x0 - 0.35, by0, x1 - x0 + 0.7, (VH + PIC_TOP) * kmax + 4.0);
		cairo_clip(c);
		cairo_save(c);
		/* the strip: u0..u1 of the picture to x0..x1, and taller about the middle as it is nearer */
		cairo_translate(c, x0, cy - cy * km);
		cairo_scale(c, (x1 - x0) / (u1 - u0), km);
		cairo_translate(c, -u0, 0);
		cairo_scale(c, 1.0 / s, 1.0 / s);
		cairo_set_source_surface(c, pic, 0, -PIC_TOP * s);
		cairo_pattern_set_filter(cairo_get_source(c), CAIRO_FILTER_BILINEAR);
		cairo_paint(c);
		cairo_restore(c);
		/* its light: facing the lamp, more of it; away, less (on the paper of the strip only) */
		double sl = (h1 - h0) / w;
		double lit = -sl * 1.6;
		if (fabs(lit) > 0.004) {
			cairo_set_operator(c, CAIRO_OPERATOR_ATOP);
			cairo_set_source_rgba(c, lit > 0 ? 1.0 : 0.0, lit > 0 ? 0.97 : 0.0, lit > 0 ? 0.92 : 0.05,
				fmin(0.42, fabs(lit)));
			cairo_paint(c);
		}
		cairo_restore(c);
	}
	cairo_destroy(c);
	cairo_surface_mark_dirty(a->bent);
	cairo_save(cr);
	lie_xfy(cr, dx, dy, th);
	cairo_translate(cr, bx0, by0);
	cairo_scale(cr, 1.0 / s, 1.0 / s);
	cairo_rectangle(cr, 0, 0, tw, th_);
	cairo_clip(cr);
	cairo_set_source_surface(cr, a->bent, 0, 0);
	cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_BILINEAR);
	cairo_paint(cr);
	cairo_restore(cr);
}

/* How far a sheet put down lies from where it might (2026-12-14: they had lain within 4.5 across and a third of a
 * degree of each other, their top edges and tabs all but in one line): across, up or down, turned. */
#define LIE_DX 12.0
#define LIE_DY 6.0
#define LIE_TH 0.016

/* the pile's next number, -0.5 .. 0.5 */
static double lie_rand(struct app *a)
{
	a->lie_seed = a->lie_seed * 1103515245u + 12345u;
	return (double)((a->lie_seed >> 8) & 1023u) / 1023.0 - 0.5;
}

/* How well page k's tab can be read with sheet j lying over it: how far the foot of its name is clear of j's
 * top edge (it may go a little under: its name's foot is above its own edge), and its name clear of j's own
 * tab across -- less than 0, not */
static double tab_clear(const struct app *a, int k, int j)
{
	double py = SHEET_M * 0.5;
	double nx0 = g_tab_x0[k] + TAB_SLANT + TAB_PAD - 4.0, nx1 = g_tab_x1[k] - TAB_SLANT - TAB_PAD + 4.0;
	double lo = 1e9, hi = -1e9, foot = -1e9;
	for (int i = 0; i < 4; i++) {
		double qx, qy;
		lie_into(a, k, j, i & 1 ? nx1 : nx0, i & 2 ? py - 3.0 : py - TAB_H + 3.0, &qx, &qy);
		lo = fmin(lo, qx);
		hi = fmax(hi, qx);
		if (i & 2) {
			foot = fmax(foot, qy);
		}
	}
	double over = py - foot;
	double across = fmax(g_tab_x0[j] - TAB_FOOT - hi, lo - (g_tab_x1[j] + TAB_FOOT));
	return fmin(over, across);
}

/* Where page comes to lie, put down over the sheets under[0..n-1] (from the pile's next numbers): a little
 * across, up or down, turned -- never twice the same, nor lying much as one under it does -- so that their
 * tabs can still be read over it, it and its shadow in the window. Tried so many times; none doing, the one
 * that came nearest. */
static void lie_new(struct app *a, int page, const int *under, int n)
{
	a->lie_seed += (unsigned)(now_s() * 1000.0);
	double best = -1e9, bdx = 0.0, bdy = 0.0, bth = 0.0;
	for (int tries = 0; tries < 80; tries++) {
		double th = lie_rand(a) * 2.0 * LIE_TH, dx = lie_rand(a) * 2.0 * LIE_DX, dy = lie_rand(a) * 2.0 * LIE_DY;
		/* (its corners as it is turned, and its shadow past them, in the window's room round the sheet) */
		if (fabs(dx) + (VH - SHEET_M) * fabs(th) > PAD - 8.0 || fabs(dy) + VW * 0.5 * fabs(th) > PAD - 13.0) {
			continue;
		}
		a->lie_dx[page] = dx;
		a->lie_dy[page] = dy;
		a->lie_th[page] = th;
		double score = 1e9;
		for (int i = 0; i < n; i++) {
			int k = under[i];
			if (k == page) {
				continue;
			}
			score = fmin(score, tab_clear(a, k, page));
			/* (lying unlike it: turned from it, always a little, and off it, together enough to be seen) */
			double dth = fabs(th - a->lie_th[k]);
			double apart = dth / 0.007 + fabs(dx - a->lie_dx[k]) / 9.0 + fabs(dy - a->lie_dy[k]) / 5.0;
			score = fmin(score, fmin((apart - 1.0) * 3.0, (dth - 0.003) * 1000.0));
		}
		if (score >= 0.0) {
			return;
		}
		if (score > best) {
			best = score;
			bdx = dx;
			bdy = dy;
			bth = th;
		}
	}
	a->lie_dx[page] = bdx;
	a->lie_dy[page] = bdy;
	a->lie_th[page] = bth;
}

/* (the pile as it lies, said: DESK_BLUEPRINT_LIES, for trying it) */
static void lies_say(const struct app *a, const char *when)
{
	if (getenv("DESK_BLUEPRINT_LIES")) {
		fprintf(stderr, "desk-blueprint: %s: pile %d %d %d %d;", when, a->pile[0], a->pile[1], a->pile[2],
			a->pile[3]);
		for (int k = 0; k < N_PAGE; k++) {
			fprintf(stderr, " %d: %+.1f %+.1f %+.4f", k, a->lie_dx[k], a->lie_dy[k], a->lie_th[k]);
		}
		fprintf(stderr, "\n");
	}
}

/* the page chosen pulled out from under the pile, to be put on top */
static void pile_move(struct app *a, int page)
{
	double s, ox, oy;
	sheet_xf(a, &s, &ox, &oy);
	int top = a->pile[PILE_TOP];
	/* the one on top, as it is now, and the one coming out, as it will be */
	pic_drop(a, top);
	a->pic[top] = sheet_picture(a, top, s, true);
	pic_drop(a, page);
	a->pic[page] = sheet_picture(a, page, s, true);
	a->pic_s = s;
	/* (and the sheets lying still while it goes: made now, before its clock starts, not in its first
	 * frame) */
	if (a->w > 0 && a->h > 0) {
		int under[N_PAGE - 1], over_[N_PAGE - 1], nu, no;
		pile_split(a, page, under, &nu, over_, &no);
		still_lay(NULL, a, 0, under, nu, -1, s, ox, oy);
		still_lay(NULL, a, 1, over_, no, -1, s, ox, oy);
	}
	a->move = page;
	a->move_at = now_s();
	a->move_dx0 = a->lie_dx[page];
	a->move_dy0 = a->lie_dy[page];
	a->move_th0 = a->lie_th[page];
	lie_new(a, page, a->pile, N_PAGE);
	lies_say(a, "moved");
	/* (the parts list goes back under the drawing's edge: it is the Control Panel's page's) */
	if (a->tray > 0.0 || a->tray_to > 0.0) {
		a->tray = a->tray_to = a->tray_from = 0.0;
	}
	desk_sound_play(DESK_SND_SHEET_TAKE, 0.4, 0.5, 1.0);
}

/* it is down: on top of the pile, the page drawn from now on */
static void pile_land(struct app *a)
{
	int m = a->move, k = 0;
	for (int i = 0; i < N_PAGE; i++) {
		if (a->pile[i] != m) {
			a->pile[k++] = a->pile[i];
		}
	}
	a->pile[PILE_TOP] = m;
	a->page = m;
	a->move = -1;
}

static double ease_out(double x)
{
	x = fmax(0.0, fmin(1.0, x));
	return 1.0 - (1.0 - x) * (1.0 - x) * (1.0 - x);
}

static double ease_inout(double x)
{
	x = fmax(0.0, fmin(1.0, x));
	return x * x * (3.0 - 2.0 * x);
}

/* the pile, at t: those under, the one on top as it is drawn now (live, with its hits), one on its way */
static void pile_rescale(struct app *a, double s)
{
	if (a->pic_s != s) {
		for (int i = 0; i < N_PAGE; i++) {
			pic_drop(a, i);
		}
		still_drop(a);
		if (a->blank) {
			cairo_surface_destroy(a->blank);
			a->blank = NULL;
		}
		if (a->take_stack) {
			cairo_surface_destroy(a->take_stack);
			a->take_stack = NULL;
		}
		if (a->roll_back) {
			cairo_surface_destroy(a->roll_back);
			a->roll_back = NULL;
		}
		a->pic_s = s;
	}
}

static void pile_draw(cairo_t *cr, struct app *a, double s, double ox, double oy, double t)
{
	pile_rescale(a, s);
	double u = a->move >= 0 ? (t - a->move_at) / MOVE_T : 2.0;
	bool landed = false;
	if (a->move >= 0 && u >= 1.0) {
		pile_land(a);
		landed = true;
		u = 2.0;
	}
	int m = a->move, top = a->pile[PILE_TOP];
	/* where the one on its way is, and how high, and how bent */
	double mdx = 0.0, mdy = 0.0, mth = 0.0, mz = 0.0, mbend = 0.0;
	bool over = false;
	if (m >= 0) {
		/* out from under the pile, down and to the right */
		const double out = 0.40 * VW, down = 0.30 * VH, turn = 0.050;
		if (u < MOVE_OUT) {
			/* pulled out, lifting a little at the corner it is pulled by */
			double e = ease_inout(u / MOVE_OUT);
			mdx = a->move_dx0 + (out - a->move_dx0) * e;
			mdy = a->move_dy0 + (down - a->move_dy0) * e;
			mth = a->move_th0 + (turn - a->move_th0) * e;
			mz = 0.12 * e;
			mbend = -0.30 * e;
		} else {
			/* up, over, and down: carried back over the pile, the leading edge down in the air, let
			 * go, landing with a lift on the air under it */
			double b = (u - MOVE_OUT) / (1.0 - MOVE_OUT);
			double e = ease_out(b * 1.15);
			mdx = out + (a->lie_dx[m] - out) * e;
			mdy = down + (a->lie_dy[m] - down) * e;
			mth = turn + (a->lie_th[m] - turn) * ease_out(b * 1.05);
			double up = b < 0.62 ? sin(M_PI * b / 0.62) : 0.0;
			double bounce = b >= 0.62 ? 0.16 * sin(M_PI * fmin(1.0, (b - 0.62) / 0.24)) * (1.0 - fmin(1.0, (b - 0.62) / 0.38)) : 0.0;
			mz = 0.10 * (1.0 - fmin(1.0, b * 3.0)) + up * 1.0 + bounce;
			mbend = (b < 0.62 ? 0.9 * sin(M_PI * b / 0.62) : -0.35 * bounce / 0.16) * (1.0 - b * 0.4);
			over = true;
		}
	}
	if (m >= 0) {
		/* those lying still under it, it with its shadow, and those still over it while it comes out
		 * from under them (over all of them once it is carried back over) */
		int under[N_PAGE - 1], over_[N_PAGE - 1], nu, no;
		pile_split(a, m, under, &nu, over_, &no);
		still_lay(cr, a, 0, under, nu, -1, s, ox, oy);
		if (over) {
			still_lay(cr, a, 1, over_, no, -1, s, ox, oy);
		}
		if (!a->pic[m]) {
			a->pic[m] = sheet_picture(a, m, s, true);
		}
		cairo_save(cr);
		lie_xfy(cr, mdx, mdy, mth);
		sheet_shadow(cr, a, m, mz, 1.0);
		cairo_restore(cr);
		pic_bent(cr, a, a->pic[m], s, mdx, mdy, mth, mz, mbend);
		if (!over) {
			still_lay(cr, a, 1, over_, no, -1, s, ox, oy);
		}
	} else {
		/* those under the top one, and its shadow on them; the top one, live: its paper, the drawing
		 * on it with its hits, its folded corner */
		if (landed) {
			pic_drop(a, top);   /* (drawn live from now on; its picture is made again when it goes under) */
		}
		still_lay(cr, a, 2, a->pile, N_PAGE - 1, top, s, ox, oy);
		if (a->hot >= 0 && a->hot_kind == HIT_PAGE && a->hot_value != top) {
			/* (the hand on another page's tab: lit a little) */
			cairo_save(cr);
			lie_of(cr, a, a->hot_value);
			tab_path(cr, a->hot_value);
			cairo_set_source_rgba(cr, g_ink[0], g_ink[1], g_ink[2], 0.12);
			cairo_fill(cr);
			cairo_restore(cr);
		}
		if (!a->blank || a->blank_page != top) {
			if (a->blank) {
				cairo_surface_destroy(a->blank);
			}
			a->blank = sheet_picture(a, top, s, false);
			a->blank_page = top;
		}
		cairo_save(cr);
		lie_of(cr, a, top);
		cairo_save(cr);
		cairo_translate(cr, 0.0, -PIC_TOP);
		cairo_scale(cr, 1.0 / s, 1.0 / s);
		cairo_set_source_surface(cr, a->blank, 0, 0);
		cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_BILINEAR);
		cairo_paint(cr);
		cairo_restore(cr);
		cairo_save(cr);
		sheet_path(cr, VH - SHEET_M, sheet_seed(top), true, top);
		cairo_clip(cr);
		draw_sheet(cr, a);
		paper_lit(cr, top);
		cairo_restore(cr);
		paper_fold(cr, top);
		cairo_restore(cr);
	}
}

/* ---- the set put down, and taken up (2026-12-14; asked) ----
 *
 * Opened, the set is put down on the desk a sheet at a time, the bottom one first: each comes down from a
 * little way up and in from the near side, faster as it comes, its shadow drawing in under it, bounces a
 * little on the air under it and lies still as it lies. Closed (Esc, or signed), the set is squared up --
 * tapped on the desk twice, its sheets coming nearly into line -- and (2026-12-15) rolled up toward the
 * hand and taken up (roll_draw: till then it was taken up flat, its shadow spreading and fading). */

/* a picture laid as its sheet lies, dy further down, lifted by z -- flat: nearer the eye, larger about the
 * middle (as pic_bent has it) -- as much of it as alpha */
static void pic_lifted(cairo_t *cr, cairo_surface_t *pic, double s, double dx, double dy, double th, double z,
	double alpha)
{
	const double D = 1400.0, cx = VW * 0.5, cy = VH * 0.5;
	double k = 1.0 + z * 46.0 / D;
	cairo_save(cr);
	lie_xfy(cr, dx, dy, th);
	cairo_translate(cr, cx, cy);
	cairo_scale(cr, k, k);
	cairo_translate(cr, -cx, -cy - PIC_TOP);
	cairo_scale(cr, 1.0 / s, 1.0 / s);
	cairo_set_source_surface(cr, pic, 0, 0);
	cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_BILINEAR);
	cairo_paint_with_alpha(cr, alpha);
	cairo_restore(cr);
}

/* what it is put down from, made before its clock starts (not in its first frames): the three sheets as
 * pictures, their shadows; and what the pile is drawn from once they are all down -- those under the top one,
 * the top one's paper */
/* Which picture of the sheets lying still is the one of the first k of them down, as the set is put down:
 * 0 and 1 for one and two, the last for three; 2 is the one under the top one with its shadow (still_lay). */
static int put_still(int k)
{
	return k <= 2 ? k - 1 : STILL_N - 1;
}

static void put_ready(struct app *a)
{
	if (a->w <= 0 || a->h <= 0) {
		return;
	}
	double s, ox, oy;
	sheet_xf(a, &s, &ox, &oy);
	pile_rescale(a, s);
	for (int i = 0; i < N_PAGE; i++) {
		int p = a->pile[i];
		if (!a->pic[p]) {
			a->pic[p] = sheet_picture(a, p, s, true);
		}
		shade_ready(a, p, s);
	}
	/* (those down as the next comes down -- the bottom one, the two, the three -- and those under the top one
	 * with its shadow, as the pile lies once all are down: put_still) */
	int top = a->pile[PILE_TOP];
	for (int k = 1; k < N_PAGE; k++) {
		still_lay(NULL, a, put_still(k), a->pile, k, -1, s, ox, oy);
	}
	still_lay(NULL, a, 2, a->pile, N_PAGE - 1, top, s, ox, oy);
	if (!a->blank || a->blank_page != top) {
		if (a->blank) {
			cairo_surface_destroy(a->blank);
		}
		a->blank = sheet_picture(a, top, s, false);
		a->blank_page = top;
	}
	/* (and each heard as it comes down) */
	for (int i = 0; i < N_PAGE; i++) {
		desk_sound_play_in(DESK_SND_SHEET_DOWN, 0.0, 0.32 + 0.08 * i, 0.0, i * PUT_STEP + PUT_FALL);
	}
}

/* the set being put down, t into it: those down already laid at once from their picture, the one coming down
 * (the last, its little bounce too) as it comes (one at a time: each in the air is a sheet's picture turned and
 * scaled, most of a frame) */
static void put_draw(cairo_t *cr, struct app *a, double s, double ox, double oy, double t)
{
	/* (where each comes from: in from the near side, a little over to one side and turned) */
	static const double from_dx[N_PAGE] = { -16.0, 12.0, -7.0, 9.0 },
		from_th[N_PAGE] = { 0.030, -0.024, 0.016, -0.020 };
	const double from_dy = 22.0;
	int down = 0;
	while (down < N_PAGE - 1 && t >= down * PUT_STEP + PUT_FALL) {
		down++;
	}
	if (down > 0) {
		still_lay(cr, a, put_still(down), a->pile, down, -1, s, ox, oy);
	}
	for (int i = down; i < N_PAGE; i++) {
		double u = t - i * PUT_STEP;
		int p = a->pile[i];
		if (u <= 0.0 || !a->pic[p]) {
			break;
		}
		/* falling, faster as it comes, coming in to where it lies, turning to it; down, a little bounce */
		double f = fmin(1.0, u / PUT_FALL), z;
		if (u < PUT_FALL) {
			z = PUT_Z * (1.0 - f * f);
		} else {
			z = 0.09 * sin(M_PI * fmin(1.0, (u - PUT_FALL) / PUT_BOUNCE));
		}
		double e = ease_out(f);
		double dx = a->lie_dx[p] + (1.0 - e) * from_dx[i], dy = a->lie_dy[p] + (1.0 - e) * from_dy;
		double th = a->lie_th[p] + (1.0 - e) * from_th[i], alpha = fmin(1.0, u / 0.05);
		cairo_save(cr);
		lie_xfy(cr, dx, dy, th);
		sheet_shadow(cr, a, p, z, alpha);
		cairo_restore(cr);
		pic_lifted(cr, a->pic[p], s, dx, dy, th, z, alpha);
	}
}

/* ---- rolled up toward the hand, and taken (2026-12-15) ----
 *
 * Closed, the set is squared up as before -- tapped on the desk twice, its sheets coming nearly into line
 * (squared by hand, never quite) -- and then rolled up toward the hand, as a drawing is put away: its far
 * edge lifted and turned over toward the near side, the tabs going over first, and rolled down the desk in
 * two goes of the hands that do not quite stop between, the roll fatter as more of the set goes round it.
 * What is seen of it is the outermost turn, the bottom sheet's back (its print turned in): the paper's own
 * whiter blue, the drawing showing through it faint and backwards, its folds the other way about -- going
 * round as it comes, its top twice as fast as the roll, as a roll rolls. The lamp beyond it lights its far
 * side and top and leaves its near side in its own shade, and it throws its shadow toward the hand. It goes
 * a little askew as it is rolled, as a roll rolled by hand does, and where the sheets' ends are not quite in
 * line they show at its ends. Before the last of it has gone round it is taken up -- lifted toward the eye,
 * turning a little more as one hand has it before the other, its shadow left on the desk wider and
 * fainter -- and gone. */

/* how much of the set's length is rolled, u into the rolling: two goes of the hands, the second begun as
 * the first ends */
static double roll_done(double u)
{
	return ease_inout(u / ROLL_GO1) * ROLL_HALF
		+ ease_inout((u - (ROLL_GO1 - ROLL_OVER)) / ROLL_GO2) * (1.0 - ROLL_HALF);
}

/* how far round the roll is, len of the set's length round it: the set's thickness laid on round and round
 * (thicker than it is: a roll rolled by hand is loose) */
static double roll_radius(double len)
{
	const double k = (ROLL_R1 * ROLL_R1 - ROLL_R0 * ROLL_R0) / (VH - SHEET_M);
	return sqrt(ROLL_R0 * ROLL_R0 + k * fmax(0.0, len));
}

/* The backs of the set as they go round the roll, made before it is rolled. The outermost turn is the
 * bottom sheet's, its print turned in: so its back -- the paper's own whiter blue, the drawing showing
 * through it faint (backwards, as the roll turns it), its folds the other way about (a ridge in front a
 * valley here), its edges a hair darker -- placed and scaled as the sheets' pictures are. */
static void roll_ready(struct app *a, double s)
{
	if (a->roll_back) {
		cairo_surface_destroy(a->roll_back);
		a->roll_back = NULL;
	}
	int p = a->pile[0];
	if (!a->pic[p]) {
		return;
	}
	/* (at half the sheets' scale: on the roll it is seen squeezed round it, and soft; made at theirs, with
	 * its fibres, it was a third of the time closing takes before it starts) */
	const double bs = s * 0.5;
	int pw = cairo_image_surface_get_width(a->pic[p]), ph = cairo_image_surface_get_height(a->pic[p]);
	cairo_surface_t *im = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, (int)ceil(VW * bs) + 2,
		(int)ceil((VH + PIC_TOP) * bs) + 2);
	cairo_t *c = cairo_create(im);
	cairo_scale(c, bs, bs);
	cairo_translate(c, 0.0, PIC_TOP);
	const double h = VH - SHEET_M, y0 = SHEET_M * 0.5, fw = VW - 12.0;
	cairo_save(c);
	sheet_path(c, h, sheet_seed(p), true, p);
	cairo_clip(c);
	cairo_pattern_t *g = cairo_pattern_create_linear(0.0, y0, VW * 0.4, y0 + h);
	cairo_pattern_add_color_stop_rgb(g, 0.0, 0.87, 0.89, 0.91);
	cairo_pattern_add_color_stop_rgb(g, 1.0, 0.81, 0.85, 0.89);
	cairo_set_source(c, g);
	cairo_paint(c);
	cairo_pattern_destroy(g);
	/* (the paper's own: the blue come through it here and there in soft blotches, as a print's back has
	 * it, and its fibres -- 12/15: plain, the roll had looked a tube's) */
	uint32_t sd = 0x9e3779b9u * (unsigned)(p + 1);
	for (int i = 0; i < 46; i++) {
		sd = sd * 1103515245u + 12345u;
		double bx = (sd >> 8) % 1360;
		sd = sd * 1103515245u + 12345u;
		double by = y0 + (sd >> 8) % (unsigned)h;
		sd = sd * 1103515245u + 12345u;
		double br = 30.0 + (sd >> 8) % 110, ba = 0.05 + ((sd >> 4) % 100) / 1000.0;
		cairo_pattern_t *bl = cairo_pattern_create_radial(bx, by, 0.0, bx, by, br);
		cairo_pattern_add_color_stop_rgba(bl, 0.0, 0.16, 0.30, 0.56, ba);
		cairo_pattern_add_color_stop_rgba(bl, 1.0, 0.16, 0.30, 0.56, 0.0);
		cairo_set_source(c, bl);
		cairo_rectangle(c, bx - br, by - br, 2.0 * br, 2.0 * br);
		cairo_fill(c);
		cairo_pattern_destroy(bl);
	}
	cairo_set_line_width(c, 1.0);
	for (int pass = 0; pass < 2; pass++) {
		cairo_new_path(c);
		for (int i = 0; i < 1600; i++) {
			sd = sd * 1103515245u + 12345u;
			double fx = (sd >> 8) % 13600 / 10.0;
			sd = sd * 1103515245u + 12345u;
			double fy = y0 + (sd >> 8) % (unsigned)(h * 10.0) / 10.0;
			sd = sd * 1103515245u + 12345u;
			double fa = ((sd >> 8) % 628) / 100.0, fl = 1.2 + ((sd >> 4) % 30) / 10.0;
			cairo_move_to(c, fx, fy);
			cairo_line_to(c, fx + fl * cos(fa), fy + fl * sin(fa));
		}
		if (pass) {
			cairo_set_source_rgba(c, 0.20, 0.28, 0.42, 0.10);
		} else {
			cairo_set_source_rgba(c, 1.0, 1.0, 1.0, 0.22);
		}
		cairo_stroke(c);
	}
	/* (the print showing through: its blue faint, the lines it left white a little whiter -- and soft, the
	 * light come through the paper: made a quarter the size and laid back up, 12/15, as the drawing's
	 * border lines showing sharp at the roll's ends had looked a pipe's grooves) */
	int qw = pw / 4 + 1, qh = ph / 4 + 1;
	cairo_surface_t *soft = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, qw, qh);
	cairo_t *sc = cairo_create(soft);
	cairo_scale(sc, (double)qw / pw, (double)qh / ph);
	cairo_set_source_surface(sc, a->pic[p], 0, 0);
	cairo_pattern_set_filter(cairo_get_source(sc), CAIRO_FILTER_GOOD);
	cairo_paint(sc);
	cairo_destroy(sc);
	cairo_save(c);
	cairo_translate(c, 0.0, -PIC_TOP);
	cairo_scale(c, (double)pw / qw / s, (double)ph / qh / s);
	cairo_set_source_surface(c, soft, 0, 0);
	cairo_pattern_set_filter(cairo_get_source(c), CAIRO_FILTER_BILINEAR);
	cairo_paint_with_alpha(c, 0.32);
	cairo_restore(c);
	cairo_surface_destroy(soft);
	/* its folds, where paper.py folded it: a valley a hair darker, its other side catching the light */
	int wr = wear_of(p);
	for (int k = 0; k < 4; k++) {
		bool across = k == 3;
		double fx = 6.0 + (across ? 0.0 : FOLD_DOWN[wr][k]) * fw, fy = y0 + FOLD_ACROSS[wr] * h;
		for (int side = 0; side < 2; side++) {
			cairo_new_path(c);
			if (side) {
				cairo_set_source_rgba(c, 1.0, 1.0, 1.0, 0.16);
			} else {
				cairo_set_source_rgba(c, 0.10, 0.16, 0.30, 0.16);
			}
			cairo_set_line_width(c, side ? 1.2 : 0.9);
			for (int n = 0; n <= 60; n++) {
				double t = n / 60.0;
				double w = 0.8 * edge_noise(47u + 44u * (unsigned)k + 7u * (unsigned)wr, t * 14.0);
				double x = across ? 6.0 + t * fw : fx + w + (side ? 1.2 : 0.0);
				double y = across ? fy + w + (side ? 1.2 : 0.0) : y0 + t * h;
				if (n) {
					cairo_line_to(c, x, y);
				} else {
					cairo_move_to(c, x, y);
				}
			}
			cairo_stroke(c);
		}
	}
	cairo_restore(c);
	/* its edges: the paper's thickness, seen where one turn's end stands proud of the next */
	sheet_path(c, h, sheet_seed(p), true, p);
	cairo_set_source_rgba(c, 0.26, 0.34, 0.50, 0.36);
	cairo_set_line_width(c, 1.2);
	cairo_stroke(c);
	cairo_destroy(c);
	a->roll_back = im;
	a->roll_back_s = bs;
}

/* The roll, where it touches the desk at yr (the top one's measure, as the set lies squared up), r round,
 * lifted z: drawn strip by strip round the half of it that faces the eye -- each strip a little further
 * from the middle of the view the higher it is (as pic_bent has it), the length of it as near the eye as
 * its middle is (its ends cut square: drawn each a little longer the higher it is, they had looked rounded
 * off, a rod's) -- into a picture of its own as it is seen, and laid on cr (placed as the set lies, askew as
 * the roll is) with alpha. In it: the turns inside the outermost, each a hair less round than the one over
 * it and standing out of the ends a little more (roll_ring: grown of how far they will, as far as it has
 * been rolled), a little in the shade, the end of each a fine line; over them the outermost turn, the bottom
 * sheet's back (roll_back) as far round as it has gone; and over all the lamp's light, beyond the roll: its
 * far side and top lit, its near side in its own shade. Laid in pieces along its length, each as fat as the
 * roll is there: fatter and thinner along it (roll_wave), as a roll rolled by hand is. */
static void roll_band(cairo_t *cr, struct app *a, double s, double yr, double r, double z, double alpha,
	double xa, double xb, double grown)
{
	if (r < 0.3 || alpha <= 0.0) {
		return;
	}
	const double D = 1400.0, cx = VW * 0.5, cy = VH * 0.5;   /* the eye, that far over the desk */
	int top = a->pile[PILE_TOP], p0 = a->pile[0];
	/* (the bottom sheet as it lies against the top one: across, down, turned) */
	double ddx = a->sq_dx[p0] - a->sq_dx[top], ddy = a->sq_dy[p0] - a->sq_dy[top];
	double dth = a->sq_th[p0] - a->sq_th[top];
	/* round its face from a little under its far side to a little under its near side: each strip's edges
	 * as they are seen, and whether the eye sees the strip (it faces the eye) */
	double be[ROLL_N + 1], ye[ROLL_N + 1], ke[ROLL_N + 1];
	bool vis[ROLL_N];
	const double kx = 1.0 + (z + r) / D;
	const double b0 = M_PI * 0.5 - 0.4, b1 = M_PI * 1.5 + 0.4;
	for (int j = 0; j <= ROLL_N; j++) {
		double b = b0 + (b1 - b0) * j / ROLL_N;
		double yw = yr - r * sin(b), zw = z + r * (1.0 - cos(b));
		be[j] = b;
		ke[j] = 1.0 + zw / D;
		ye[j] = cy + (yw - cy) * ke[j];
	}
	int j0 = -1, j1 = -1;
	for (int j = 0; j < ROLL_N; j++) {
		double b = (be[j] + be[j + 1]) * 0.5;
		double yw = yr - r * sin(b), zw = z + r * (1.0 - cos(b));
		vis[j] = -sin(b) * (cy - yw) - cos(b) * (D - zw) > 0.0 && ye[j + 1] > ye[j];
		if (vis[j]) {
			if (j0 < 0) {
				j0 = j;
			}
			j1 = j;
		}
	}
	if (j0 < 0) {
		return;
	}
	/* (the turns' ends, from the outermost in: [end][turn + 1], [.][0] the outermost's) */
	double ends[2][4];
	ends[0][0] = xa;
	ends[1][0] = xb;
	for (int k = 0; k < 3; k++) {
		ends[0][k + 1] = xa - a->roll_ring[0][k] * grown;
		ends[1][k + 1] = xb + a->roll_ring[1][k] * grown;
	}
	double bx0 = cx + (ends[0][3] - cx) * kx - 3.0, bx1 = cx + (ends[1][3] - cx) * kx + 3.0;
	double by0 = 1e9, by1 = -1e9;
	for (int j = j0; j <= j1 + 1; j++) {
		by0 = fmin(by0, ye[j]);
		by1 = fmax(by1, ye[j]);
	}
	by0 -= 3.0;
	by1 += 3.0;
	int tw = (int)ceil((bx1 - bx0) * s) + 1, th_ = (int)ceil((by1 - by0) * s) + 1;
	if (tw < 2 || th_ < 2 || tw > 16384 || th_ > 4096) {
		return;
	}
	if (!a->roll_band || cairo_image_surface_get_width(a->roll_band) < tw
		|| cairo_image_surface_get_height(a->roll_band) < th_) {
		if (a->roll_band) {
			cairo_surface_destroy(a->roll_band);
		}
		a->roll_band = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, tw + 16, th_ + 32);
	}
	cairo_t *c = cairo_create(a->roll_band);
	cairo_set_operator(c, CAIRO_OPERATOR_CLEAR);
	cairo_paint(c);
	cairo_set_operator(c, CAIRO_OPERATOR_OVER);
	cairo_rectangle(c, 0, 0, tw, th_);
	cairo_clip(c);
	cairo_scale(c, s, s);
	cairo_translate(c, -bx0, -by0);
	/* the turns, from the innermost to be seen out: each its outline as seen, filled, its ends a line */
	for (int k = 3; k >= 0; k--) {
		double rk = fmax(0.5 * r, r - 0.6 * k), yk[ROLL_N + 1];
		for (int j = j0; j <= j1 + 1; j++) {
			double yw = yr - rk * sin(be[j]), zw = z + r - rk * cos(be[j]);
			yk[j] = cy + (yw - cy) * (1.0 + zw / D);
		}
		double ka = cx + (ends[0][k] - cx) * kx, kb = cx + (ends[1][k] - cx) * kx;
		if (k > 0 && ka >= cx + (ends[0][k - 1] - cx) * kx - 0.05 && kb <= cx + (ends[1][k - 1] - cx) * kx + 0.05) {
			continue;   /* (not out past the one over it at either end) */
		}
		cairo_new_path(c);
		for (int j = j0; j <= j1 + 1; j++) {
			cairo_line_to(c, ka, yk[j]);
		}
		for (int j = j1 + 1; j >= j0; j--) {
			cairo_line_to(c, kb, yk[j]);
		}
		cairo_close_path(c);
		double d = 0.035 * k;
		cairo_set_source_rgb(c, 0.71 - d, 0.76 - d, 0.84 - d * 0.8);
		cairo_fill(c);
		cairo_set_source_rgba(c, 0.20, 0.27, 0.40, 0.30);
		cairo_set_line_width(c, 0.7);
		cairo_move_to(c, ka, yk[j0]);
		cairo_line_to(c, ka, yk[j1 + 1]);
		cairo_move_to(c, kb, yk[j0]);
		cairo_line_to(c, kb, yk[j1 + 1]);
		cairo_stroke(c);
	}
	if (a->roll_back) {
		for (int j = j0; j <= j1; j++) {
			if (!vis[j]) {
				continue;
			}
			/* (the paper there: back along it from where it leaves the desk, as far round as the strip,
			 * in the bottom sheet's own measure) */
			double p0y = yr - r * be[j] - ddy, p1y = yr - r * be[j + 1] - ddy;
			double off = -ddx + dth * ((p0y + p1y) * 0.5 - SHEET_M * 0.5);
			double m = (ye[j + 1] - ye[j]) / (p1y - p0y);
			cairo_save(c);
			cairo_rectangle(c, bx0, ye[j] - 0.3, bx1 - bx0, ye[j + 1] - ye[j] + 0.6);
			cairo_clip(c);
			cairo_translate(c, cx, ye[j]);
			cairo_scale(c, kx, m);
			cairo_translate(c, -cx - off, -p0y - PIC_TOP);
			cairo_scale(c, 1.0 / a->roll_back_s, 1.0 / a->roll_back_s);
			cairo_set_source_surface(c, a->roll_back, 0, 0);
			cairo_pattern_set_filter(cairo_get_source(c), CAIRO_FILTER_BILINEAR);
			cairo_paint(c);
			cairo_restore(c);
		}
	}
	/* the lamp's light round it (its normal on the way to the lamp, up beyond its far side): soft, as on
	 * paper -- no shine, the shade side not deep (the room's light in it, and the desk's), a little darker
	 * where it turns away from the eye (12/15: lit hard and shining, it had looked a metal rod's) */
	double span = fmax(1e-6, ye[j1 + 1] - ye[j0]);
	cairo_pattern_t *dk = cairo_pattern_create_linear(0.0, ye[j0], 0.0, ye[j1 + 1]);
	cairo_pattern_t *lt = cairo_pattern_create_linear(0.0, ye[j0], 0.0, ye[j1 + 1]);
	for (int j = j0; j <= j1 + 1; j++) {
		double nl = 0.55 * sin(be[j]) - 0.835 * cos(be[j]);
		double lit = (0.66 + 0.34 * fmax(0.0, nl)) * (0.86 + 0.14 * fabs(cos(be[j])));
		double o = fmin(1.0, fmax(0.0, (ye[j] - ye[j0]) / span));
		cairo_pattern_add_color_stop_rgba(dk, o, 0.0, 0.0, 0.03, 1.0 - lit);
		cairo_pattern_add_color_stop_rgba(lt, o, 1.0, 0.97, 0.92, 0.05 * fmax(0.0, nl) * fmax(0.0, nl));
	}
	cairo_set_operator(c, CAIRO_OPERATOR_ATOP);
	cairo_rectangle(c, bx0, by0, bx1 - bx0, by1 - by0);
	cairo_set_source(c, dk);
	cairo_fill_preserve(c);
	cairo_set_source(c, lt);
	cairo_fill(c);
	cairo_pattern_destroy(dk);
	cairo_pattern_destroy(lt);
	cairo_destroy(c);
	/* (laid in pieces along it, each a little fatter or thinner about its middle as seen, overlapping a
	 * hair so that no seam shows between them) */
	const int NP = 16;
	double ay = cy + (yr - cy) * kx, pw = (bx1 - bx0) / NP;
	for (int i = 0; i < NP; i++) {
		double u = (bx0 + (i + 0.5) * pw - xa) / fmax(1.0, xb - xa);
		double f = 1.0 + a->roll_wave[2] * (0.6 * sin(2.0 * M_PI * 1.3 * u + a->roll_wave[0])
			+ 0.4 * sin(2.0 * M_PI * 3.1 * u + a->roll_wave[1]));
		cairo_save(cr);
		cairo_rectangle(cr, bx0 + i * pw - 0.6, by0 - r, pw + 1.2, by1 - by0 + 2.0 * r);
		cairo_clip(cr);
		cairo_translate(cr, 0.0, ay);
		cairo_scale(cr, 1.0, f);
		cairo_translate(cr, bx0, by0 - ay);
		cairo_scale(cr, 1.0 / s, 1.0 / s);
		cairo_set_source_surface(cr, a->roll_band, 0, 0);
		cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_BILINEAR);
		cairo_paint_with_alpha(cr, alpha);
		cairo_restore(cr);
	}
}

/* The set being rolled up and taken, u into the rolling: what is left of it lying -- laid from the picture
 * of it squared up, cut off where the roll is, and its tabs, the first to go over, shorter as they turn up
 * toward the eye --; the roll's shadow, toward the hand (and, taken up, left on the desk further off,
 * wider and fainter); and the roll (roll_band). */
static void roll_draw(cairo_t *cr, struct app *a, double s, double u)
{
	int top = a->pile[PILE_TOP];
	const double y0 = SHEET_M * 0.5, len = VH - SHEET_M;
	double done = roll_done(u);
	double yr = y0 + done * len;
	double r = roll_radius(done * len) * ease_out(fmin(1.0, done / 0.012));
	double lu = fmax(0.0, fmin(1.0, (u - ROLL_TAKE_AT) / ROLL_TAKE));
	double z = ROLL_Z * lu * lu;
	double skew = a->roll_skew * done + a->roll_yaw * lu * lu;
	double fade = 1.0 - ease_inout((lu - 0.3) / 0.7);
	double tabs = 1.0 - ease_inout(done / 0.035);
	/* (the roll's ends: those of all the sheets, against the top one) */
	double xa = 1e9, xb = -1e9;
	for (int i = 0; i < N_PAGE; i++) {
		double d = a->sq_dx[a->pile[i]] - a->sq_dx[top];
		xa = fmin(xa, 6.0 + d);
		xb = fmax(xb, VW - 6.0 + d);
	}
	/* (placed as the top one lies squared up, and askew about the roll's middle) */
	cairo_save(cr);
	lie_xfy(cr, a->sq_dx[top], a->sq_dy[top], a->sq_th[top]);
	cairo_translate(cr, VW * 0.5, yr);
	cairo_rotate(cr, skew);
	cairo_translate(cr, -VW * 0.5, -yr);
	if (a->take_stack && done < 1.0) {
		double left = fmin(1.0, (y0 + len - yr) / 6.0);
		cairo_matrix_t m;
		cairo_get_matrix(cr, &m);
		cairo_save(cr);
		cairo_rectangle(cr, -PAD - 80.0, yr, VW + 2.0 * PAD + 160.0, VH + PAD + 80.0 - yr);
		cairo_clip(cr);
		cairo_identity_matrix(cr);
		cairo_set_source_surface(cr, a->take_stack, 0, 0);
		cairo_paint_with_alpha(cr, left);
		cairo_restore(cr);
		if (tabs > 0.0) {
			/* (the picture squeezed toward the roll across it, seen through the strip over it) */
			cairo_save(cr);
			cairo_rectangle(cr, -PAD - 80.0, yr - TAB_H - 10.0, VW + 2.0 * PAD + 160.0, TAB_H + 10.0);
			cairo_clip(cr);
			cairo_matrix_t mi = m, sq, q;
			cairo_matrix_invert(&mi);
			cairo_matrix_init_translate(&sq, 0.0, yr);
			cairo_matrix_scale(&sq, 1.0, fmax(0.02, tabs));
			cairo_matrix_translate(&sq, 0.0, -yr);
			cairo_matrix_multiply(&q, &mi, &sq);
			cairo_matrix_multiply(&q, &q, &m);
			cairo_set_matrix(cr, &q);
			cairo_set_source_surface(cr, a->take_stack, 0, 0);
			cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_BILINEAR);
			cairo_paint(cr);
			cairo_restore(cr);
		}
	}
	/* its shadow: under it, and out past its near side; a thin one in under its far side, on the desk */
	if (r > 0.3 && fade > 0.0) {
		double zz = z / 46.0;
		double sy = yr + 1.0 + 24.0 * zz, reach = r * 1.15 + 0.5 * z;
		double a0 = 0.44 * fade / (1.0 + 1.6 * zz), under = 0.55 / (1.0 + 4.0 * zz);
		double ya = sy - r - 6.0, yb = sy + r + reach, sp = yb - ya;
		cairo_save(cr);
		cairo_translate(cr, -(0.5 + 15.0 * zz), 0.0);
		cairo_rectangle(cr, xa - 14.0, ya, xb - xa + 28.0, sp);
		cairo_clip(cr);
		cairo_pattern_t *g = cairo_pattern_create_linear(0.0, ya, 0.0, yb);
		cairo_pattern_add_color_stop_rgba(g, 0.0, 0.0, 0.0, 0.03, 0.0);
		cairo_pattern_add_color_stop_rgba(g, 6.0 / sp, 0.0, 0.0, 0.03, a0 * under);
		cairo_pattern_add_color_stop_rgba(g, (r + 6.0) / sp, 0.0, 0.0, 0.03, a0);
		cairo_pattern_add_color_stop_rgba(g, (2.0 * r + 6.0) / sp, 0.0, 0.0, 0.03, a0 * 0.85);
		cairo_pattern_add_color_stop_rgba(g, 1.0, 0.0, 0.0, 0.03, 0.0);
		cairo_set_source(cr, g);
		double wx = xb - xa + 28.0, e = fmin(0.45, (16.0 + 0.4 * z) / wx);
		cairo_pattern_t *mk = cairo_pattern_create_linear(xa - 14.0, 0.0, xb + 14.0, 0.0);
		cairo_pattern_add_color_stop_rgba(mk, 0.0, 0, 0, 0, 0.0);
		cairo_pattern_add_color_stop_rgba(mk, e, 0, 0, 0, 1.0);
		cairo_pattern_add_color_stop_rgba(mk, 1.0 - e, 0, 0, 0, 1.0);
		cairo_pattern_add_color_stop_rgba(mk, 1.0, 0, 0, 0, 0.0);
		cairo_mask(cr, mk);
		cairo_pattern_destroy(mk);
		cairo_pattern_destroy(g);
		cairo_restore(cr);
	}
	roll_band(cr, a, s, yr, r, z, fade, xa, xb, fmin(1.0, done / 0.6));
	cairo_restore(cr);
}

/* the set to be taken up: the one on its way put down, the top one pictured as it is now (signed, it may be) */
static void take_ready(struct app *a)
{
	if (a->move >= 0) {
		pile_land(a);
	}
	/* (the parts list, if it is out or on its way, back under the drawing's edge at once -- it is not
	 * rolled up with the set; as a page turned has it -- and where it is reckoned as of now, not as of the
	 * last frame drawn: 12/15, on the slow ASan desk, it was pictured out after it had gone in) */
	tray_step(a);
	if (a->tray > 0.0 || a->tray_to > 0.0) {
		a->tray = a->tray_to = a->tray_from = 0.0;
		a->cc_sel = -1;
	}
	if (a->w <= 0 || a->h <= 0) {
		return;
	}
	double s, ox, oy;
	sheet_xf(a, &s, &ox, &oy);
	pile_rescale(a, s);
	pic_drop(a, a->pile[PILE_TOP]);
	for (int i = 0; i < N_PAGE; i++) {
		int p = a->pile[i];
		if (!a->pic[p]) {
			a->pic[p] = sheet_picture(a, p, s, true);
		}
		shade_ready(a, p, s);
	}
	/* (how each will lie squared up: those under the top one nearly in line with it, each still a little
	 * of the way it lay; and how far askew the roll will go, rolled and taken up -- this way or that, and
	 * how far, as the pile's dice have it) */
	int top = a->pile[PILE_TOP];
	for (int i = 0; i < N_PAGE; i++) {
		int p = a->pile[i];
		double k = p == top ? 0.0 : 1.0 - TAKE_SQ;
		a->sq_dx[p] = a->lie_dx[top] + (a->lie_dx[p] - a->lie_dx[top]) * k;
		a->sq_dy[p] = a->lie_dy[top] + (a->lie_dy[p] - a->lie_dy[top]) * k;
		a->sq_th[p] = a->lie_th[top] + (a->lie_th[p] - a->lie_th[top]) * k;
	}
	double r1 = lie_rand(a), r2 = lie_rand(a);
	a->roll_skew = (r1 < 0.0 ? -1.0 : 1.0) * (0.0045 + 0.014 * fabs(r1));
	a->roll_yaw = (r2 < 0.0 ? -1.0 : 1.0) * (0.008 + 0.020 * fabs(r2));
	/* (the turns standing out of its ends: most at the end it goes askew toward, some at the other, each turn
	 * in a little more than the one over it; and how it is fatter and thinner along its length) */
	double tele = 2.5 + 7.0 * fabs(lie_rand(a));
	for (int e = 0; e < 2; e++) {
		bool toward = (e == 1) == (a->roll_skew > 0.0);
		double out = 0.0;
		for (int k = 0; k < 3; k++) {
			out += (toward ? tele : 0.35 * tele) / 3.0 + 1.6 * fabs(lie_rand(a));
			a->roll_ring[e][k] = out;
		}
	}
	a->roll_wave[0] = (lie_rand(a) + 0.5) * 2.0 * M_PI;
	a->roll_wave[1] = (lie_rand(a) + 0.5) * 2.0 * M_PI;
	a->roll_wave[2] = 0.025 + 0.05 * fabs(lie_rand(a));
	/* (made before its clock starts: the top one as it lies, its shadow on those under it; the set squared
	 * up as one, the buffer's size, each sheet's shadow on what is under it -- what is left of it lying is
	 * laid from that as it is rolled; and the backs that go round) */
	still_lay(NULL, a, 0, &a->pile[PILE_TOP], 1, -1, s, ox, oy);
	if (a->take_stack) {
		cairo_surface_destroy(a->take_stack);
	}
	a->take_stack = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, a->w, a->h);
	cairo_t *c = cairo_create(a->take_stack);
	cairo_translate(c, ox, oy);
	cairo_scale(c, s, s);
	for (int i = 0; i < N_PAGE; i++) {
		int p = a->pile[i];
		cairo_save(c);
		if (i < PILE_TOP) {
			/* (those under the top one: only what is past its edges, as take_draw has them -- the rest
			 * under it is not seen, and laying all of them was most of the time this takes) */
			cairo_rectangle(c, -PAD - 80.0, -PAD - PIC_TOP - 80.0, VW + 2.0 * PAD + 160.0,
				VH + 2.0 * PAD + PIC_TOP + 160.0);
			cairo_rectangle(c, 30.0, SHEET_M * 0.5 + 24.0, VW - 60.0, VH - SHEET_M - 24.0 - 64.0);
			cairo_set_fill_rule(c, CAIRO_FILL_RULE_EVEN_ODD);
			cairo_clip(c);
			cairo_set_fill_rule(c, CAIRO_FILL_RULE_WINDING);
		}
		cairo_save(c);
		lie_xfy(c, a->sq_dx[p], a->sq_dy[p], a->sq_th[p]);
		sheet_shadow(c, a, p, 0.0, 1.0);
		cairo_restore(c);
		pic_lay(c, a->pic[p], s, a->sq_dx[p], a->sq_dy[p], a->sq_th[p]);
		cairo_restore(c);
	}
	cairo_destroy(c);
	roll_ready(a, s);
	/* (heard: the two taps; the far edge turned up, the two goes of the rolling, and taken up) */
	const double at = 2.0 * TAKE_TAP;
	desk_sound_play_in(DESK_SND_SHEET_DOWN, 0.0, 0.26, 1.25, TAKE_TAP);
	desk_sound_play_in(DESK_SND_SHEET_DOWN, 0.0, 0.30, 1.20, at);
	desk_sound_play_in(DESK_SND_CORNER_LIFT, 0.0, 0.30, 0.85, at + 0.01);
	desk_sound_play_in(DESK_SND_PAPER_SWING, 0.0, 0.20, 0.80, at + 0.04);
	desk_sound_play_in(DESK_SND_PAPER_UNPRESS, 0.0, 0.22, 0.85, at + ROLL_GO1 - ROLL_OVER + 0.02);
	desk_sound_play_in(DESK_SND_PAPER_TOSS, 0.0, 0.22, 0.95, at + ROLL_TAKE_AT + 0.04);
}

/* the set being taken up, t into it. Squared up first, tapped on the desk twice (heard): the two under the top
 * one coming nearly into line with it -- of them only their edges and tabs past it are to be seen, and only
 * that is drawn -- under it as it lies. Then rolled up toward the hand, and taken up (roll_draw). */
static void take_draw(cairo_t *cr, struct app *a, double s, double ox, double oy, double t)
{
	if (t < 2.0 * TAKE_TAP) {
		double sq = ease_inout(t / (2.0 * TAKE_TAP));
		cairo_save(cr);
		/* (past the top one's edges: all but well inside it -- clear of its turned corners -- and of its
		 * bottom, its folded corner and its curl) */
		cairo_rectangle(cr, -PAD, -PAD - PIC_TOP, VW + 2.0 * PAD, VH + 2.0 * PAD + PIC_TOP);
		cairo_rectangle(cr, 30.0, SHEET_M * 0.5 + 24.0, VW - 60.0, VH - SHEET_M - 24.0 - 64.0);
		cairo_set_fill_rule(cr, CAIRO_FILL_RULE_EVEN_ODD);
		cairo_clip(cr);
		cairo_set_fill_rule(cr, CAIRO_FILL_RULE_WINDING);
		for (int i = 0; i < PILE_TOP; i++) {
			int p = a->pile[i];
			if (!a->pic[p]) {
				continue;
			}
			double dx = a->lie_dx[p] + (a->sq_dx[p] - a->lie_dx[p]) * sq;
			double dy = a->lie_dy[p] + (a->sq_dy[p] - a->lie_dy[p]) * sq;
			double th = a->lie_th[p] + (a->sq_th[p] - a->lie_th[p]) * sq;
			cairo_save(cr);
			lie_xfy(cr, dx, dy, th);
			sheet_shadow(cr, a, p, 0.0, 1.0);
			cairo_restore(cr);
			pic_lifted(cr, a->pic[p], s, dx, dy, th, 0.0, 1.0);
		}
		cairo_restore(cr);
		still_lay(cr, a, 0, &a->pile[PILE_TOP], 1, -1, s, ox, oy);
		return;
	}
	roll_draw(cr, a, s, t - 2.0 * TAKE_TAP);
}

static void draw(struct app *a)
{
	if (!a->configured || a->frame) {
		a->dirty = true;
		return;
	}
	struct buffer *b = !a->buf[0].busy ? &a->buf[0] : !a->buf[1].busy ? &a->buf[1] : NULL;
	if (!b) {
		a->dirty = true;
		return;
	}
	if (b->w != a->w || b->h != a->h) {
		if (!buffer_make(a, b, a->w, a->h)) {
			return;
		}
	}
	cairo_t *cr = cairo_create(b->surface);
	cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
	cairo_paint(cr);
	cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
	double s, ox, oy;
	sheet_xf(a, &s, &ox, &oy);
	cairo_translate(cr, ox, oy);
	cairo_scale(cr, s, s);
	tray_step(a);
	glide_step(a);
	double t = now_s();
	if (a->close_at > 0) {
		/* squared up, rolled up toward the hand, and taken up off the desk */
		take_draw(cr, a, s, ox, oy, t - a->close_at);
	} else if (t - a->opened_at < PUT_END) {
		/* being put down, a sheet at a time */
		put_draw(cr, a, s, ox, oy, t - a->opened_at);
	} else {
		/* down: the pile of sheets, the page chosen on top (pile_draw) */
		pile_draw(cr, a, s, ox, oy, t);
		a->down = true;
	}
	cairo_destroy(cr);
	cairo_surface_flush(b->surface);
	a->last = b;
	wl_surface_attach(a->surf, b->wl, 0, 0);
	wl_surface_damage_buffer(a->surf, 0, 0, a->w, a->h);
	if (moving(a)) {
		a->frame = wl_surface_frame(a->surf);
		wl_callback_add_listener(a->frame, &frame_listener, a);
	}
	wl_surface_commit(a->surf);
	b->busy = true;
	a->dirty = false;
}

static void frame_done(void *data, struct wl_callback *cb, uint32_t time)
{
	(void)time;
	struct app *a = data;
	wl_callback_destroy(cb);
	a->frame = NULL;
	double t = now_s();
	if (a->sign_at > 0 && !a->written && t - a->sign_at > a->sign_dur) {
		layout_write(a);
	}
	if (a->sign_at > 0 && !a->close_at && t - a->sign_at > a->sign_dur + 0.7) {
		take_ready(a);
		a->close_at = now_s();
	}
	if (a->close_at > 0 && t - a->close_at > ROLL_END + 0.03) {
		a->closed = true;
		return;
	}
	draw(a);
}

static void take_up(struct app *a)
{
	if (!a->close_at) {
		take_ready(a);
		a->close_at = now_s();
		draw(a);
	}
}

/* ---- the hand ---- */

/* a point of the window in the sheet's measure */
static void sheet_xy(const struct app *a, double wx, double wy, double *x, double *y)
{
	double s, ox, oy;
	sheet_xf(a, &s, &ox, &oy);
	double cx = (wx - ox) / s, cy = (wy - oy) / s;
	/* (back through how the top sheet lies: lie_xf turned the other way) */
	int top = a->pile[PILE_TOP];
	double th = top >= 0 && top < N_PAGE ? a->lie_th[top] : 0.0;
	double dx = top >= 0 && top < N_PAGE ? a->lie_dx[top] : 0.0;
	double dy = top >= 0 && top < N_PAGE ? a->lie_dy[top] : 0.0;
	double px = VW * 0.5, py = SHEET_M * 0.5, qx = cx - px - dx, qy = cy - py - dy;
	cx = px + qx * cos(th) + qy * sin(th);
	cy = py - qx * sin(th) + qy * cos(th);
	*x = cx - 6;
	*y = cy - SHEET_M * 0.5;
}

static int hit_at(const struct app *a, double wx, double wy);

/* what the hand is on: the hit at its place in the window, as a hit's index and as what it is */
static int hot_at(struct app *a, double wx, double wy)
{
	int h = hit_at(a, wx, wy);
	a->hot = h;
	a->hot_kind = h >= 0 ? a->hits[h].kind : HIT_NONE;
	a->hot_value = h >= 0 ? a->hits[h].value : 0;
	return h;
}

static int hit_at(const struct app *a, double wx, double wy)
{
	double x, y;
	sheet_xy(a, wx, wy, &x, &y);
	for (int i = 0; i < a->nhits; i++) {
		const struct hit *h = &a->hits[i];
		if (x >= h->x && x <= h->x + h->w && y >= h->y && y <= h->y + h->h) {
			return i;
		}
	}
	return -1;
}

static void ptr_enter(void *data, struct wl_pointer *p, uint32_t serial, struct wl_surface *s, wl_fixed_t x,
	wl_fixed_t y)
{
	(void)p;
	(void)serial;
	(void)s;
	struct app *a = data;
	a->px = wl_fixed_to_double(x);
	a->py = wl_fixed_to_double(y);
}

static void ptr_leave(void *data, struct wl_pointer *p, uint32_t serial, struct wl_surface *s)
{
	(void)p;
	(void)serial;
	(void)s;
	struct app *a = data;
	if (a->hot >= 0) {
		a->hot = -1;
		draw(a);
	}
}

static void ptr_motion(void *data, struct wl_pointer *p, uint32_t time, wl_fixed_t x, wl_fixed_t y)
{
	(void)p;
	(void)time;
	struct app *a = data;
	a->px = wl_fixed_to_double(x);
	a->py = wl_fixed_to_double(y);
	if (a->carry >= 0) {
		/* one of the four carried along the back -- the three, or the ALL APPS plate -- never off the desk's
		 * ends; the others moving over for it as it goes (glide_step) */
		double sx, sy;
		sheet_xy(a, a->px, a->py, &sx, &sy);
		double half = row_len(a->carry) * 0.5 / 32.0 * 720.0;
		a->carry_x = fmin(fmax(sx - a->carry_dx, 60.0 + half), 780.0 - half);
		draw(a);
		return;
	}
	if (a->drag_drawer >= 0) {
		/* the drawer's end pulled out or pushed in (both ends alike), or its front */
		double sx, sy;
		sheet_xy(a, a->px, a->py, &sx, &sy);
		const double L = 60, R = 780, F = 712;
		if (a->drag_drawer < 2) {
			double len = fabs(sx - (L + R) * 0.5) / ((R - L - 144) * 0.5);
			a->now.drawer_len = fmax(DR_LEN_LO, fmin(DR_LEN_HI, round(len * 50.0) / 50.0));
		} else {
			double deep = (F - 1 - sy) / 45.0;
			a->now.drawer_deep = fmax(DR_DEEP_LO, fmin(DR_DEEP_HI, round(deep * 20.0) / 20.0));
		}
		draw(a);
		return;
	}
	if (a->tray_drag) {
		/* the parts drawer's front in the hand: out as far as it is pulled */
		double sx, sy;
		sheet_xy(a, a->px, a->py, &sx, &sy);
		double lin = fmax(0.0, fmin(1.0, (TRAY_IN - (sx - a->tray_dx)) / (TRAY_IN - TRAY_OUT)));
		/* (tray_front eases it: the other way) */
		a->tray = 0.5 - sin(asin(1.0 - 2.0 * lin) / 3.0);
		a->tray_from = a->tray_to = a->tray;
		draw(a);
		return;
	}
	if (a->grow >= 0) {
		/* (2026-12-13) a part's corner pulled: as many times as big as the hand is now from
		 * its middle against where it took the corner, to the step; made bigger, only as big as goes
		 * with the rest (it stops where it meets something), smaller as small as is let */
		double sx, sy, cx, cy, gx, gy;
		sheet_xy(a, a->px, a->py, &sx, &sy);
		if (cp_grip(&a->now, a->grow, &cx, &cy, &gx, &gy)) {
			double want = a->grow_z0 * hypot(sx - cx, sy - cy) / a->grow_d0;
			want = fmax(DESK_CCZ_MIN, fmin(DESK_CCZ_MAX, round(want / DESK_CCZ_STEP) * DESK_CCZ_STEP));
			double z = want;
			if (want > a->grow_z0 + 1e-9) {
				z = a->grow_z0;
				for (int i = 1; a->grow_z0 + i * DESK_CCZ_STEP <= want + 1e-9; i++) {
					double t = a->grow_z0 + i * DESK_CCZ_STEP;
					if (!cp_grows(&a->now, a->grow, t)) {
						break;
					}
					z = t;
				}
			}
			int pc = (int)lround(z * 100.0);
			a->now.cc_scale[a->grow] = pc == 100 ? 0 : pc;
		}
		draw(a);
		return;
	}
	if (a->ck_carry >= 0) {
		/* (2026-12-16) on the clock: one of its keys */
		double sx, sy;
		sheet_xy(a, a->px, a->py, &sx, &sy);
		a->ck_cx = sx - a->carry_dx;
		a->ck_cy = sy - a->carry_dy;
		draw(a);
		return;
	}
	if (a->carry_cc >= 0) {
		/* on the Control Panel: a switch's part, a button, the lid */
		double sx, sy;
		sheet_xy(a, a->px, a->py, &sx, &sy);
		a->carry_cx = sx - a->carry_dx;
		a->carry_cy = sy - a->carry_dy;
		draw(a);
		return;
	}
	if (a->carry_book >= 0 || a->carry_thing >= 0) {
		/* a binder carried along the row, or one of the lower three along its board */
		double sx, sy;
		sheet_xy(a, a->px, a->py, &sx, &sy);
		a->carry_bx = sx - a->carry_dx;
		draw(a);
		return;
	}
	int h = hit_at(a, a->px, a->py);
	if (h != a->hot || (h >= 0 && (a->hits[h].kind != a->hot_kind || a->hits[h].value != a->hot_value))) {
		hot_at(a, a->px, a->py);
		draw(a);
	}
}

static void ptr_button(void *data, struct wl_pointer *p, uint32_t serial, uint32_t time, uint32_t button,
	uint32_t state)
{
	(void)p;
	(void)serial;
	(void)time;
	struct app *a = data;
	if (button != BTN_LEFT || a->sign_at > 0 || a->close_at > 0) {
		return;
	}
	if (a->move >= 0 && state == WL_POINTER_BUTTON_STATE_PRESSED) {
		return;   /* (a sheet on its way to the top: the page is the one it brings) */
	}
	if (state != WL_POINTER_BUTTON_STATE_PRESSED) {
		if (a->tray_drag) {
			/* the parts drawer let go of: a press on its handle pulls it out or pushes it in; let go of
			 * part of the way, it goes the way it is nearer */
			double sx, sy;
			sheet_xy(a, a->px, a->py, &sx, &sy);
			bool still = hypot(sx - a->press_x, sy - a->press_y) < 5.0;
			a->tray_drag = false;
			double was = a->tray_from;
			a->tray_from = a->tray_to = a->tray;
			a->tray_at = now_s();
			tray_go(a, still ? was < 0.5 : a->tray > 0.5);
			a->tray_auto = false;
			hot_at(a, a->px, a->py);
			draw(a);
			return;
		}
		if (a->drag_drawer >= 0) {
			a->drag_drawer = -1;
			desk_sound_play(DESK_SND_PENCIL_TICK, (a->px / (a->w > 0 ? a->w : 1)) * 0.6 - 0.3, 0.7, 0.0);
			hot_at(a, a->px, a->py);
			draw(a);
			return;
		}
		if (a->grow >= 0) {
			/* let go of: as big as it is now */
			a->grow = -1;
			desk_sound_play(DESK_SND_PENCIL_TICK, (a->px / (a->w > 0 ? a->w : 1)) * 0.6 - 0.3, 0.7, 0.0);
			hot_at(a, a->px, a->py);
			draw(a);
			return;
		}
		if (a->carry_cc >= 0) {
			/* put down on the Control Panel: a part, or a button, changes places with what is where it
			 * is put; the lid goes to the side it is let go over; a part's place not moved is chosen,
			 * to be given another part */
			double sx, sy;
			sheet_xy(a, a->px, a->py, &sx, &sy);
			int from = a->carry_cc;
			bool still = hypot(sx - a->press_x, sy - a->press_y) < 5.0;
			struct layout *l = &a->now;
			int to = cp_target(a);
			bool into_tray = from < 50 && tray_over(a, a->carry_cx, a->carry_cy);
			if (from < 2 || (from >= 50 && from < 60)) {
				/* a switch's part: from its place, or from the drawer (one on the set, as from its place) */
				int m = from < 2 ? l->cc_place[from] : from - 50;
				int at = from < 2 ? from : part_at(l, m);
				if (still) {
					if (m >= CCPART_OWN && (from < 2 || a->cc_sel < 0)) {
						cc_tag_open(a, DESK_CC_CUSTOMS + m - CCPART_OWN);
					} else if (from < 2) {
						cc_select(a, a->cc_sel == from ? -1 : from);
					} else if (a->cc_sel == 0 || a->cc_sel == 1) {
						cc_put_part(l, a->cc_sel, m);
						cc_select(a, -1);
					}
				} else if (into_tray && at >= 0) {
					l->cc_place[at] = 0;
				} else if (to >= 0 && (from >= 50 || to != from)) {
					cc_put_part(l, to, m);
				} else if (from < 2 && cp_over_panel(a->carry_cx, a->carry_cy)) {
					/* its place carried elsewhere on the panel, with what is in it (2026-12-13) */
					double u[DESK_CCN_COUNT], s[DESK_CCN_COUNT];
					int k = DESK_CCN_LEFT + from;
					cp_panel_drop(l, k, a->carry_cx, a->carry_cy, u, s);
					cp_panel_put(l, k, u[k], s[k]);
				}
			} else if (from < 30 || (from >= 60 && from < 60 + N_CCBTN)) {
				/* a button: from one of the eight places, or from the drawer */
				int b = carried_btn(a);
				int at = from < 30 ? (from >= 20 ? 4 + from - 20 : from - 10) : btn_at(l, b);
				if (still) {
					if (b >= CCBTN_OWN && (from < 30 || a->cc_sel < 0)) {
						cc_tag_open(a, b - CCBTN_OWN);
					} else if (from < 30) {
						cc_select(a, a->cc_sel == from ? -1 : from);
					} else if (a->cc_sel >= 10 && a->cc_sel < 30) {
						int sel = a->cc_sel >= 20 ? 4 + a->cc_sel - 20 : a->cc_sel - 10;
						if (cp_btn_fits(l, b, btn_at(l, b), sel)) {
							cc_put_btn(l, sel, b);
						}
						cc_select(a, -1);
					}
				} else if (into_tray && at >= 0) {
					*cp_place8(l, at) = -1;
				} else if (to >= 0 && to != at && b >= 0 && cp_btn_fits(l, b, at, to)) {
					cc_put_btn(l, to, b);
				}
			} else if (from == 30) {
				/* the lid put down along the panel, what was in its way gone round it (cp_lid_drop) */
				if (!still) {
					double u[DESK_CCN_COUNT], s[DESK_CCN_COUNT];
					cp_lid_drop(l, (a->carry_cx - CP_CX) / CP_S, u, s);
					for (int k = 0; k < DESK_CCN_COUNT; k++) {
						cp_panel_put(l, k, u[k], s[k]);
					}
				}
			} else if (from >= 80 && from < 80 + DESK_CCN_COUNT) {
				/* LOCK or SLEEP: over the other, the two change places; elsewhere on the panel, there */
				int k = from - 80, o = k == DESK_CCN_LOCK ? DESK_CCN_SLEEP : DESK_CCN_LOCK;
				double u[DESK_CCN_COUNT], s[DESK_CCN_COUNT];
				cp_panel(l, u, s);
				if (still) {
					/* (nothing to choose) */
				} else if (hypot(a->carry_cx - (CP_CX + u[o] * CP_S), a->carry_cy - cp_py(s[o])) < 0.45 * CP_S) {
					double ku = u[k], ks = s[k];
					cp_panel_put(l, k, u[o], s[o]);
					cp_panel_put(l, o, ku, ks);
				} else if (cp_over_panel(a->carry_cx, a->carry_cy)) {
					cp_panel_drop(l, k, a->carry_cx, a->carry_cy, u, s);
					cp_panel_put(l, k, u[k], s[k]);
				}
			} else if (!still) {
				/* a part of the tower, put down where the hand lets go of it -- in red if it will not
				 * go there with the rest, which the sheet is not signed with (the tower is full, and
				 * two change places through one standing on the other for a moment); put back where
				 * the set puts it, it is that again */
				int k = from - 40;
				double hu, hs, home_u, home_s;
				bool hp;
				cp_tower_drop(a, &hu, &hs, &hp);
				hu = fmax(-4.6, fmin(4.6, hu));
				hs = fmax(-1.9, fmin(1.9, hs));
				desk_cct_home(k, l->cc_left, &home_u, &home_s);
				if (!hp && fabs(hu - home_u) < 0.005 && fabs(hs - home_s) < 0.005) {
					l->cc_at_set &= ~(1 << k);
					l->cc_at_panel &= ~(1 << k);
				} else {
					l->cc_at_set |= 1 << k;
					l->cc_at_u[k] = (int)lround(hu * 100.0);
					l->cc_at_s[k] = (int)lround(hs * 100.0);
					l->cc_at_panel = hp ? l->cc_at_panel | 1 << k : l->cc_at_panel & ~(1 << k);
				}
			}
			a->carry_cc = -1;
			if (a->tray_auto && a->cc_sel < 0) {
				/* (out by itself to take it: in again) */
				a->tray_auto = false;
				tray_go(a, false);
			}
			desk_sound_play((from >= 50 && from < 80) || into_tray ? DESK_SND_FELT_DROP : DESK_SND_PENCIL_TICK,
				(a->px / (a->w > 0 ? a->w : 1)) * 0.6 - 0.3, 0.7, 0.0);
			hot_at(a, a->px, a->py);
			draw(a);
			return;
		}
		if (a->carry_book >= 0) {
			/* let go of: put in where it is along the row, the rest moving up for it; or, not moved,
			 * chosen (to be bound again) */
			double sx, sy;
			sheet_xy(a, a->px, a->py, &sx, &sy);
			int from = a->carry_book;
			if (hypot(sx - a->press_x, sy - a->press_y) < 5.0) {
				a->sel_book = a->sel_book == from ? -1 : from;
				a->sel_place = -1;
			} else {
				/* (any of the ten, the favourites and the book among them: 12/13) */
				int to = book_target(a, a->carry_bx), row[DESK_ROW_N];
				row_of(&a->now, row);
				int moved = row[from];
				if (to > from) {
					memmove(&row[from], &row[from + 1], (size_t)(to - from) * sizeof(int));
				} else if (to < from) {
					memmove(&row[to + 1], &row[to], (size_t)(from - to) * sizeof(int));
				}
				row[to] = moved;
				row_set(&a->now, row);
				a->sel_book = to;
			}
			a->carry_book = -1;
			desk_sound_play(DESK_SND_PENCIL_TICK, (a->px / (a->w > 0 ? a->w : 1)) * 0.6 - 0.3, 0.7, 0.0);
			hot_at(a, a->px, a->py);
			draw(a);
			return;
		}
		if (a->carry_thing >= 0) {
			/* put down: it changes places with what stands where it is put; not moved, the place is
			 * chosen, to be given something from the parts */
			double sx, sy;
			sheet_xy(a, a->px, a->py, &sx, &sy);
			int from = a->carry_thing, to = thing_target(a->carry_bx);
			if (hypot(sx - a->press_x, sy - a->press_y) < 5.0) {
				a->sel_place = a->sel_place == from ? -1 : from;
				a->sel_book = -1;
			} else if (to != from) {
				int t = a->now.things[to];
				a->now.things[to] = a->now.things[from];
				a->now.things[from] = t;
			}
			a->carry_thing = -1;
			desk_sound_play(DESK_SND_PENCIL_TICK, (a->px / (a->w > 0 ? a->w : 1)) * 0.6 - 0.3, 0.7, 0.0);
			hot_at(a, a->px, a->py);
			draw(a);
			return;
		}
		if (a->ck_carry >= 0) {
			/* (2026-12-16) a key of the clock let go of: not moved, chosen (or not, chosen already); put on
			 * another, they change places */
			int from = a->ck_carry;
			double sx, sy;
			sheet_xy(a, a->px, a->py, &sx, &sy);
			bool still = hypot(sx - a->press_x, sy - a->press_y) < 5.0;
			int to = ck_key_at(a->ck_cx, a->ck_cy);
			a->ck_carry = -1;
			if (still) {
				a->ck_sel = a->ck_sel == from ? -1 : from;
			} else if (to >= 0 && to != from) {
				int t = a->now.ck_keys[to];
				a->now.ck_keys[to] = a->now.ck_keys[from];
				a->now.ck_keys[from] = t;
				a->ck_sel = -1;
			}
			desk_sound_play(DESK_SND_PENCIL_TICK, (a->px / (a->w > 0 ? a->w : 1)) * 0.6 - 0.3, 0.7, 0.0);
			hot_at(a, a->px, a->py);
			draw(a);
			return;
		}
		if (a->carry >= 0) {
			/* put down (2026-12-22): among the others where it is, they
			 * having moved over for it -- or, not moved, where it was. It glides the rest of the way. */
			double sx, sy;
			sheet_xy(a, a->px, a->py, &sx, &sy);
			if (hypot(sx - a->press_x, sy - a->press_y) >= 5.0) {
				int back[3], plate;
				carry_target(a, back, &plate);
				memcpy(a->now.back, back, sizeof back);
				a->now.plate = plate;
			}
			a->carry = -1;
			desk_sound_play(DESK_SND_PENCIL_TICK, (a->px / (a->w > 0 ? a->w : 1)) * 0.6 - 0.3, 0.7, 0.0);
			hot_at(a, a->px, a->py);
			draw(a);
		}
		return;
	}
	int h = hit_at(a, a->px, a->py);
	if (h < 0) {
		return;
	}
	const struct hit *ht = &a->hits[h];
	if (ht->kind == HIT_DRAWER) {
		a->drag_drawer = ht->value;
		desk_sound_play(DESK_SND_PENCIL_TICK, 0.0, 0.4, 0.0);
		draw(a);
		return;
	}
	if (ht->kind == HIT_BOOK || ht->kind == HIT_THING) {
		/* taken up: a binder (the favourites' only to be chosen), or one of the lower three */
		double sx, sy;
		sheet_xy(a, a->px, a->py, &sx, &sy);
		a->press_x = sx;
		a->press_y = sy;
		double cx = bk_x(PLACE_X[ht->kind == HIT_THING ? ht->value : 0]);
		if (ht->kind == HIT_BOOK) {
			int row[DESK_ROW_N];
			double rx[DESK_ROW_N];
			row_lay(&a->now, row, rx);
			cx = bk_x(rx[ht->value]);
		}
		a->carry_dx = sx - cx;
		a->carry_bx = cx;
		if (ht->kind == HIT_BOOK) {
			a->carry_book = ht->value;
		} else {
			a->carry_thing = ht->value;
		}
		desk_sound_play(DESK_SND_PENCIL_TICK, 0.0, 0.4, 0.0);
		draw(a);
		return;
	}
	/* (a press anywhere but on the line being written on: written) */
	if (a->edit && !(ht->kind == HIT_TAGLINE && ht->value == a->edit)) {
		a->edit = TAG_NONE;
	}
	switch (ht->kind) {
	case HIT_TRAY: {
		/* the parts drawer's front: pulled, or pushed */
		double sx, sy;
		sheet_xy(a, a->px, a->py, &sx, &sy);
		tray_step(a);
		a->press_x = sx;
		a->press_y = sy;
		a->tray_drag = true;
		a->tray_dx = sx - tray_front(a);
		a->tray_from = a->tray;
		draw(a);
		return;
	}
	case HIT_TRAYREST:
	case HIT_TAGREST:
		draw(a);
		return;
	case HIT_TRAYNONE:
		/* the place chosen on the set: nothing in it */
		if (a->cc_sel == 0 || a->cc_sel == 1) {
			a->now.cc_place[a->cc_sel] = 0;
		} else if (a->cc_sel >= 10 && a->cc_sel < 30) {
			*cp_place8(&a->now, a->cc_sel >= 20 ? 4 + a->cc_sel - 20 : a->cc_sel - 10) = -1;
		}
		cc_select(a, -1);
		desk_sound_play(DESK_SND_PENCIL_TICK, 0.5, 0.7, 0.0);
		draw(a);
		return;
	case HIT_TAGLINE: {
		size_t room = 0;
		const char *buf = tag_buf(a, ht->value, &room);
		if (buf) {
			a->edit = ht->value;
			a->caret = strlen(buf);
			a->caret_at = now_s();
		}
		draw(a);
		return;
	}
	case HIT_TAGSIGN:
		if (a->tag >= 0 && a->tag < DESK_CC_CUSTOMS) {
			a->now.cc_sign[a->tag] = ht->value;
		}
		desk_sound_play(DESK_SND_PENCIL_TICK, 0.5, 0.7, 0.0);
		draw(a);
		return;
	case HIT_TAGGLASS:
		if (a->tag >= 0 && a->tag < DESK_CC_CUSTOMS) {
			a->now.cc_cap[a->tag] = ht->value;
		} else if (a->tag >= DESK_CC_CUSTOMS) {
			a->now.cc_lamp[a->tag - DESK_CC_CUSTOMS] = ht->value;
		}
		desk_sound_play(DESK_SND_PENCIL_TICK, 0.5, 0.7, 0.0);
		draw(a);
		return;
	case HIT_TAGDOES:
		if (a->tag >= 0 && a->tag < DESK_CC_CUSTOMS) {
			if (ht->value == 0 && a->now.cc_desk[a->tag] < 0) {
				a->now.cc_desk[a->tag] = 0;
			} else if (ht->value == 1) {
				a->now.cc_desk[a->tag] = -1;
				a->edit = TAG_RUN;
				a->caret = strlen(a->now.cc_run[a->tag]);
				a->caret_at = now_s();
			}
		}
		desk_sound_play(DESK_SND_PENCIL_TICK, 0.5, 0.7, 0.0);
		draw(a);
		return;
	case HIT_TAGKEY:
		if (a->tag >= 0 && a->tag < DESK_CC_CUSTOMS) {
			a->now.cc_desk[a->tag] = ht->value;
		}
		desk_sound_play(DESK_SND_PENCIL_RING, 0.5, 0.6, 0.0);
		draw(a);
		return;
	case HIT_TAGDONE:
		a->tag = -1;
		a->edit = TAG_NONE;
		desk_sound_play(DESK_SND_PAPER_SETTLE, 0.5, 0.5, 0.0);
		draw(a);
		return;
	case HIT_TRAYPART:
	case HIT_TRAYBTN: {
		/* taken out of the drawer, to be carried onto the set (or chosen, for the place chosen there) */
		double sx, sy, cx, cy, cw, ch;
		sheet_xy(a, a->px, a->py, &sx, &sy);
		tray_cell(tray_front(a), ht->kind == HIT_TRAYBTN, ht->value, &cx, &cy, &cw, &ch);
		a->press_x = sx;
		a->press_y = sy;
		a->carry_cc = (ht->kind == HIT_TRAYBTN ? 60 : 50) + ht->value;
		a->carry_dx = sx - cx;
		a->carry_dy = sy - cy;
		a->carry_cx = cx;
		a->carry_cy = cy;
		desk_sound_play(DESK_SND_FELT_PICK, 0.5, 0.6, 0.0);
		draw(a);
		return;
	}
	default:
		break;
	}
	if (ht->kind == HIT_CCGROW) {
		/* a part's corner taken, to make it bigger or smaller: how big it was, and how far from its
		 * middle the hand took it */
		double sx, sy, cx, cy, gx, gy;
		sheet_xy(a, a->px, a->py, &sx, &sy);
		if (cp_grip(&a->now, ht->value, &cx, &cy, &gx, &gy)) {
			a->grow = ht->value;
			a->grow_z0 = cp_size(&a->now, ht->value);
			a->grow_d0 = fmax(hypot(sx - cx, sy - cy), 6.0);
			desk_sound_play(DESK_SND_PENCIL_TICK, 0.0, 0.4, 0.0);
			draw(a);
		}
		return;
	}
	if (ht->kind == HIT_CCPLACE || ht->kind == HIT_CCLIDBTN || ht->kind == HIT_CCUNDER
		|| ht->kind == HIT_CCLID || ht->kind == HIT_CCTOWER || ht->kind == HIT_CCPANEL) {
		/* on the Control Panel: taken up, to be carried */
		double sx, sy, cx = 0.0, cy = 0.0;
		sheet_xy(a, a->px, a->py, &sx, &sy);
		a->press_x = sx;
		a->press_y = sy;
		const struct layout *l = &a->now;
		if (ht->kind == HIT_CCPLACE) {
			cp_place(l, ht->value, &cx, &cy);
			a->carry_cc = ht->value;
		} else if (ht->kind == HIT_CCLIDBTN) {
			cp_slot(l, ht->value, &cx, &cy);
			a->carry_cc = 10 + ht->value;
		} else if (ht->kind == HIT_CCUNDER) {
			cp_under(l, ht->value, &cx, &cy);
			a->carry_cc = 20 + ht->value;
		} else if (ht->kind == HIT_CCTOWER) {
			double tu[DESK_CCT_COUNT], ts[DESK_CCT_COUNT];
			cp_tower(l, tu, ts);
			cx = CP_CX + tu[ht->value] * CP_S;
			cy = cp_ty(ts[ht->value]);
			a->carry_cc = 40 + ht->value;
		} else {
			/* LOCK or SLEEP (80 + DESK_CCN_*); the lid, wherever it is (30) */
			double pu[DESK_CCN_COUNT], ps[DESK_CCN_COUNT];
			cp_panel(l, pu, ps);
			int k = ht->kind == HIT_CCPANEL ? ht->value : DESK_CCN_LID;
			cx = CP_CX + pu[k] * CP_S;
			cy = cp_py(ps[k]);
			a->carry_cc = ht->kind == HIT_CCPANEL ? 80 + k : 30;
		}
		a->carry_dx = sx - cx;
		a->carry_dy = sy - cy;
		a->carry_cx = cx;
		a->carry_cy = cy;
		if (a->carry_cc < 30 && a->tray < 0.5 && a->tray_to < 0.5) {
			/* a part or a button taken up off the set: the drawer comes out to take it, if it is to go in */
			a->tray_auto = true;
			tray_go(a, true);
		}
		desk_sound_play(DESK_SND_PENCIL_TICK, 0.0, 0.4, 0.0);
		draw(a);
		return;
	}
	if (ht->kind == HIT_CKKEY) {
		/* (2026-12-16) a key of the clock taken up: carried onto another, or, let go where it was, chosen */
		double sx, sy, kx, ky, kw, kh;
		sheet_xy(a, a->px, a->py, &sx, &sy);
		ck_key_box(ht->value, &kx, &ky, &kw, &kh);
		a->press_x = sx;
		a->press_y = sy;
		a->ck_carry = ht->value;
		a->carry_dx = sx - (kx + kw * 0.5);
		a->carry_dy = sy - (ky + kh * 0.5);
		a->ck_cx = kx + kw * 0.5;
		a->ck_cy = ky + kh * 0.5;
		desk_sound_play(DESK_SND_PENCIL_TICK, 0.0, 0.4, 0.0);
		draw(a);
		return;
	}
	if (ht->kind == HIT_PLATE || ht->kind == HIT_BACK) {
		/* (2026-12-19) the ALL APPS plate taken up, to be pulled along the back; or one of the three, to be
		 * carried to another place -- the others moving over for it as it goes (2026-12-22) */
		double sx, sy;
		sheet_xy(a, a->px, a->py, &sx, &sy);
		row_middles(a->now.back, a->now.plate, a->carry_mid0);
		a->carry = ht->kind == HIT_PLATE ? ROW_PLATE : ht->value;
		double cx = DESK_X(a->carry_mid0[a->carry]);
		a->carry_dx = sx - cx;
		a->carry_x = cx;
		a->press_x = sx;
		a->press_y = sy;
		desk_sound_play(DESK_SND_PENCIL_TICK, 0.0, 0.4, 0.0);
		draw(a);
		return;
	}
	if (ht->kind == HIT_PLATE_HOME) {
		a->now.plate = 3;
		desk_sound_play(DESK_SND_PENCIL_TICK, 0.0, 0.4, 0.0);
		draw(a);
		return;
	}
	switch (ht->kind) {
	case HIT_TV:
		a->now.tv = ht->value;
		break;
	case HIT_GSIGN:
		a->now.gsign = ht->value;
		break;
	case HIT_MAT:
		a->now.mat = ht->value;
		break;
	case HIT_MATSZ:
		a->now.matsz = ht->value;
		break;
	case HIT_DESKS:
		a->now.desks = ht->value;
		break;
	case HIT_PAGE:
		/* (the clock's tag of towns, and the key chosen on it, put away with its page) */
		a->ck_tag = a->ck_sel = -1;
		if (a->page != ht->value && a->move < 0) {
			/* (2026-12-13) another page is another sheet: pulled
			 * out from under the pile and put on top (pile_move) */
			pile_move(a, ht->value);
		}
		a->hot = -1;
		break;
	case HIT_CCSIDE:
		/* the set as it was made with the lid that side: the panel's five where it puts them; the other
		 * way round, the tower's parts too (2026-12-13: the lid is anywhere along the panel) */
		if (a->now.cc_left != ht->value) {
			a->now.cc_left = ht->value;
			a->now.cc_at_set = 0;   /* (the tower's parts as the set puts them, that side) */
			a->now.cc_at_panel = 0;
		}
		a->now.cc_pat_set = 0;
		break;
	case HIT_CCTOWER_HOME:
		a->now.cc_at_set = 0;
		a->now.cc_at_panel = 0;
		break;
	case HIT_CCPANEL_HOME:
		a->now.cc_pat_set = 0;
		break;
	case HIT_CCSIZES_HOME:
		memset(a->now.cc_scale, 0, sizeof a->now.cc_scale);
		break;
	case HIT_CCSIZE:
		a->now.cc_size = ht->value;
		break;
	case HIT_CCFIN:
		a->now.cc_finish = ht->value;
		break;
	case HIT_CCWOOD:
		a->now.cc_wood = ht->value;
		break;
	/* (2026-12-16) the clock's */
	case HIT_CKKIND:
		if (a->ck_sel >= 0) {
			/* the chosen key made this; where this was, the chosen key's was */
			int *k = a->now.ck_keys, was = k[a->ck_sel];
			for (int i = 0; i < 4; i++) {
				if (k[i] == ht->value) {
					k[i] = was;
				}
			}
			k[a->ck_sel] = ht->value;
		}
		break;
	case HIT_CKCASE:
		a->now.ck_case = ht->value;
		break;
	case HIT_CKDISP:
		a->now.ck_display = ht->value;
		break;
	case HIT_CKHOURS:
		a->now.ck_12h = ht->value != 0;
		break;
	case HIT_CKSEC:
		a->now.ck_seconds = ht->value != 0;
		break;
	case HIT_CKCOLON:
		a->now.ck_colon = ht->value != 0;
		break;
	case HIT_CKTOWNROW:
		a->ck_tag = ht->value;
		a->ck_sel = -1;
		desk_sound_play(DESK_SND_PAPER_SETTLE, 0.5, 0.5, 0.0);
		draw(a);
		return;
	case HIT_CKTOWN:
		if (a->ck_tag >= 0) {
			a->now.ck_town[a->ck_tag] = ht->value;
			a->now.ck_zone[a->ck_tag][0] = '\0';
		}
		a->ck_tag = -1;
		desk_sound_play(DESK_SND_PENCIL_RING, 0.5, 0.6, 0.0);
		draw(a);
		return;
	case HIT_CKTOWNDONE:
		a->ck_tag = -1;
		desk_sound_play(DESK_SND_PAPER_SETTLE, 0.5, 0.5, 0.0);
		draw(a);
		return;
	case HIT_CKHOME: {
		/* the clock as it was made (its twelve or twenty-four hours are the user's, as Shell Settings has them) */
		struct layout *n = &a->now;
		n->ck_case = DESK_CKC_BAKELITE;
		n->ck_display = DESK_CKD_RED;
		memcpy(n->ck_keys, DESK_CKK_MADE, sizeof n->ck_keys);
		n->ck_seconds = n->ck_colon = true;
		for (int i = 0; i < DESK_CK_TOWNS; i++) {
			const char *m = DESK_CK_TOWN_MADE[i];
			n->ck_town[i] = desk_ck_town_index(m, strlen(m));
			n->ck_zone[i][0] = '\0';
		}
		a->ck_sel = -1;
		break;
	}
	case HIT_COVER:
		if (a->sel_book >= 0 && shelf_at(&a->now, a->sel_book) <= N_SHELF) {
			a->now.covers[shelf_at(&a->now, a->sel_book)] = ht->value;
		}
		break;
	case HIT_PUT:
		if (a->sel_place >= 0) {
			/* what is put there: from another place they change places; from the parts the one
			 * there goes back to them; nothing, the place is empty */
			int t = ht->value >= THING_N ? -1 : ht->value, was = a->now.things[a->sel_place];
			for (int i = 0; t >= 0 && i < N_PLACE; i++) {
				if (i != a->sel_place && a->now.things[i] == t) {
					a->now.things[i] = was;
				}
			}
			a->now.things[a->sel_place] = t;
		}
		break;
	case HIT_SIGN:
		a->sign_at = now_s();
		a->sign_dur = sign_duration(a->signer);
		desk_sound_play(DESK_SND_PENCIL_RING, 0.4, 0.9, 0.9);
		/* (the parts list back under the drawing's edge while the ink dries: the set is to be rolled up) */
		if (a->tray_to > 0.0) {
			a->cc_sel = -1;
			tray_go(a, false);
		}
		draw(a);
		return;
	default:
		return;
	}
	desk_sound_play(DESK_SND_PENCIL_TICK, (a->px / (a->w > 0 ? a->w : 1)) * 0.6 - 0.3, 0.7, 0.0);
	draw(a);
}

static void ptr_axis(void *data, struct wl_pointer *p, uint32_t time, uint32_t axis, wl_fixed_t value)
{
	(void)data;
	(void)p;
	(void)time;
	(void)axis;
	(void)value;
}

static const struct wl_pointer_listener ptr_listener = {
	.enter = ptr_enter, .leave = ptr_leave, .motion = ptr_motion, .button = ptr_button, .axis = ptr_axis,
};

static void kbd_keymap(void *data, struct wl_keyboard *k, uint32_t format, int32_t fd, uint32_t size)
{
	(void)k;
	struct app *a = data;
	if (format != WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1) {
		close(fd);
		return;
	}
	char *map = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
	close(fd);
	if (map == MAP_FAILED) {
		return;
	}
	if (!a->xkb) {
		a->xkb = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
	}
	struct xkb_keymap *km = a->xkb ? xkb_keymap_new_from_string(a->xkb, map, XKB_KEYMAP_FORMAT_TEXT_V1,
		XKB_KEYMAP_COMPILE_NO_FLAGS) : NULL;
	munmap(map, size);
	if (!km) {
		return;
	}
	if (a->xkb_state) {
		xkb_state_unref(a->xkb_state);
	}
	if (a->keymap) {
		xkb_keymap_unref(a->keymap);
	}
	a->keymap = km;
	a->xkb_state = xkb_state_new(km);
	if (!a->compose_table) {
		/* (what the dead keys and the compose key make, for words written on a tag: é, ü, ñ) */
		const char *loc = getenv("LC_ALL");
		loc = loc && *loc ? loc : getenv("LC_CTYPE");
		loc = loc && *loc ? loc : getenv("LANG");
		a->compose_table = xkb_compose_table_new_from_locale(a->xkb, loc && *loc ? loc : "C",
			XKB_COMPOSE_COMPILE_NO_FLAGS);
		a->compose = a->compose_table ? xkb_compose_state_new(a->compose_table, XKB_COMPOSE_STATE_NO_FLAGS)
			: NULL;
	}
}

static void kbd_enter(void *data, struct wl_keyboard *k, uint32_t serial, struct wl_surface *s,
	struct wl_array *keys)
{
	(void)data;
	(void)k;
	(void)serial;
	(void)s;
	(void)keys;
}

static void kbd_leave(void *data, struct wl_keyboard *k, uint32_t serial, struct wl_surface *s)
{
	(void)k;
	(void)serial;
	(void)s;
	struct app *a = data;
	a->rep_key = 0;
}

/* a letter before, and after, a place in what is written (UTF-8) */
static size_t utf8_back(const char *s, size_t at)
{
	while (at > 0 && ((unsigned char)s[--at] & 0xc0) == 0x80) {
		;
	}
	return at;
}

static size_t utf8_on(const char *s, size_t at)
{
	if (!s[at]) {
		return at;
	}
	at++;
	while (s[at] && ((unsigned char)s[at] & 0xc0) == 0x80) {
		at++;
	}
	return at;
}

static size_t utf8_letters(const char *s)
{
	size_t n = 0;
	for (; *s; s++) {
		n += ((unsigned char)*s & 0xc0) != 0x80;
	}
	return n;
}

/* the lines a tag has to write on, in order: the word, and the command (a button's, when it runs one), or
 * the two commands (a toggle's) */
static void tag_next(struct app *a, int dir)
{
	int lines[3], n = 0;
	lines[n++] = TAG_WORD;
	if (a->tag >= DESK_CC_CUSTOMS) {
		lines[n++] = TAG_ON;
		lines[n++] = TAG_OFF;
	} else if (a->tag >= 0 && a->now.cc_desk[a->tag] < 0) {
		lines[n++] = TAG_RUN;
	}
	int at = 0;
	while (at < n && lines[at] != a->edit) {
		at++;
	}
	a->edit = lines[((at < n ? at : 0) + dir + n) % n];
	size_t room = 0;
	const char *b = tag_buf(a, a->edit, &room);
	a->caret = b ? strlen(b) : 0;
}

/* A key on the line being written on: true for one that comes again, held. */
static bool tag_key(struct app *a, uint32_t key, xkb_keysym_t sym)
{
	size_t room = 0;
	char *buf = tag_buf(a, a->edit, &room);
	if (!buf) {
		a->edit = TAG_NONE;
		return false;
	}
	size_t len = strlen(buf);
	if (a->caret > len) {
		a->caret = len;
	}
	switch (sym) {
	case XKB_KEY_Escape:
	case XKB_KEY_Return:
	case XKB_KEY_KP_Enter:
		a->edit = TAG_NONE;
		return false;
	case XKB_KEY_Tab:
	case XKB_KEY_ISO_Left_Tab:
		tag_next(a, sym == XKB_KEY_ISO_Left_Tab ? -1 : 1);
		return false;
	case XKB_KEY_BackSpace:
		if (a->caret > 0) {
			size_t p = utf8_back(buf, a->caret);
			memmove(buf + p, buf + a->caret, len - a->caret + 1);
			a->caret = p;
		}
		return true;
	case XKB_KEY_Delete:
	case XKB_KEY_KP_Delete:
		if (a->caret < len) {
			size_t q = utf8_on(buf, a->caret);
			memmove(buf + a->caret, buf + q, len - q + 1);
		}
		return true;
	case XKB_KEY_Left:
	case XKB_KEY_KP_Left:
		a->caret = utf8_back(buf, a->caret);
		return true;
	case XKB_KEY_Right:
	case XKB_KEY_KP_Right:
		a->caret = utf8_on(buf, a->caret);
		return true;
	case XKB_KEY_Home:
	case XKB_KEY_KP_Home:
		a->caret = 0;
		return false;
	case XKB_KEY_End:
	case XKB_KEY_KP_End:
		a->caret = len;
		return false;
	default:
		break;
	}
	if (xkb_state_mod_name_is_active(a->xkb_state, XKB_MOD_NAME_CTRL, XKB_STATE_MODS_EFFECTIVE) > 0) {
		if (sym == XKB_KEY_u || sym == XKB_KEY_U) {
			/* (Ctrl+U, as a shell has it: the line wiped) */
			buf[0] = '\0';
			a->caret = 0;
		}
		return false;
	}
	char u8[16];
	int n = 0;
	if (a->compose) {
		xkb_compose_state_feed(a->compose, sym);
		switch (xkb_compose_state_get_status(a->compose)) {
		case XKB_COMPOSE_COMPOSING:
			return false;
		case XKB_COMPOSE_CANCELLED:
			xkb_compose_state_reset(a->compose);
			return false;
		case XKB_COMPOSE_COMPOSED:
			n = xkb_compose_state_get_utf8(a->compose, u8, sizeof u8);
			xkb_compose_state_reset(a->compose);
			break;
		default:
			break;
		}
	}
	if (n <= 0) {
		n = xkb_state_key_get_utf8(a->xkb_state, key + 8, u8, sizeof u8);
	}
	if (n <= 0 || n >= (int)sizeof u8 || (unsigned char)u8[0] < 0x20 || u8[0] == 0x7f) {
		return false;
	}
	if ((a->edit == TAG_WORD && utf8_letters(buf) >= TAG_WORD_MAX) || len + (size_t)n + 1 > room) {
		return false;   /* (no more room on the line) */
	}
	memmove(buf + a->caret + n, buf + a->caret, len - a->caret + 1);
	memcpy(buf + a->caret, u8, (size_t)n);
	a->caret += (size_t)n;
	return true;
}

static void kbd_key(void *data, struct wl_keyboard *k, uint32_t serial, uint32_t time, uint32_t key,
	uint32_t state)
{
	(void)k;
	(void)serial;
	(void)time;
	struct app *a = data;
	if (state != WL_KEYBOARD_KEY_STATE_PRESSED) {
		if (key == a->rep_key) {
			a->rep_key = 0;
		}
		return;
	}
	if (!a->xkb_state) {
		return;
	}
	xkb_keysym_t sym = xkb_state_key_get_one_sym(a->xkb_state, key + 8);
	if (a->edit) {
		/* the line on a tag being written on has the keys */
		bool again = tag_key(a, key, sym);
		a->rep_key = again ? key : 0;
		a->rep_next = now_s() + (a->rep_delay > 0 ? a->rep_delay : 600) / 1000.0;
		a->caret_at = now_s();
		draw(a);
		return;
	}
	if (sym == XKB_KEY_Escape) {
		/* a tag laid down; the drawer pushed in; taken up, nothing changed */
		if (a->tag >= 0) {
			a->tag = -1;
			draw(a);
		} else if (a->page == 2 && (a->tray_to > 0.5 || a->cc_sel >= 0)) {
			a->cc_sel = -1;
			tray_go(a, false);
			draw(a);
		} else if (a->carry >= 0) {
			/* (one of the four along the back in the hand: back where it was, the others back with it) */
			a->carry = -1;
			draw(a);
		} else {
			take_up(a);
		}
	}
}

static void kbd_modifiers(void *data, struct wl_keyboard *k, uint32_t serial, uint32_t dep, uint32_t lat,
	uint32_t lock, uint32_t group)
{
	(void)k;
	(void)serial;
	struct app *a = data;
	if (a->xkb_state) {
		xkb_state_update_mask(a->xkb_state, dep, lat, lock, 0, 0, group);
	}
}

static void kbd_repeat(void *data, struct wl_keyboard *k, int32_t rate, int32_t delay)
{
	(void)k;
	struct app *a = data;
	a->rep_rate = rate;
	a->rep_delay = delay;
}

static const struct wl_keyboard_listener kbd_listener = {
	.keymap = kbd_keymap, .enter = kbd_enter, .leave = kbd_leave, .key = kbd_key,
	.modifiers = kbd_modifiers, .repeat_info = kbd_repeat,
};

static void seat_caps(void *data, struct wl_seat *seat, uint32_t caps)
{
	struct app *a = data;
	if ((caps & WL_SEAT_CAPABILITY_POINTER) && !a->ptr) {
		a->ptr = wl_seat_get_pointer(seat);
		wl_pointer_add_listener(a->ptr, &ptr_listener, a);
	}
	if ((caps & WL_SEAT_CAPABILITY_KEYBOARD) && !a->kbd) {
		a->kbd = wl_seat_get_keyboard(seat);
		wl_keyboard_add_listener(a->kbd, &kbd_listener, a);
	}
}

static void seat_name(void *data, struct wl_seat *seat, const char *name)
{
	(void)data;
	(void)seat;
	(void)name;
}

static const struct wl_seat_listener seat_listener = { .capabilities = seat_caps, .name = seat_name };

static void wm_ping(void *data, struct xdg_wm_base *wm, uint32_t serial)
{
	(void)data;
	xdg_wm_base_pong(wm, serial);
}

static const struct xdg_wm_base_listener wm_listener = { .ping = wm_ping };

static void xsurf_configure(void *data, struct xdg_surface *xs, uint32_t serial)
{
	struct app *a = data;
	xdg_surface_ack_configure(xs, serial);
	bool first = !a->configured;
	a->configured = true;
	if (first) {
		put_ready(a);   /* (made before it is put down, not in its first frames) */
		a->opened_at = now_s();
	}
	draw(a);
}

static const struct xdg_surface_listener xsurf_listener = { .configure = xsurf_configure };

static void top_configure(void *data, struct xdg_toplevel *t, int32_t w, int32_t h, struct wl_array *states)
{
	(void)t;
	(void)states;
	struct app *a = data;
	if (w > 0 && h > 0) {
		a->w = w;
		a->h = h;
	}
}

static void top_close(void *data, struct xdg_toplevel *t)
{
	(void)t;
	struct app *a = data;
	take_up(a);
}

static void top_bounds(void *data, struct xdg_toplevel *t, int32_t w, int32_t h)
{
	(void)t;
	struct app *a = data;
	/* as big as the desk will take, the sheet's shape */
	if (w > 0 && h > 0 && !a->configured) {
		double s = fmin(w * 0.96 / VW, h * 0.96 / VH);
		a->w = (int)(VW * s);
		a->h = (int)(VH * s);
	}
}

static void top_caps(void *data, struct xdg_toplevel *t, struct wl_array *caps)
{
	(void)data;
	(void)t;
	(void)caps;
}

static const struct xdg_toplevel_listener top_listener = {
	.configure = top_configure, .close = top_close, .configure_bounds = top_bounds,
	.wm_capabilities = top_caps,
};

static void reg_global(void *data, struct wl_registry *reg, uint32_t name, const char *iface, uint32_t ver)
{
	struct app *a = data;
	if (!strcmp(iface, wl_compositor_interface.name)) {
		a->comp = wl_registry_bind(reg, name, &wl_compositor_interface, ver < 4 ? ver : 4);
	} else if (!strcmp(iface, wl_shm_interface.name)) {
		a->shm = wl_registry_bind(reg, name, &wl_shm_interface, 1);
	} else if (!strcmp(iface, xdg_wm_base_interface.name)) {
		a->wm = wl_registry_bind(reg, name, &xdg_wm_base_interface, ver < 5 ? ver : 5);
		xdg_wm_base_add_listener(a->wm, &wm_listener, a);
	} else if (!strcmp(iface, wl_seat_interface.name) && !a->seat) {
		a->seat = wl_registry_bind(reg, name, &wl_seat_interface, 1);
		wl_seat_add_listener(a->seat, &seat_listener, a);
	}
}

static void reg_remove(void *data, struct wl_registry *reg, uint32_t name)
{
	(void)data;
	(void)reg;
	(void)name;
}

static const struct wl_registry_listener reg_listener = { .global = reg_global, .global_remove = reg_remove };

/* What wants the window again with no event to say so: a key held on a tag, and its caret's blink. */
static int app_wait_ms(const struct app *a)
{
	if (!a->edit) {
		return -1;
	}
	double t = now_s(), next = t + 0.25;
	if (a->rep_key) {
		next = fmin(next, a->rep_next);
	}
	int ms = (int)ceil((next - t) * 1000.0);
	return ms < 0 ? 0 : ms;
}

static void app_tick(struct app *a)
{
	if (!a->edit) {
		a->rep_key = 0;
		return;
	}
	double t = now_s();
	if (a->rep_key && t >= a->rep_next && a->xkb_state) {
		xkb_keysym_t sym = xkb_state_key_get_one_sym(a->xkb_state, a->rep_key + 8);
		if (!tag_key(a, a->rep_key, sym)) {
			a->rep_key = 0;
		}
		a->rep_next = t + 1.0 / (a->rep_rate > 0 ? a->rep_rate : 25);
		a->caret_at = t;
		a->dirty = true;
	}
	/* (the caret: drawn again as it comes and goes) */
	static bool shown = true;
	double u = t - a->caret_at;
	bool now = u < 0.6 || fmod(u, 1.0) < 0.5;
	if (now != shown) {
		shown = now;
		a->dirty = true;
	}
}

int main(int argc, char **argv)
{
	desk_compat();
	if (argc > 1 && !strcmp(argv[1], "--version")) {
		printf("%s\n", DESK_RELEASE);
		return 0;
	}
	/* --page room|bookcase|console: opened at that page; --tag custom1 .. custom4, switch1, switch2: at the
	 * Control Panel's, with that one of the user's own's tag up (the desk, for the other button on it) */
	const char *page_arg = NULL, *tag_arg = NULL;
	for (int i = 1; i + 1 < argc; i++) {
		if (!strcmp(argv[i], "--page")) {
			page_arg = argv[++i];
		} else if (!strcmp(argv[i], "--tag")) {
			tag_arg = argv[++i];
		}
	}
	struct app a;
	memset(&a, 0, sizeof a);
	a.hot = -1;
	a.carry = -1;
	a.sel_book = a.carry_book = a.carry_thing = a.sel_place = -1;
	a.cc_sel = a.carry_cc = -1;
	a.ck_sel = a.ck_carry = a.ck_tag = -1;
	a.grow = -1;
	a.drag_drawer = -1;
	a.tag = -1;
	a.rep_rate = 25;
	a.rep_delay = 600;
	{
		/* the name the sheet is signed with (sign_name); DESK_BLUEPRINT_SIGNER another, for trying one */
		char login[64];
		desk_lock_user(login, sizeof login, a.signer, sizeof a.signer);
		const char *try_name = getenv("DESK_BLUEPRINT_SIGNER");
		if (try_name && try_name[0]) {
			snprintf(a.signer, sizeof a.signer, "%s", try_name);
		}
	}
	{
		cairo_surface_t *ms = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 1, 1);
		a.measure = cairo_create(ms);
		cairo_surface_destroy(ms);
	}
	a.w = 1240;
	a.h = (int)(1240 * VH / VW);
	conf_path(a.conf, sizeof a.conf);
	if (!a.conf[0]) {
		fprintf(stderr, "desk-blueprint: no HOME or XDG_CONFIG_HOME\n");
		return 1;
	}
	layout_read(&a);
	char lang[64];
	conf_get(a.conf, "language", lang, sizeof lang);
	desk_lang_set(lang[0] ? desk_lang_parse(lang) : desk_lang_from_locale());
	desk_font_set_region(desk_lang_get());
	tabs_measure(a.measure);
	char snd[32];
	conf_get(a.conf, "sound", snd, sizeof snd);
	desk_sound_set_level(!strcasecmp(snd, "off") ? 0.0 : !strcasecmp(snd, "quiet") ? 0.45 : 1.0);
	desk_sound_init("Blueprint");
	if (page_arg) {
		a.page = !strcmp(page_arg, "bookcase") ? 1 : !strcmp(page_arg, "console") ? 2
			: !strcmp(page_arg, "clock") ? 3 : 0;
	}
	if (tag_arg) {
		bool sw = !strncmp(tag_arg, "switch", 6);
		int k = (sw || !strncmp(tag_arg, "custom", 6)) ? atoi(tag_arg + 6) - 1 : -1;
		if (k >= 0 && k < (sw ? DESK_CC_CUSTOM_SWS : DESK_CC_CUSTOMS)) {
			a.page = 2;
			cc_tag_open(&a, sw ? DESK_CC_CUSTOMS + k : k);
		}
	}
	/* (the pages as a pile of sheets, the one asked for on top, each lying a little its own way) */
	a.move = -1;
	a.blank_page = -1;
	a.lie_seed = (unsigned)getpid() * 2654435761u;
	for (int i = 0, k = 0; i < N_PAGE; i++) {
		if (i != a.page) {
			a.pile[k++] = i;
		}
	}
	a.pile[PILE_TOP] = a.page;
	/* (each lying its own way, over those put down before it: lie_new) */
	for (int i = 0; i < N_PAGE; i++) {
		lie_new(&a, a.pile[i], a.pile, i);
	}
	lies_say(&a, "put down");
	a.dpy = wl_display_connect(NULL);
	if (!a.dpy) {
		fprintf(stderr, "desk-blueprint: no Wayland display to open on\n");
		return 1;
	}
	a.reg = wl_display_get_registry(a.dpy);
	wl_registry_add_listener(a.reg, &reg_listener, &a);
	wl_display_roundtrip(a.dpy);
	if (!a.comp || !a.shm || !a.wm) {
		fprintf(stderr, "desk-blueprint: the compositor lacks what a window needs\n");
		return 1;
	}
	a.surf = wl_compositor_create_surface(a.comp);
	a.xsurf = xdg_wm_base_get_xdg_surface(a.wm, a.surf);
	xdg_surface_add_listener(a.xsurf, &xsurf_listener, &a);
	a.top = xdg_surface_get_toplevel(a.xsurf);
	xdg_toplevel_add_listener(a.top, &top_listener, &a);
	xdg_toplevel_set_app_id(a.top, "desk-blueprint");
	xdg_toplevel_set_title(a.top, TR("Blueprint"));
	wl_surface_commit(a.surf);
	/* (the display's events, and a moment's wait for what comes again by itself: app_wait_ms) */
	int fd = wl_display_get_fd(a.dpy);
	while (!a.closed) {
		bool gone = false;
		while (wl_display_prepare_read(a.dpy) != 0) {
			if (wl_display_dispatch_pending(a.dpy) < 0) {
				gone = true;
				break;
			}
		}
		if (gone) {
			break;
		}
		wl_display_flush(a.dpy);
		struct pollfd pfd = { fd, POLLIN, 0 };
		int r = poll(&pfd, 1, app_wait_ms(&a));
		if (r > 0 && (pfd.revents & POLLIN)) {
			if (wl_display_read_events(a.dpy) < 0) {
				break;
			}
		} else {
			wl_display_cancel_read(a.dpy);
			if ((r < 0 && errno != EINTR) || (r > 0 && (pfd.revents & (POLLHUP | POLLERR)))) {
				break;
			}
		}
		if (wl_display_dispatch_pending(a.dpy) < 0) {
			break;
		}
		app_tick(&a);
		if (a.dirty && !a.frame) {
			draw(&a);
		}
	}
	for (int i = 0; i < 2; i++) {
		buffer_free(&a.buf[i]);
	}
	/* (the pictures it kept) */
	for (int i = 0; i < N_PAGE; i++) {
		pic_drop(&a, i);
		for (int k = 0; k < 2; k++) {
			if (a.shade[i][k]) {
				cairo_surface_destroy(a.shade[i][k]);
			}
		}
	}
	still_drop(&a);
	if (a.bent) {
		cairo_surface_destroy(a.bent);
	}
	if (a.blank) {
		cairo_surface_destroy(a.blank);
	}
	if (a.take_stack) {
		cairo_surface_destroy(a.take_stack);
	}
	if (a.roll_back) {
		cairo_surface_destroy(a.roll_back);
	}
	if (a.roll_band) {
		cairo_surface_destroy(a.roll_band);
	}
	for (int i = 0; i < 6; i++) {
		cairo_surface_t **im = i & 1 ? &g_light[i / 2] : &g_albedo[i / 2];
		if (*im) {
			cairo_surface_destroy(*im);
			*im = NULL;
		}
	}
	cairo_destroy(a.measure);
	if (g_hand_measure) {
		cairo_destroy(g_hand_measure);
		g_hand_measure = NULL;
	}
	if (a.compose) {
		xkb_compose_state_unref(a.compose);
	}
	if (a.compose_table) {
		xkb_compose_table_unref(a.compose_table);
	}
	xdg_toplevel_destroy(a.top);
	xdg_surface_destroy(a.xsurf);
	wl_surface_destroy(a.surf);
	wl_display_disconnect(a.dpy);
	return 0;
}
