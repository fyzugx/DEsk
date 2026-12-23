/* Controllers: the button in the middle of a pad (PS, Xbox, Home, Guide -- evdev's BTN_MODE)
 * as the game space's key, as Super+G is (2026-12-13). src/pads.c. */
#ifndef DESK_PADS_H
#define DESK_PADS_H

#include <stdbool.h>
#include <wayland-server-core.h>

/* Look for pads now and as they are plugged in; home(data) when one's middle button is
 * pressed. False if there is no /dev/input to watch (the desk goes on without). */
bool desk_pads_init(struct wl_event_loop *loop, void (*home)(void *data), void *data);
void desk_pads_finish(void);
/* how many pads are open now */
int desk_pads_count(void);

#endif
