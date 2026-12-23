/* zones.c against the C library: every town the clock's WORLD page offers (clock-parts.h), and a few
 * zones with odd rules, every three hours (and either side of every change) from 1990 to 2060. The C
 * library may change the process's zone (TZ) here: this has one thread. */

#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "clock-parts.h"
#include "zones.h"

static int g_bad;

static void check(const char *zone, time_t t)
{
	long off;
	bool dst;
	if (!desk_zone_offset(zone, t, &off, &dst)) {
		if (g_bad++ < 20) {
			fprintf(stderr, "%s: not read\n", zone);
		}
		return;
	}
	struct tm tm;
	localtime_r(&t, &tm);
	if (tm.tm_gmtoff != off || (tm.tm_isdst > 0) != dst) {
		if (g_bad++ < 20) {
			fprintf(stderr, "%s at %lld: %ld%s, the C library says %ld%s\n", zone, (long long)t, off,
				dst ? " (summer)" : "", (long)tm.tm_gmtoff, tm.tm_isdst > 0 ? " (summer)" : "");
		}
	}
}

static void zone_check(const char *zone)
{
	setenv("TZ", zone, 1);
	tzset();
	const time_t from = 631152000;   /* 1990 */
	const time_t to = 2840140800;    /* 2060 */
	long prev = 0;
	bool prev_dst = false, first = true;
	for (time_t t = from; t < to; t += 3 * 3600) {
		check(zone, t);
		struct tm tm;
		localtime_r(&t, &tm);
		if (!first && (tm.tm_gmtoff != prev || (tm.tm_isdst > 0) != prev_dst)) {
			/* a change in the last three hours: find it to the second, and look either side of it */
			time_t lo = t - 3 * 3600, hi = t;
			while (hi - lo > 1) {
				time_t mid = lo + (hi - lo) / 2;
				struct tm m;
				localtime_r(&mid, &m);
				if (m.tm_gmtoff == prev && (m.tm_isdst > 0) == prev_dst) {
					lo = mid;
				} else {
					hi = mid;
				}
			}
			check(zone, lo);
			check(zone, hi);
			check(zone, hi + 1);
		}
		prev = tm.tm_gmtoff;
		prev_dst = tm.tm_isdst > 0;
		first = false;
	}
}

int main(void)
{
	for (int i = 0; i < DESK_CK_TOWN_COUNT; i++) {
		zone_check(DESK_CK_TOWN[i].zone);
	}
	/* the odd ones: summer time that is behind the rest of the year (Dublin), a change at 26 o'clock
	 * (Jerusalem), at -1 o'clock (Nuuk), half an hour's summer (Lord Howe), the quarter hours
	 * (Kathmandu, Chatham), and a zone with nothing after its list */
	static const char *const ODD[] = { "Europe/Dublin", "Asia/Jerusalem", "America/Nuuk",
		"Australia/Lord_Howe", "Asia/Kathmandu", "Pacific/Chatham", "America/Santiago", "Africa/Casablanca",
		"Pacific/Apia", "America/Havana", "Asia/Tehran", "Australia/Adelaide" };
	for (size_t i = 0; i < sizeof ODD / sizeof ODD[0]; i++) {
		zone_check(ODD[i]);
	}
	/* one that is not a zone */
	long off;
	bool dst;
	if (desk_zone_offset("Nowhere/Atlantis", 0, &off, &dst) || desk_zone_offset("../../etc/passwd", 0, &off, &dst)) {
		fprintf(stderr, "read a zone that is not one\n");
		g_bad++;
	}
	/* towns as shell.conf says them */
	char name[32], zone[96];
	if (!desk_ck_town("new_york", 8, name, sizeof name, zone, sizeof zone) || strcmp(name, "NEW YORK")
		|| strcmp(zone, "America/New_York")) {
		fprintf(stderr, "new_york: %s %s\n", name, zone);
		g_bad++;
	}
	if (!desk_ck_town("America/Port_of_Spain", 21, name, sizeof name, zone, sizeof zone)
		|| strcmp(name, "PORT OF SPAIN")) {
		fprintf(stderr, "Port_of_Spain: %s\n", name);
		g_bad++;
	}
	if (desk_ck_town("atlantis", 8, name, sizeof name, zone, sizeof zone)
		|| desk_ck_town("../x/y", 6, name, sizeof name, zone, sizeof zone)) {
		fprintf(stderr, "took a town that is not one\n");
		g_bad++;
	}
	int keys[4];
	if (!desk_ck_keys_parse("clock day media pc", keys) || !desk_ck_keys_made(keys)
		|| !desk_ck_keys_parse(" world, timer clock  day ", keys) || keys[0] != DESK_CKK_WORLD
		|| keys[3] != DESK_CKK_DAY || desk_ck_keys_parse("clock clock day pc", keys)
		|| desk_ck_keys_parse("clock day pc", keys) || desk_ck_keys_parse("clock day pc media world", keys)
		|| !desk_ck_keys_made(keys)) {
		fprintf(stderr, "clock_keys read wrongly\n");
		g_bad++;
	}
	desk_zones_forget();
	if (g_bad) {
		fprintf(stderr, "%d wrong\n", g_bad);
		return 1;
	}
	printf("zones: all agree\n");
	return 0;
}
