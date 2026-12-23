#pragma once

#include <stdbool.h>

struct wl_event_loop;

/* A newer DEsk, looked for once a day (update.c): desk-update (scripts/)
 * asked "check" on a thread of its own, five minutes after the desk is up
 * and then a day after the last time, when Shell Settings' update_check is
 * on -- and at once, whatever the switch, when Shell Settings' Look now asks
 * (desk_update_look_now). It reads the list of releases on GitHub and
 * nothing else is sent. What it found is kept in $XDG_STATE_HOME/desk/update,
 * where Shell Settings reads it too.
 *
 * A newer DEsk is told in a letter -- found(), on the compositor's loop,
 * which posts it with Update (desk-update "install" in a terminal) and the
 * release's page: when it is found, and again five minutes into each login
 * while it is still newer than this DEsk (the
 * letters are not kept from one login to the next). What Look now finds
 * is always told: a newer one by found(), the rest by answered().
 *
 * For the tests: DESK_UPDATE_HELPER (desk-update elsewhere),
 * DESK_UPDATE_FIRST_S (instead of five minutes), and desk-update's own
 * DESK_UPDATE_API and the rest, passed on to it. */

struct desk_update_news {
	char version[32];     /* 0.3.1 */
	char tag[48];         /* v0.3.1 */
	char name[96];        /* DEsk v0.3.1 (BETA) */
	char page[256];       /* the release's page */
	char notes[480];      /* the start of its notes, on one line */
	bool can_install;     /* its archive and the archive's SHA-256 are both there */
};

/* how a look ended: desk-update check's answer */
enum {
	DESK_UPDATE_FOUND = 0,          /* a newer one (the news) */
	DESK_UPDATE_NONE = 1,           /* this is the newest */
	DESK_UPDATE_FAILED = 2,         /* github.com not reached, or no answer from it */
	DESK_UPDATE_NOT_INSTALLER = 3,  /* not put in by its installer: nothing to do here */
};

/* version is this desk's (DESK_VERSION) */
void desk_update_init(struct wl_event_loop *loop, const char *version,
	void (*found)(const struct desk_update_news *news, void *data),
	void (*answered)(int result, void *data), void *data);
/* Shell Settings' update_check */
void desk_update_set(bool on);
/* once a second: look again if it is time, and tell again what is kept */
void desk_update_tick(void);
/* Shell Settings' Look now: a look at once (or the one going on told when it ends) */
void desk_update_look_now(void);
/* the newest newer one known (for the letter's buttons and Shell Settings'); false if none */
bool desk_update_last(struct desk_update_news *news);
/* desk-update's path, to run it with "install" */
const char *desk_update_helper(void);
/* "0.3.1" newer than "0.3.0" (numbers, a.b[.c]) */
bool desk_update_newer(const char *a, const char *b);
