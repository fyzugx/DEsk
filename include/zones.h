#ifndef DESK_ZONES_H
#define DESK_ZONES_H

/* The time somewhere else, for the clock's WORLD page (2026-12-16): a zone of the system's own
 * (zoneinfo: $TZDIR, or /usr/share/zoneinfo) read once and kept. The C library keeps only one zone,
 * the process's, and changing it under the other threads is not to be done; this reads the zone's
 * own file instead -- its changes of time, and the rule at its end that goes on after them.
 * For the compositor's own thread. */

#include <stdbool.h>
#include <time.h>

/* At t: how far ahead of UTC the zone is, in seconds, and whether that is its summer time. False if
 * it cannot be read (no such zone, or not a zone file). */
bool desk_zone_offset(const char *zone, time_t t, long *off, bool *dst);
/* How far ahead of UTC the time here is at t (the process's own zone), in seconds. */
long desk_zone_here(time_t t);
/* Let go of the zones read (they are read again as they are next asked for). */
void desk_zones_forget(void);

#endif
