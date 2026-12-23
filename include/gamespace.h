#ifndef DESK_GAMESPACE_H
#define DESK_GAMESPACE_H

/* The game space, drawn (src/gamespace.c): the wall to the right of the
 * desk the eye turns to from the bookcase (2026-12-11) -- a TV in
 * the middle, a low bookcase under it with the games standing in it like
 * packages, a console beside the TV, a clock on the wall.
 *
 * The wall is a picture rendered ahead in Blender (art/gamespace) from the
 * bookcase's eye, turned; the desk lays it over the screen and puts on it
 * what changes: the games' cases, the hands of the clock, the console's
 * light, what the TV shows, a case taken out and opened, its disc. All of
 * it in the screen's own pixels at every level of graphics where it is
 * words. Nothing here keeps a window or touches the scene: wm.c does. */

#include <cairo.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#include "games.h"

enum desk_gs_tv { DESK_GS_TV_FLAT, DESK_GS_TV_TUBE, DESK_GS_TV_CABINET, DESK_GS_TV_LOOKS };

/* shell.conf games_tv: flat, tube or cabinet */
enum desk_gs_tv desk_gs_tv_parse(const char *s);

/* Its pictures are there (read the first time it is asked). Without them
 * the bookcase has no GAMES plate, and nothing else changes. */
bool desk_gs_ready(void);

/* Whether there is a game space to go to (its pictures are installed), without reading them; and the
 * room's pictures read on a thread of their own from now, for desk_gs_ready to take (2026-12-19: read
 * on the desk's thread, the first opening of the bookcase stopped a third of a second). */
bool desk_gs_present(void);
void desk_gs_read_ahead(void);
/* The boards' words painted ahead of the turn to the room: one a call, false once all are. */
bool desk_gs_warm(void);

/* The TV look the wall is drawn and handled for: each has its own board
 * under it, and the cases, the stand and the console are where it has
 * them. The drawing given the TV sets it as well. */
void desk_gs_set_look(int tv);

/* Where the board back to ALL APPS hangs on that wall (2026-12-13): left of the TV, high (as made); lower on the left, beside the first case
 * on the board; or lower on the right, under the clock. shell.conf games_sign. */
enum { DESK_GS_SIGN_LEFT, DESK_GS_SIGN_LOWER_LEFT, DESK_GS_SIGN_LOWER_RIGHT, DESK_GS_SIGN_PLACES };
int desk_gs_sign_parse(const char *s);
const char *desk_gs_sign_name(int place);
void desk_gs_set_sign_place(int place);

/* The wall as a screen w x h shows it, once turned to: the picture, the TV
 * chosen, the games in their places (the first n of games, as many as there
 * are places), the one shown face out. Drawn the same until one of those
 * changes; the caller keeps it. */
void desk_gs_draw_wall(cairo_t *cr, int w, int h, const struct desk_game *games, int n, int tv);

/* The wall as the turn to it is drawn from (desk_gs_turn): the same, with
 * the clock and the console's light, but more of it round what the screen
 * shows at the end, for the eye on its way and the spring's swing past. */
void desk_gs_draw_turn_wall(cairo_t *cr, int w, int h, const struct desk_game *games, int n, int tv, time_t now);

/* What changes on it, each over the wall. */
void desk_gs_draw_clock(cairo_t *cr, int w, int h, time_t now);
/* the console's light: 0 waiting (amber), 1 a game in it (green) */
void desk_gs_draw_light(cairo_t *cr, int w, int h, int lit);
/* the TV's screen: off (a little light on the glass when the hand is on
 * it), or a game's own card as it starts */
void desk_gs_draw_screen(cairo_t *cr, int w, int h, int tv, const struct desk_game *g, double on, bool hot);
/* the case under the hand, a little out of its place, and its name */
void desk_gs_draw_hover(cairo_t *cr, int w, int h, const struct desk_game *games, int slot, double out);

/* Where the hand is: the case's place (0..), or -1; the TV; the plate
 * back to the bookcase. */
int desk_gs_slot_at(int w, int h, int n, double x, double y);
bool desk_gs_tv_at(int w, int h, int tv, double x, double y);
bool desk_gs_plate_at(int w, int h, double x, double y);
void desk_gs_draw_plate(cairo_t *cr, int w, int h, bool hot);

/* A case taken out and opened like a book, t 0 (in its place) .. 1 (open in
 * front of the eye): the card of what the desk knows on the left, the note
 * (note_caret >= 0: being written, the caret after that many bytes), the
 * disc on the right (disc 1 there, 0 taken). */
void desk_gs_draw_case(cairo_t *cr, int w, int h, const struct desk_game *g, int slot, double t,
	double disc, bool disc_hot, const char *note, int note_caret, double low, const char *shelf_text,
	int shelf_caret);
bool desk_gs_disc_at(int w, int h, double x, double y);
/* on the card's shelf row (1: the shelf, to change it) or its "take off the
 * shelf" (2: only for one put here by hand); 0 neither */
int desk_gs_shelf_at(int w, int h, bool added, double x, double y);

/* Putting a program in the game space by hand (2026-12-12): a plate on the board over the right bay, and a sheet of the
 * programs on this computer to choose from. state: 0 not in the game
 * space, 1 in it by itself (filed under Game, Steam's...), 2 put here by hand. */
struct desk_gs_pick {
	const char *name;
	const char *icon;      /* a PNG, or "" */
	int state;
};
bool desk_gs_add_plate_at(int w, int h, double x, double y);
void desk_gs_draw_add_plate(cairo_t *cr, int w, int h, bool hot);

/* The boards (2026-12-13; the brass plates above when their pictures are not there):
 * desk_gs_signs says whether they are. The way back to ALL APPS hung on the wall left of the
 * TV: the box it takes swinging, whether a point is on it, drawn swung over by swing radians
 * (+ clockwise). The way here from the bookcase, for draw.c, hung on the wall beside it: what it
 * takes round its nail, in board widths (x0, y0, x1, y1, down the wall positive), and drawn hung
 * from (nx, ny) on the screen in the wall's own slant -- across and down, where a board width
 * across the wall and one down it go on the screen -- in the light that wall has there (tint, each
 * channel against the light the game space's own wall has round its board). The board leant in a
 * bay after the last game, to put one in (placed by the wall's drawing): its box, a point on it,
 * drawn tipped up by lift (0..1). */
bool desk_gs_signs(void);
bool desk_gs_sign_box(int w, int h, double b[4]);
bool desk_gs_sign_at(int w, int h, double x, double y);
void desk_gs_draw_sign(cairo_t *cr, int w, int h, double swing, bool hot);
void desk_gs_games_sign_extent(double e[4]);
void desk_gs_draw_games_sign(cairo_t *cr, double nx, double ny, const double across[2],
	const double down[2], double swing, bool hot, const double tint[3]);
bool desk_gs_board_box(int w, int h, double b[4]);
bool desk_gs_board_at(int w, int h, double x, double y);
void desk_gs_draw_board(cairo_t *cr, int w, int h, double lift, bool hot);
void desk_gs_draw_pick(cairo_t *cr, int w, int h, const struct desk_gs_pick *items, int n, int scroll, int hover);
/* the row of the sheet under the hand (-1: on the sheet but no row, -2:
 * off the sheet); how many rows the sheet shows */
int desk_gs_pick_at(int w, int h, int n, int scroll, double x, double y);
int desk_gs_pick_rows(int w, int h);
bool desk_gs_note_at(int w, int h, double x, double y);
bool desk_gs_case_at(int w, int h, double x, double y);

/* The disc taken out of the open case and into the console, t seconds from
 * the click (2026-12-12): taken up, the eye going up to the console,
 * laid flat on its slot and pushed in at DESK_GS_FLY_IN_S (the game is
 * started then), the eye back where it was by DESK_GS_FLY_S. The disc
 * alone (over the case); desk_gs_draw_fly_view is the room behind it, the
 * view going up to the console and back; desk_gs_fly_low how far the case
 * is lowered out of sight then (desk_gs_draw_case's low). */
#define DESK_GS_FLY_IN_S 1.95
#define DESK_GS_FLY_S 2.85
void desk_gs_draw_flight(cairo_t *cr, int w, int h, const struct desk_game *g, double t);
void desk_gs_draw_fly_view(cairo_t *cr, int w, int h, const struct desk_game *games, int n, int tv,
	const struct desk_game *g, int slot, double t);
double desk_gs_fly_low(double t);

/* Into the TV, t 0 (the wall) .. 1 (its screen is the screen): the wall
 * drawn round the screen as the eye goes in, and on the screen the game's
 * card. */
void desk_gs_draw_into(cairo_t *cr, int w, int h, int tv, const struct desk_game *g,
	cairo_surface_t *wall, double t);
/* Over a game that has the screen: slips for letters that came, at the top
 * right of its screen (w x h), alpha how far each has come or gone. */
struct desk_gs_slip {
	const char *from;
	const char *text;
	double alpha;
};
void desk_gs_draw_slips(cairo_t *cr, int w, int h, const struct desk_gs_slip *s, int n);

/* The game's last picture as the eye stepped out of the TV (a reference
 * is taken; NULL: none): the TV shows it dim with the game's logo over it
 * while it is there, and as the eye goes back in. */
void desk_gs_set_snapshot(cairo_surface_t *s);

/* the TV's screen in the screen's pixels at t (for laying a window on it) */
void desk_gs_screen_quad(int w, int h, int tv, double t, double q[4][2]);

/* The turn from the bookcase to the wall: drawn into dst (any size, the
 * shape of the screen) from the bookcase as the screen shows it (shelf, with
 * the camera it was taken through) and the wall as the screen shows it at
 * the end (wall). turn says how far round the eye has turned and walk how
 * far it has come from the bookcase's eye to the wall's, which stands square
 * in front of it, lower (2026-12-12): each 0 at the
 * bookcase, 1 at the wall, and a little past either end as the spring
 * settles (desk_gs_turn_curve). Where neither picture reaches, the room: the
 * back wall, the corner, the floor. Blurred across as fast as it turns. */
struct desk_gs_cam {
	double eye[3], ww[3], uu[3], vv[3];
	double fov_x, fov_y;   /* as the screen shows it: the frame's width and
	                        * height a unit in front of the eye */
	double off_x, off_y;   /* and where its middle is off the camera's axis,
	                        * in the same measure (the wall's frame is cut
	                        * off the middle of its picture) */
	double back_z;         /* the back wall the bookcase stands against */
};
void desk_gs_turn(cairo_surface_t *dst, double turn, double walk, const struct desk_gs_cam *shelf,
	cairo_surface_t *shelf_pic, cairo_surface_t *wall);

/* How the turn moves (2026-12-12): s seconds after it sets off, how far it has come,
 * 0 .. 1 -- slow to start, gathering speed, then caught by a spring that
 * carries it a little past and back (bounce 1 the desk's camera_bounce
 * normal, 0 off: no further than 1). DESK_GS_TURN_S: when it has settled. */
#define DESK_GS_TURN_S 1.85
double desk_gs_turn_curve(double s, double bounce);

/* Blurred across: what a turn this fast smears (radius in pixels of dst). */
void desk_gs_blur_across(cairo_surface_t *dst, int radius);

/* A brass plate like the desk's own (CONTROL PANEL, ALL APPS): engraved,
 * a screw at each end. */
void desk_gs_brass(cairo_t *cr, double x, double y, double w, double h, const char *label, bool hot);

/* The camera the wall is seen through on a screen w x h, from the eye of
 * the bookcase given (the turn's end). */
void desk_gs_wall_cam(int w, int h, const struct desk_gs_cam *shelf, struct desk_gs_cam *out);

#endif
