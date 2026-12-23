/* The time somewhere else (zones.h): a zone's file read as RFC 8536 has it.
 *
 * A zone file is a list of the moments its clocks changed, and for each what they changed to (how far
 * ahead of UTC, and whether that was summer time); and, since version 2, the same list again with
 * 64-bit moments, and at its end a rule in the form TZ takes (EST5EDT,M3.2.0,M11.1.0) for the time after
 * the last moment listed. A zone file made small (zic -b slim, as most are now) lists little or nothing
 * that the rule can say, so the rule is not an afterthought: for most zones it is the time now. */

#define _DEFAULT_SOURCE   /* (tm_gmtoff) */
#include "zones.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ZONES_KEPT 8
#define ZONE_FILE_MAX (1 << 20)

/* A day of the year a rule changes the clocks on: Jn (1..365, the 29th of February never counted), n
 * (0..365, counted), or Mm.w.d (the d-th day of the week, Sunday 0, of the w-th week of month m, 5 the
 * last); and the time of day it changes at, in seconds -- of the time it is changing from, and which
 * can be out of the day (-167 to 167 hours). */
struct zday {
	char kind;   /* 'J', 'D' (a plain number), 'M' */
	int n, m, w, d;
	long at;
};

struct zrule {
	bool ok;
	long std_off, dst_off;   /* ahead of UTC, seconds */
	bool has_dst;
	struct zday start, end;
};

struct zone {
	char name[96];
	bool ok;
	int ntrans;
	int64_t *trans;
	uint8_t *idx;
	int ntypes;
	int32_t *utoff;
	uint8_t *isdst;
	struct zrule rule;
	unsigned used;   /* (the one asked for least lately goes first) */
};

static struct zone g_zones[ZONES_KEPT];
static unsigned g_zone_clock;

static void zone_free(struct zone *z)
{
	free(z->trans);
	free(z->idx);
	free(z->utoff);
	free(z->isdst);
	memset(z, 0, sizeof *z);
}

void desk_zones_forget(void)
{
	for (int i = 0; i < ZONES_KEPT; i++) {
		zone_free(&g_zones[i]);
	}
}

static uint32_t be32(const unsigned char *p)
{
	return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static int64_t be64(const unsigned char *p)
{
	return (int64_t)((uint64_t)be32(p) << 32 | be32(p + 4));
}

/* ---- the rule at the end: std offset [dst [offset] [,start[/time],end[/time]]] ---- */

/* a name: letters, or anything between < and > */
static const char *rule_name(const char *s)
{
	if (*s == '<') {
		const char *e = strchr(s, '>');
		return e ? e + 1 : NULL;
	}
	const char *b = s;
	while ((*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z')) {
		s++;
	}
	return s - b >= 3 ? s : NULL;
}

/* [+-]hh[:mm[:ss]], as seconds; hours up to 167 */
static const char *rule_hms(const char *s, long *out)
{
	int sign = 1;
	if (*s == '+' || *s == '-') {
		sign = *s == '-' ? -1 : 1;
		s++;
	}
	if (*s < '0' || *s > '9') {
		return NULL;
	}
	long v[3] = { 0, 0, 0 };
	for (int k = 0; k < 3; k++) {
		if (k > 0) {
			if (*s != ':') {
				break;
			}
			s++;
		}
		if (*s < '0' || *s > '9') {
			return NULL;
		}
		while (*s >= '0' && *s <= '9') {
			v[k] = v[k] * 10 + (*s++ - '0');
			if (v[k] > 1000) {
				return NULL;
			}
		}
	}
	if (v[0] > 167 || v[1] > 59 || v[2] > 59) {
		return NULL;
	}
	*out = sign * (v[0] * 3600 + v[1] * 60 + v[2]);
	return s;
}

static const char *rule_num(const char *s, int *out)
{
	if (*s < '0' || *s > '9') {
		return NULL;
	}
	int v = 0;
	while (*s >= '0' && *s <= '9') {
		v = v * 10 + (*s++ - '0');
		if (v > 1000) {
			return NULL;
		}
	}
	*out = v;
	return s;
}

static const char *rule_day(const char *s, struct zday *d)
{
	memset(d, 0, sizeof *d);
	d->at = 7200;   /* 02:00, unless it says */
	if (*s == 'J') {
		d->kind = 'J';
		s = rule_num(s + 1, &d->n);
		if (!s || d->n < 1 || d->n > 365) {
			return NULL;
		}
	} else if (*s == 'M') {
		d->kind = 'M';
		if (!(s = rule_num(s + 1, &d->m)) || *s++ != '.' || !(s = rule_num(s, &d->w)) || *s++ != '.'
			|| !(s = rule_num(s, &d->d))) {
			return NULL;
		}
		if (d->m < 1 || d->m > 12 || d->w < 1 || d->w > 5 || d->d > 6) {
			return NULL;
		}
	} else {
		d->kind = 'D';
		s = rule_num(s, &d->n);
		if (!s || d->n > 365) {
			return NULL;
		}
	}
	if (*s == '/') {
		s = rule_hms(s + 1, &d->at);
	}
	return s;
}

static bool rule_parse(const char *s, struct zrule *r)
{
	memset(r, 0, sizeof *r);
	long v;
	if (!(s = rule_name(s)) || !(s = rule_hms(s, &v))) {
		return false;
	}
	r->std_off = -v;   /* (TZ says how far behind) */
	if (!*s) {
		r->ok = true;
		return true;
	}
	if (!(s = rule_name(s))) {
		return false;
	}
	r->has_dst = true;
	r->dst_off = r->std_off + 3600;
	if (*s && *s != ',') {
		if (!(s = rule_hms(s, &v))) {
			return false;
		}
		r->dst_off = -v;
	}
	if (!*s) {
		/* summer time with no rule for it: the rule POSIX falls back on */
		r->start = (struct zday){ 'M', 0, 3, 2, 0, 7200 };
		r->end = (struct zday){ 'M', 0, 11, 1, 0, 7200 };
		r->ok = true;
		return true;
	}
	if (*s++ != ',' || !(s = rule_day(s, &r->start)) || *s++ != ',' || !(s = rule_day(s, &r->end)) || *s) {
		return false;
	}
	r->ok = true;
	return true;
}

/* ---- days ---- */

static bool leap(long y)
{
	return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
}

/* days from 1970-01-01 to y-m-d (m 1..12): Howard Hinnant's days_from_civil */
static long days_from(long y, int m, int d)
{
	y -= m <= 2;
	long era = (y >= 0 ? y : y - 399) / 400;
	long yoe = y - era * 400;
	long doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
	long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
	return era * 146097 + doe - 719468;
}

static int month_days(long y, int m)
{
	static const int N[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
	return m == 2 && leap(y) ? 29 : N[m - 1];
}

/* the day d falls on in year y, as days from 1970-01-01 */
static long zday_of(const struct zday *d, long y)
{
	if (d->kind == 'J') {
		long n = d->n - 1;
		if (leap(y) && d->n >= 60) {
			n++;
		}
		return days_from(y, 1, 1) + n;
	}
	if (d->kind == 'D') {
		return days_from(y, 1, 1) + d->n;
	}
	long first = days_from(y, d->m, 1);
	int wd = (int)(((first % 7) + 7 + 4) % 7);   /* 1970-01-01 was a Thursday */
	int day = 1 + (d->d - wd + 7) % 7 + (d->w - 1) * 7;
	while (day > month_days(y, d->m)) {
		day -= 7;
	}
	return first + day - 1;
}

static long year_of(int64_t t)
{
	time_t tt = (time_t)t;
	struct tm tm;
	if (!gmtime_r(&tt, &tm)) {
		return 1970;
	}
	return (long)tm.tm_year + 1900;
}

static void rule_at(const struct zrule *r, int64_t t, long *off, bool *dst)
{
	*off = r->std_off;
	*dst = false;
	if (!r->has_dst) {
		return;
	}
	long y = year_of(t + r->std_off);
	/* the year either side as well: a change near its turn (an hour out of the day can put the change
	 * into the year before or after) */
	for (long yy = y - 1; yy <= y + 1; yy++) {
		int64_t on = (int64_t)zday_of(&r->start, yy) * 86400 + r->start.at - r->std_off;
		int64_t off_at = (int64_t)zday_of(&r->end, yy) * 86400 + r->end.at - r->dst_off;
		if (on < off_at) {
			if (t >= on && t < off_at) {
				*off = r->dst_off;
				*dst = true;
				return;
			}
		} else {
			/* south of the equator: summer goes over the turn of the year */
			int64_t next_off = (int64_t)zday_of(&r->end, yy + 1) * 86400 + r->end.at - r->dst_off;
			if (t >= on && t < next_off) {
				*off = r->dst_off;
				*dst = true;
				return;
			}
		}
	}
}

/* ---- the file ---- */

static bool zone_read(struct zone *z, const char *name)
{
	char path[512];
	const char *dir = getenv("TZDIR");
	if (!dir || !*dir) {
		dir = "/usr/share/zoneinfo";
	}
	if ((size_t)snprintf(path, sizeof path, "%s/%s", dir, name) >= sizeof path) {
		return false;
	}
	FILE *f = fopen(path, "rbe");
	if (!f) {
		return false;
	}
	unsigned char *buf = malloc(ZONE_FILE_MAX);
	size_t n = buf ? fread(buf, 1, ZONE_FILE_MAX, f) : 0;
	fclose(f);
	bool ok = false;
	if (n < 44 || memcmp(buf, "TZif", 4)) {
		goto done;
	}
	{
		const unsigned char *h = buf;
		uint32_t isut = be32(h + 20), isstd = be32(h + 24), leaps = be32(h + 28), tcnt = be32(h + 32),
			tycnt = be32(h + 36), chars = be32(h + 40);
		int tsz = 4;
		size_t at = 44;
		size_t v1 = (size_t)tcnt * 5 + (size_t)tycnt * 6 + chars + (size_t)leaps * 8 + isstd + isut;
		if (h[4] >= '2') {
			/* the 64-bit half, after the 32-bit one */
			at += v1;
			if (n < at + 44 || memcmp(buf + at, "TZif", 4)) {
				goto done;
			}
			h = buf + at;
			isut = be32(h + 20), isstd = be32(h + 24), leaps = be32(h + 28), tcnt = be32(h + 32);
			tycnt = be32(h + 36), chars = be32(h + 40);
			tsz = 8;
			at += 44;
		}
		if (tycnt == 0 || tycnt > 256 || tcnt > 100000) {
			goto done;
		}
		size_t len = (size_t)tcnt * (size_t)(tsz + 1) + (size_t)tycnt * 6 + chars
			+ (size_t)leaps * (size_t)(tsz + 4) + isstd + isut;
		if (n < at + len) {
			goto done;
		}
		z->ntrans = (int)tcnt;
		z->ntypes = (int)tycnt;
		z->trans = calloc(tcnt ? tcnt : 1, sizeof *z->trans);
		z->idx = calloc(tcnt ? tcnt : 1, 1);
		z->utoff = calloc(tycnt, sizeof *z->utoff);
		z->isdst = calloc(tycnt, 1);
		if (!z->trans || !z->idx || !z->utoff || !z->isdst) {
			goto done;
		}
		const unsigned char *p = buf + at;
		for (uint32_t i = 0; i < tcnt; i++, p += tsz) {
			z->trans[i] = tsz == 8 ? be64(p) : (int64_t)(int32_t)be32(p);
		}
		for (uint32_t i = 0; i < tcnt; i++) {
			z->idx[i] = *p++;
			if (z->idx[i] >= tycnt) {
				goto done;
			}
		}
		for (uint32_t i = 0; i < tycnt; i++, p += 6) {
			z->utoff[i] = (int32_t)be32(p);
			z->isdst[i] = p[4];
		}
		/* the rule after the list: between two newlines after the 64-bit half */
		if (tsz == 8) {
			size_t e = at + len;
			if (e < n && buf[e] == '\n') {
				const unsigned char *nl = memchr(buf + e + 1, '\n', n - e - 1);
				if (nl && (size_t)(nl - (buf + e + 1)) < 128) {
					char rule[128];
					size_t rl = (size_t)(nl - (buf + e + 1));
					memcpy(rule, buf + e + 1, rl);
					rule[rl] = '\0';
					if (rl) {
						rule_parse(rule, &z->rule);
					}
				}
			}
		}
		ok = true;
	}
done:
	free(buf);
	return ok;
}

static struct zone *zone_get(const char *name)
{
	if (!name || !*name || strlen(name) >= sizeof g_zones[0].name) {
		return NULL;
	}
	struct zone *oldest = &g_zones[0];
	for (int i = 0; i < ZONES_KEPT; i++) {
		struct zone *z = &g_zones[i];
		if (z->name[0] && !strcmp(z->name, name)) {
			z->used = ++g_zone_clock;
			return z->ok ? z : NULL;
		}
		if (!z->name[0] || z->used < oldest->used) {
			oldest = z;
		}
		if (!z->name[0]) {
			break;
		}
	}
	zone_free(oldest);
	snprintf(oldest->name, sizeof oldest->name, "%s", name);
	oldest->used = ++g_zone_clock;
	if (!zone_read(oldest, name)) {
		/* (kept as one that cannot be read, so as not to go to the disk each time) */
		char keep[sizeof oldest->name];
		memcpy(keep, oldest->name, sizeof keep);
		unsigned used = oldest->used;
		zone_free(oldest);
		memcpy(oldest->name, keep, sizeof keep);
		oldest->used = used;
		return NULL;
	}
	oldest->ok = true;
	return oldest;
}

bool desk_zone_offset(const char *zone, time_t t, long *off, bool *dst)
{
	struct zone *z = zone_get(zone);
	if (!z) {
		return false;
	}
	int64_t tt = (int64_t)t;
	if (z->ntrans == 0 || tt < z->trans[0]) {
		/* before the first change (or none): the rule if there are no changes, the first kind otherwise */
		if (z->ntrans == 0 && z->rule.ok) {
			rule_at(&z->rule, tt, off, dst);
			return true;
		}
		*off = z->utoff[0];
		*dst = z->isdst[0] != 0;
		return true;
	}
	if (tt >= z->trans[z->ntrans - 1] && z->rule.ok) {
		rule_at(&z->rule, tt, off, dst);
		return true;
	}
	int lo = 0, hi = z->ntrans - 1;   /* the last change at or before tt */
	while (lo < hi) {
		int mid = (lo + hi + 1) / 2;
		if (z->trans[mid] <= tt) {
			lo = mid;
		} else {
			hi = mid - 1;
		}
	}
	*off = z->utoff[z->idx[lo]];
	*dst = z->isdst[z->idx[lo]] != 0;
	return true;
}

long desk_zone_here(time_t t)
{
	struct tm tm;
	return localtime_r(&t, &tm) ? tm.tm_gmtoff : 0;
}
