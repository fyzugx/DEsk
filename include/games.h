#ifndef DESK_GAMES_H
#define DESK_GAMES_H

/* The games in the game space (2026-12-11): what is installed, and
 * what the desk knows of each -- how long it has been played, when it was
 * first and last, a note of the player's own.
 *
 * The list is the bookcase's Games (programs filed under Game by their own
 * Categories: Lutris' and Heroic's games, and Steam's when it was asked to
 * make them a shortcut), Steam's library (its manifests), Heroic's (the
 * Epic and GOG games it has installed), and programs put in the game space
 * by hand (2026-12-12),
 * each game once. Each is from somewhere (where it came from: its case and
 * its band say so) and on a shelf (where it came from, unless the player
 * put it on one of their own). What the desk knows is kept
 * in $XDG_DATA_HOME/desk/games, one game a line; Steam's own count of the
 * hours is taken for a Steam game when it has more. Nothing here draws or
 * touches the scene. */

#include <stdbool.h>
#include <stddef.h>
#include <sys/types.h>
#include <time.h>

#define DESK_GAMES_MAX 240

/* where a game is from */
enum desk_game_from {
	DESK_GAME_DESK,        /* a program on this computer (its own or put here by hand) */
	DESK_GAME_STEAM,
	DESK_GAME_EPIC,        /* through Heroic (Legendary) */
	DESK_GAME_GOG,         /* through Heroic */
	DESK_GAME_LUTRIS,
	DESK_GAME_FROMS
};

struct desk_game {
	char id[112];          /* "steam:1145360", "epic:Fortnite", "gog:1207658924", or the desktop file id */
	char name[128];
	char app[112];         /* its desktop file id, if it has one */
	char steam[16];        /* Steam's number for it, if it is Steam's */
	enum desk_game_from from;
	char heroic[112];      /* Heroic's name of it ("legendary" or "gog", a tab, its appName), if Heroic's */
	char shelf[48];        /* the shelf the player put it on, or "" (the one for where it is from) */
	bool added;            /* put in the game space by hand */
	char cover[512];       /* a picture of its cover (Steam's, tall: PNG or JPEG), or "" */
	char icon[512];        /* a PNG of its icon, or "" */
	char logo[512];        /* Steam's logo of it (a PNG with no ground), or "" */
	double r, g, b;        /* its colour: the icon's, or one made from its name */
	long played;           /* seconds played */
	time_t first, last;    /* first and last played; 0 if never */
	char note[480];        /* the player's own, as written */
};

/* The games, the one played last first, then by name. The array is the
 * caller's to free. Reads the disk: a few milliseconds for a big library;
 * call it when the game space is turned to, not every frame. */
int desk_games_list(struct desk_game **out);

/* What the desk knows, kept. */
void desk_games_note_set(const char *id, const char *note);
void desk_games_played(const char *id, long seconds, time_t now);
/* the shelf a game is on: a name of the player's own, or "" (where it is from) */
void desk_games_shelf_set(const char *id, const char *shelf);
/* A program (its desktop file id) put in the game space by hand, or taken
 * out of it again (only what was put there by hand). */
bool desk_games_add(const char *app_id);
void desk_games_remove(const char *id);

/* Where it is from, as its band says it: "STEAM", "EPIC", "GOG", "LUTRIS",
 * "DEsk" (not translated: printed on the case). */
const char *desk_games_from_name(enum desk_game_from from);
/* The shelf it is on, as its label says it: the player's own, or where it
 * is from (the band's word, but "Steam", "Epic"... in the reader's language
 * for the desk's own: "This computer"). */
const char *desk_games_shelf_name(const struct desk_game *g);

/* Starts it: its desktop file if it has one, else Steam with its number.
 * The process started, or -1. */
pid_t desk_games_run(const struct desk_game *g);

/* "42 h 10 min", "25 min", "Not yet" (translated) */
void desk_games_hours(long seconds, char *buf, size_t n);
/* "Yesterday, 23:40", "14 March 2026", "Never" (translated) */
void desk_games_when(time_t t, time_t now, char *buf, size_t n);

#endif
