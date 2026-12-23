#ifndef DESK_REST_H
#define DESK_REST_H

struct wl_event_loop;

/* Borrowed programs that keep themselves running, out of sight, once their window is closed (GNOME's
 * Software, for its updates): asked to quit when the last of their windows has gone and nothing is
 * being installed (rest.c). wm.c says when a window of a program comes and when the last one goes,
 * by its app_id; those of programs it does not know are let be. */
void desk_rest_init(struct wl_event_loop *loop);
void desk_rest_came(const char *app_id);
void desk_rest_went(const char *app_id);

#endif
