#ifndef DESK_CLOCK_PARTS_H
#define DESK_CLOCK_PARTS_H

/* The clock at the back of the desk, put together as you like (2026-12-16).
 *
 * What it is made of -- its case, and the light its display is lit with -- what its four keys are, and
 * which towns the WORLD page keeps the time of: as shell.conf names them (clock_case, clock_display,
 * clock_keys, clock_world) and as the desk (draw.c, wm.c) and the blueprint read them, so the two agree.
 * Header only. */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

/* ---- the keys: what each of the four turns up ---- */
enum {
	DESK_CKK_CLOCK = 0,   /* the time (and where the others go back to) */
	DESK_CKK_DAY,         /* the date */
	DESK_CKK_MEDIA,       /* what is playing */
	DESK_CKK_PC,          /* the machine */
	DESK_CKK_WORLD,       /* the time in three towns elsewhere */
	DESK_CKK_TIMER,       /* a kitchen timer */
	DESK_CKK_ALARM,       /* an alarm, every day at the time it is set for */
	DESK_CKK_COUNT,
};
static const char *const DESK_CKK_NAMES[DESK_CKK_COUNT] = { "clock", "day", "media", "pc", "world", "timer",
	"alarm" };
/* what is printed on each (i18n: the clock's own words) */
static const char *const DESK_CKK_WORDS[DESK_CKK_COUNT] = { "clock|CLOCK", "clock|DAY", "clock|MEDIA",
	"clock|PC", "clock|WORLD", "clock|TIMER", "clock|ALARM" };
/* the four as made, row by row from the top left */
static const int DESK_CKK_MADE[4] = { DESK_CKK_CLOCK, DESK_CKK_DAY, DESK_CKK_MEDIA, DESK_CKK_PC };

/* "clock day media pc": four of them, each once. False, and keys as made, otherwise. */
static inline bool desk_ck_keys_parse(const char *s, int keys[4])
{
	int got[4], n = 0;
	unsigned seen = 0;
	while (s && *s && n <= 4) {
		while (*s == ' ' || *s == '\t' || *s == ',') {
			s++;
		}
		if (!*s) {
			break;
		}
		size_t len = strcspn(s, " \t,");
		int k = -1;
		for (int i = 0; i < DESK_CKK_COUNT; i++) {
			if (strlen(DESK_CKK_NAMES[i]) == len && !strncasecmp(s, DESK_CKK_NAMES[i], len)) {
				k = i;
			}
		}
		if (k < 0 || (seen >> k) & 1u || n == 4) {
			n = -1;
			break;
		}
		seen |= 1u << k;
		got[n++] = k;
		s += len;
	}
	if (n != 4) {
		memcpy(keys, DESK_CKK_MADE, sizeof DESK_CKK_MADE);
		return false;
	}
	memcpy(keys, got, sizeof got);
	return true;
}

static inline bool desk_ck_keys_made(const int keys[4])
{
	return !memcmp(keys, DESK_CKK_MADE, sizeof DESK_CKK_MADE);
}

/* ---- the light its display is lit with ---- */
enum {
	DESK_CKD_RED = 0,   /* red LEDs behind smoked glass, as made */
	DESK_CKD_AMBER,
	DESK_CKD_GREEN,
	DESK_CKD_BLUE,
	DESK_CKD_VFD,       /* a vacuum fluorescent display: blue-green, the grid over it, the filaments */
	DESK_CKD_COUNT,
};
static const char *const DESK_CKD_NAMES[DESK_CKD_COUNT] = { "red", "amber", "green", "blue", "vfd" };
static const char *const DESK_CKD_WORDS[DESK_CKD_COUNT] = { "Red LED", "Amber LED", "Green LED", "Blue LED",
	"Fluorescent" };
/* each one's light, lit (draw.c's, and the blueprint's swatches) */
static const double DESK_CKD_RGB[DESK_CKD_COUNT][3] = {
	{ 1.00, 0.22, 0.11 }, { 1.00, 0.60, 0.12 }, { 0.40, 1.00, 0.28 }, { 0.30, 0.56, 1.00 },
	{ 0.44, 1.00, 0.86 },
};

/* ---- what its case is made of ---- */
enum {
	DESK_CKC_BAKELITE = 0,   /* as made: nearly black, marbled brown, rubbed back at the arrises */
	DESK_CKC_TEAK,           /* oiled teak, the grain along its length */
	DESK_CKC_ALUMINIUM,      /* brushed aluminium, clear anodised, the arrises cut bright */
	DESK_CKC_IVORY,          /* ivory plastic gone a little yellow, as an old one has */
	DESK_CKC_COUNT,
};
static const char *const DESK_CKC_NAMES[DESK_CKC_COUNT] = { "bakelite", "teak", "aluminium", "ivory" };
static const char *const DESK_CKC_WORDS[DESK_CKC_COUNT] = { "Bakelite", "Teak", "Aluminium", "Ivory" };
/* (the blueprint's swatches) */
static const double DESK_CKC_RGB[DESK_CKC_COUNT][3] = {
	{ 0.07, 0.055, 0.045 }, { 0.52, 0.29, 0.13 }, { 0.76, 0.77, 0.78 }, { 0.90, 0.85, 0.72 },
};

static inline int desk_ck_name(const char *s, const char *const *names, int n, int def)
{
	for (int i = 0; s && i < n; i++) {
		if (!strcasecmp(s, names[i])) {
			return i;
		}
	}
	/* (the other spelling) */
	if (s && names == DESK_CKC_NAMES && !strcasecmp(s, "aluminum")) {
		return DESK_CKC_ALUMINIUM;
	}
	return def;
}

/* ---- the towns the WORLD page keeps the time of ----
 *
 * Three, each a town of this list (what shell.conf says, clock_world = new_york london tokyo) or a zone
 * of the system's own (America/Halifax: its last part, in capitals, the name shown). The list goes
 * round the world, west to east, a town to most hours. */
#define DESK_CK_TOWNS 3
struct desk_ck_town {
	const char *key;    /* as shell.conf says it */
	const char *name;   /* as the display shows it: the letters its dots can make */
	const char *zone;   /* the system's zone (zoneinfo) */
};
static const struct desk_ck_town DESK_CK_TOWN[] = {
	{ "honolulu", "HONOLULU", "Pacific/Honolulu" },
	{ "anchorage", "ANCHORAGE", "America/Anchorage" },
	{ "los_angeles", "LOS ANGELES", "America/Los_Angeles" },
	{ "denver", "DENVER", "America/Denver" },
	{ "chicago", "CHICAGO", "America/Chicago" },
	{ "mexico_city", "MEXICO CITY", "America/Mexico_City" },
	{ "toronto", "TORONTO", "America/Toronto" },
	{ "new_york", "NEW YORK", "America/New_York" },
	{ "sao_paulo", "SAO PAULO", "America/Sao_Paulo" },
	{ "buenos_aires", "BUENOS AIRES", "America/Argentina/Buenos_Aires" },
	{ "reykjavik", "REYKJAVIK", "Atlantic/Reykjavik" },
	{ "utc", "UTC", "Etc/UTC" },
	{ "london", "LONDON", "Europe/London" },
	{ "lagos", "LAGOS", "Africa/Lagos" },
	{ "paris", "PARIS", "Europe/Paris" },
	{ "madrid", "MADRID", "Europe/Madrid" },
	{ "berlin", "BERLIN", "Europe/Berlin" },
	{ "rome", "ROME", "Europe/Rome" },
	{ "stockholm", "STOCKHOLM", "Europe/Stockholm" },
	{ "johannesburg", "JOHANNESBURG", "Africa/Johannesburg" },
	{ "cairo", "CAIRO", "Africa/Cairo" },
	{ "athens", "ATHENS", "Europe/Athens" },
	{ "istanbul", "ISTANBUL", "Europe/Istanbul" },
	{ "nairobi", "NAIROBI", "Africa/Nairobi" },
	{ "moscow", "MOSCOW", "Europe/Moscow" },
	{ "dubai", "DUBAI", "Asia/Dubai" },
	{ "karachi", "KARACHI", "Asia/Karachi" },
	{ "delhi", "DELHI", "Asia/Kolkata" },
	{ "dhaka", "DHAKA", "Asia/Dhaka" },
	{ "bangkok", "BANGKOK", "Asia/Bangkok" },
	{ "jakarta", "JAKARTA", "Asia/Jakarta" },
	{ "singapore", "SINGAPORE", "Asia/Singapore" },
	{ "hong_kong", "HONG KONG", "Asia/Hong_Kong" },
	{ "shanghai", "SHANGHAI", "Asia/Shanghai" },
	{ "taipei", "TAIPEI", "Asia/Taipei" },
	{ "seoul", "SEOUL", "Asia/Seoul" },
	{ "tokyo", "TOKYO", "Asia/Tokyo" },
	{ "sydney", "SYDNEY", "Australia/Sydney" },
	{ "auckland", "AUCKLAND", "Pacific/Auckland" },
};
#define DESK_CK_TOWN_COUNT ((int)(sizeof DESK_CK_TOWN / sizeof DESK_CK_TOWN[0]))
/* the three as made: the time across the Atlantic and the Pacific */
static const char *const DESK_CK_TOWN_MADE[DESK_CK_TOWNS] = { "new_york", "london", "tokyo" };

/* One town as shell.conf says it, into the name to show and its zone: one of the list, or a zone of the
 * system's own. False for neither (a word that is not a town and has no slash). */
static inline bool desk_ck_town(const char *s, size_t len, char *name, size_t name_n, char *zone, size_t zone_n)
{
	if (!s || !len || !name_n || !zone_n) {
		return false;
	}
	for (int i = 0; i < DESK_CK_TOWN_COUNT; i++) {
		if (strlen(DESK_CK_TOWN[i].key) == len && !strncasecmp(s, DESK_CK_TOWN[i].key, len)) {
			snprintf(name, name_n, "%s", DESK_CK_TOWN[i].name);
			snprintf(zone, zone_n, "%s", DESK_CK_TOWN[i].zone);
			return true;
		}
	}
	if (!memchr(s, '/', len) || len >= zone_n || s[0] == '/') {
		return false;
	}
	/* (a zone, not a way out of the zones' folder) */
	for (size_t k = 0; k + 1 < len; k++) {
		if (s[k] == '.' && s[k + 1] == '.') {
			return false;
		}
	}
	memcpy(zone, s, len);
	zone[len] = '\0';
	/* its last part, in capitals, the underscores spaces */
	const char *last = strrchr(zone, '/') + 1;
	size_t k = 0;
	for (; last[k] && k + 1 < name_n && k < 14; k++) {
		char c = last[k];
		name[k] = c == '_' ? ' ' : (c >= 'a' && c <= 'z' ? (char)(c - 'a' + 'A') : c);
	}
	name[k] = '\0';
	return true;
}

/* the list's place of a town as shell.conf says it, or -1 (a zone of the system's own) */
static inline int desk_ck_town_index(const char *s, size_t len)
{
	for (int i = 0; s && i < DESK_CK_TOWN_COUNT; i++) {
		if (strlen(DESK_CK_TOWN[i].key) == len && !strncasecmp(s, DESK_CK_TOWN[i].key, len)) {
			return i;
		}
	}
	return -1;
}

#endif
