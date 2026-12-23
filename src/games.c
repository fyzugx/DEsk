/* The games in the game space (include/games.h). */
#define _DEFAULT_SOURCE
#include "compat.h"
#include "games.h"
#include "apps.h"
#include "i18n.h"

#include <cairo.h>
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <strings.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* snprintf, and true when it all went in (a path too long is not one) */
static bool fmt(char *out, size_t n, const char *f, ...)
{
	va_list ap;
	va_start(ap, f);
	int r = vsnprintf(out, n, f, ap);
	va_end(ap);
	return r >= 0 && (size_t)r < n;
}

/* ---- where things are ---- */

static void data_path(char *out, size_t n)
{
	const char *xdg = getenv("XDG_DATA_HOME"), *home = getenv("HOME");
	if (xdg && xdg[0] == '/') {
		fmt(out, n, "%s/desk/games", xdg);
	} else {
		fmt(out, n, "%s/.local/share/desk/games", home ? home : "");
	}
}

static bool is_file(const char *path)
{
	struct stat st;
	return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

static bool is_dir(const char *path)
{
	struct stat st;
	return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

/* Steam's own folders: the usual one, the old link to it, the Flatpak's. */
static int steam_roots(char roots[4][PATH_MAX])
{
	const char *home = getenv("HOME");
	if (!home) {
		return 0;
	}
	static const char *const UNDER[] = { ".local/share/Steam", ".steam/steam", ".steam/root",
		".var/app/com.valvesoftware.Steam/.local/share/Steam" };
	int n = 0;
	char real[4][PATH_MAX];
	for (size_t i = 0; i < sizeof UNDER / sizeof UNDER[0] && n < 4; i++) {
		char p[PATH_MAX];
		fmt(p, sizeof p, "%s/%s", home, UNDER[i]);
		char r[PATH_MAX];
		if (!realpath(p, r) || !is_dir(r)) {
			continue;
		}
		bool seen = false;
		for (int k = 0; k < n; k++) {
			seen = seen || !strcmp(real[k], r);
		}
		if (!seen) {
			fmt(real[n], sizeof real[n], "%s", r);
			fmt(roots[n], sizeof roots[n], "%s", r);
			n++;
		}
	}
	return n;
}

/* ---- a little of Valve's key-value text ---- */

/* The next quoted word in s from *at, into out; false at the end. */
static bool vdf_word(const char *s, size_t *at, char *out, size_t n)
{
	size_t i = *at;
	while (s[i] && s[i] != '"') {
		if (s[i] == '{' || s[i] == '}') {
			/* a brace is a word of its own */
			out[0] = s[i];
			out[1] = '\0';
			*at = i + 1;
			return true;
		}
		i++;
	}
	if (!s[i]) {
		return false;
	}
	i++;
	size_t k = 0;
	while (s[i] && s[i] != '"') {
		if (s[i] == '\\' && s[i + 1]) {
			i++;
		}
		if (k + 1 < n) {
			out[k++] = s[i];
		}
		i++;
	}
	out[k] = '\0';
	*at = s[i] ? i + 1 : i;
	return true;
}

static char *read_all(const char *path, size_t limit)
{
	FILE *f = fopen(path, "re");
	if (!f) {
		return NULL;
	}
	size_t cap = 8192, len = 0;
	char *buf = malloc(cap);
	while (buf) {
		if (len + 4096 + 1 > cap) {
			if (cap >= limit) {
				break;
			}
			char *nb = realloc(buf, cap * 2);
			if (!nb) {
				free(buf);
				buf = NULL;
				break;
			}
			buf = nb;
			cap *= 2;
		}
		size_t got = fread(buf + len, 1, cap - len - 1, f);
		len += got;
		if (got == 0) {
			break;
		}
	}
	fclose(f);
	if (buf) {
		buf[len] = '\0';
	}
	return buf;
}

/* "key" "value" at the top of an appmanifest: its number and its name. */
static bool acf_read(const char *path, char *id, size_t idn, char *name, size_t namen)
{
	char *s = read_all(path, 1 << 20);
	if (!s) {
		return false;
	}
	id[0] = name[0] = '\0';
	size_t at = 0;
	char k[256], v[256];
	while (vdf_word(s, &at, k, sizeof k)) {
		if (k[0] == '{' || k[0] == '}') {
			continue;
		}
		size_t keep = at;
		if (!vdf_word(s, &at, v, sizeof v)) {
			break;
		}
		if (v[0] == '{' || v[0] == '}') {
			at = keep;
			continue;
		}
		if (!strcmp(k, "appid") && !id[0]) {
			fmt(id, idn, "%s", v);
		} else if (!strcmp(k, "name") && !name[0]) {
			fmt(name, namen, "%s", v);
		}
		if (id[0] && name[0]) {
			break;
		}
	}
	free(s);
	return id[0] && name[0];
}

/* Not games: what Steam installs to run them. */
static bool steam_tool(const char *name)
{
	static const char *const TOOLS[] = { "Proton", "Steam Linux Runtime", "Steamworks Common",
		"Steamworks Shared", "SteamVR" };
	for (size_t i = 0; i < sizeof TOOLS / sizeof TOOLS[0]; i++) {
		if (!strncmp(name, TOOLS[i], strlen(TOOLS[i]))) {
			return true;
		}
	}
	return false;
}

/* The library folders: steamapps under the root, and the others its
 * libraryfolders.vdf lists ("path"). */
static int steam_libraries(const char *root, char libs[8][PATH_MAX])
{
	int n = 0;
	fmt(libs[n++], PATH_MAX, "%s/steamapps", root);
	char p[PATH_MAX];
	fmt(p, sizeof p, "%s/steamapps/libraryfolders.vdf", root);
	char *s = read_all(p, 1 << 20);
	if (!s) {
		return n;
	}
	size_t at = 0;
	char k[PATH_MAX], v[PATH_MAX];
	while (n < 8 && vdf_word(s, &at, k, sizeof k)) {
		if (strcmp(k, "path")) {
			continue;
		}
		if (!vdf_word(s, &at, v, sizeof v)) {
			break;
		}
		char lib[PATH_MAX + 16];
		fmt(lib, sizeof lib, "%s/steamapps", v);
		char r1[PATH_MAX], r0[PATH_MAX];
		if (!realpath(lib, r1) || !realpath(libs[0], r0) || !strcmp(r1, r0)) {
			continue;
		}
		fmt(libs[n++], PATH_MAX, "%s", r1);
	}
	free(s);
	return n;
}

/* Steam's hours and last time for each of its games, from localconfig.vdf:
 * ... "apps" { "1145360" { "LastPlayed" "1733900000" "Playtime" "2540" ... } } */
struct steam_time {
	char id[16];
	long minutes;
	time_t last;
};

static int steam_times(const char *root, struct steam_time *out, int max)
{
	char dir[PATH_MAX];
	fmt(dir, sizeof dir, "%s/userdata", root);
	DIR *d = opendir(dir);
	if (!d) {
		return 0;
	}
	int n = 0;
	struct dirent *e;
	while ((e = readdir(d)) && n < max) {
		if (e->d_name[0] == '.') {
			continue;
		}
		char p[PATH_MAX];
		fmt(p, sizeof p, "%s/%s/config/localconfig.vdf", dir, e->d_name);
		char *s = read_all(p, 32 << 20);
		if (!s) {
			continue;
		}
		/* the "apps" under "Steam", one level of braces at a time */
		char *apps = strstr(s, "\"apps\"");
		while (apps) {
			size_t at = (size_t)(apps - s) + 6;
			char w[256];
			if (vdf_word(s, &at, w, sizeof w) && w[0] == '{') {
				int depth = 1;
				char cur[16] = "";
				while (depth > 0 && vdf_word(s, &at, w, sizeof w)) {
					if (w[0] == '{') {
						depth++;
						continue;
					}
					if (w[0] == '}') {
						depth--;
						if (depth == 1) {
							cur[0] = '\0';
						}
						continue;
					}
					if (depth == 1) {
						fmt(cur, sizeof cur, "%s", w);
						continue;
					}
					char v[256];
					size_t keep = at;
					if (!vdf_word(s, &at, v, sizeof v)) {
						break;
					}
					if (v[0] == '{' || v[0] == '}') {
						at = keep;
						continue;
					}
					if (depth == 2 && cur[0] && (!strcmp(w, "Playtime") || !strcmp(w, "LastPlayed"))) {
						int k = 0;
						while (k < n && strcmp(out[k].id, cur)) {
							k++;
						}
						if (k == n && n < max) {
							memset(&out[n], 0, sizeof out[n]);
							fmt(out[n].id, sizeof out[n].id, "%s", cur);
							n++;
						}
						if (k < n) {
							if (w[0] == 'P') {
								out[k].minutes = strtol(v, NULL, 10);
							} else {
								out[k].last = (time_t)strtoll(v, NULL, 10);
							}
						}
					}
				}
				break;
			}
			apps = strstr(apps + 6, "\"apps\"");
		}
		free(s);
	}
	closedir(d);
	return n;
}

/* ---- what the desk knows of them ---- */

struct kept {
	char id[112];
	long played;
	time_t first, last;
	char note[480];
	char shelf[48];      /* the player's shelf for it, or "" */
	bool added;          /* put in the game space by hand (id is its desktop file id) */
};

/* \t \n \\ in a note, written so a line stays one line */
static void unescape(char *s)
{
	char *w = s;
	for (const char *r = s; *r; r++) {
		if (*r == '\\' && r[1]) {
			r++;
			*w++ = *r == 'n' ? '\n' : *r == 't' ? '\t' : *r;
		} else {
			*w++ = *r;
		}
	}
	*w = '\0';
}

static void escape(const char *s, char *out, size_t n)
{
	size_t k = 0;
	for (; *s && k + 2 < n; s++) {
		if (*s == '\n' || *s == '\t' || *s == '\\') {
			out[k++] = '\\';
			out[k++] = *s == '\n' ? 'n' : *s == '\t' ? 't' : '\\';
		} else {
			out[k++] = *s;
		}
	}
	out[k] = '\0';
}

static int kept_read(struct kept **out)
{
	*out = NULL;
	char path[PATH_MAX];
	data_path(path, sizeof path);
	FILE *f = fopen(path, "re");
	if (!f) {
		return 0;
	}
	int n = 0, cap = 0;
	struct kept *k = NULL;
	char line[2048];
	while (fgets(line, sizeof line, f)) {
		line[strcspn(line, "\n")] = '\0';
		if (line[0] == '#' || !line[0]) {
			continue;
		}
		if (n == cap) {
			cap = cap ? cap * 2 : 32;
			struct kept *nk = realloc(k, (size_t)cap * sizeof *k);
			if (!nk) {
				break;
			}
			k = nk;
		}
		struct kept *e = &k[n];
		memset(e, 0, sizeof *e);
		char *save = NULL;
		char *tok = strtok_r(line, "\t", &save);
		if (!tok) {
			continue;
		}
		fmt(e->id, sizeof e->id, "%s", tok);
		while ((tok = strtok_r(NULL, "\t", &save))) {
			if (!strncmp(tok, "played=", 7)) {
				e->played = strtol(tok + 7, NULL, 10);
			} else if (!strncmp(tok, "first=", 6)) {
				e->first = (time_t)strtoll(tok + 6, NULL, 10);
			} else if (!strncmp(tok, "last=", 5)) {
				e->last = (time_t)strtoll(tok + 5, NULL, 10);
			} else if (!strncmp(tok, "note=", 5)) {
				fmt(e->note, sizeof e->note, "%s", tok + 5);
				unescape(e->note);
			} else if (!strncmp(tok, "shelf=", 6)) {
				fmt(e->shelf, sizeof e->shelf, "%s", tok + 6);
				unescape(e->shelf);
			} else if (!strcmp(tok, "added=1")) {
				e->added = true;
			}
		}
		n++;
	}
	fclose(f);
	*out = k;
	return n;
}

static void kept_write(const struct kept *k, int n)
{
	char path[PATH_MAX], tmp[PATH_MAX + 8];
	data_path(path, sizeof path);
	/* the folder, as desk/ is made elsewhere */
	char dir[PATH_MAX];
	fmt(dir, sizeof dir, "%s", path);
	char *slash = strrchr(dir, '/');
	if (slash) {
		*slash = '\0';
		mkdir(dir, 0755);
	}
	fmt(tmp, sizeof tmp, "%s.new", path);
	FILE *f = fopen(tmp, "we");
	if (!f) {
		return;
	}
	fprintf(f, "# DEsk: what the desk knows of each game in the game space, one game a line.\n");
	for (int i = 0; i < n; i++) {
		char note[1024], shelf[112];
		escape(k[i].note, note, sizeof note);
		escape(k[i].shelf, shelf, sizeof shelf);
		fprintf(f, "%s\tplayed=%ld\tfirst=%lld\tlast=%lld\tnote=%s", k[i].id, k[i].played,
			(long long)k[i].first, (long long)k[i].last, note);
		if (shelf[0]) {
			fprintf(f, "\tshelf=%s", shelf);
		}
		if (k[i].added) {
			fprintf(f, "\tadded=1");
		}
		fprintf(f, "\n");
	}
	if (fclose(f) == 0) {
		rename(tmp, path);
	} else {
		unlink(tmp);
	}
}

static struct kept *kept_find(struct kept **k, int *n, const char *id, bool make)
{
	for (int i = 0; i < *n; i++) {
		if (!strcmp((*k)[i].id, id)) {
			return &(*k)[i];
		}
	}
	if (!make) {
		return NULL;
	}
	struct kept *nk = realloc(*k, (size_t)(*n + 1) * sizeof **k);
	if (!nk) {
		return NULL;
	}
	*k = nk;
	struct kept *e = &nk[(*n)++];
	memset(e, 0, sizeof *e);
	fmt(e->id, sizeof e->id, "%s", id);
	return e;
}

void desk_games_note_set(const char *id, const char *note)
{
	struct kept *k;
	int n = kept_read(&k);
	struct kept *e = kept_find(&k, &n, id, true);
	if (e) {
		fmt(e->note, sizeof e->note, "%s", note ? note : "");
		kept_write(k, n);
	}
	free(k);
}

void desk_games_shelf_set(const char *id, const char *shelf)
{
	struct kept *k;
	int n = kept_read(&k);
	struct kept *e = kept_find(&k, &n, id, true);
	if (e) {
		fmt(e->shelf, sizeof e->shelf, "%s", shelf ? shelf : "");
		kept_write(k, n);
	}
	free(k);
}

bool desk_games_add(const char *app_id)
{
	if (!app_id || !app_id[0]) {
		return false;
	}
	struct kept *k;
	int n = kept_read(&k);
	struct kept *e = kept_find(&k, &n, app_id, true);
	bool ok = e != NULL;
	if (e) {
		e->added = true;
		kept_write(k, n);
	}
	free(k);
	return ok;
}

void desk_games_remove(const char *id)
{
	struct kept *k;
	int n = kept_read(&k);
	struct kept *e = kept_find(&k, &n, id, false);
	if (e && e->added) {
		e->added = false;
		kept_write(k, n);
	}
	free(k);
}

const char *desk_games_from_name(enum desk_game_from from)
{
	static const char *const NAME[DESK_GAME_FROMS] = { "DEsk", "STEAM", "EPIC", "GOG", "LUTRIS" };
	return from >= 0 && from < DESK_GAME_FROMS ? NAME[from] : NAME[0];
}

const char *desk_games_shelf_name(const struct desk_game *g)
{
	if (g->shelf[0]) {
		return g->shelf;
	}
	switch (g->from) {
	case DESK_GAME_STEAM:
		return "Steam";
	case DESK_GAME_EPIC:
		return "Epic";
	case DESK_GAME_GOG:
		return "GOG";
	case DESK_GAME_LUTRIS:
		return "Lutris";
	default:
		return TR("On this computer");
	}
}

void desk_games_played(const char *id, long seconds, time_t now)
{
	struct kept *k;
	int n = kept_read(&k);
	struct kept *e = kept_find(&k, &n, id, true);
	if (e) {
		e->played += seconds > 0 ? seconds : 0;
		if (!e->first) {
			e->first = now;
		}
		e->last = now;
		kept_write(k, n);
	}
	free(k);
}

/* ---- colours ---- */

/* The icon's colour: the mean of its coloured pixels, weighted by how
 * coloured; deepened so a spine printed in it reads as a dye. */
static bool icon_colour(const char *path, double *r, double *g, double *b)
{
	if (!path[0]) {
		return false;
	}
	size_t len = strlen(path);
	if (len < 4 || strcasecmp(path + len - 4, ".png")) {
		return false;
	}
	cairo_surface_t *s = cairo_image_surface_create_from_png(path);
	if (cairo_surface_status(s) != CAIRO_STATUS_SUCCESS) {
		cairo_surface_destroy(s);
		return false;
	}
	int w = cairo_image_surface_get_width(s), h = cairo_image_surface_get_height(s);
	int stride = cairo_image_surface_get_stride(s);
	const unsigned char *px = cairo_image_surface_get_data(s);
	cairo_format_t fmt = cairo_image_surface_get_format(s);
	double sr = 0, sg = 0, sb = 0, sw = 0;
	int step = w > 64 ? w / 64 : 1;
	for (int y = 0; y < h; y += step) {
		const uint32_t *row = (const uint32_t *)(px + (size_t)y * stride);
		for (int x = 0; x < w; x += step) {
			uint32_t p = row[x];
			double a = fmt == CAIRO_FORMAT_ARGB32 ? (p >> 24) / 255.0 : 1.0;
			if (a < 0.5) {
				continue;
			}
			double pr = ((p >> 16) & 255) / 255.0 / a, pg = ((p >> 8) & 255) / 255.0 / a,
				pb = (p & 255) / 255.0 / a;
			double mx = fmax(pr, fmax(pg, pb)), mn = fmin(pr, fmin(pg, pb));
			double wgt = 0.15 + (mx - mn);
			sr += pr * wgt;
			sg += pg * wgt;
			sb += pb * wgt;
			sw += wgt;
		}
	}
	cairo_surface_destroy(s);
	if (sw <= 0) {
		return false;
	}
	*r = sr / sw;
	*g = sg / sw;
	*b = sb / sw;
	/* a dye: darker and a little richer than the icon's light */
	double m = (*r + *g + *b) / 3.0;
	*r = fmin(1.0, m + (*r - m) * 1.35) * 0.72;
	*g = fmin(1.0, m + (*g - m) * 1.35) * 0.72;
	*b = fmin(1.0, m + (*b - m) * 1.35) * 0.72;
	return true;
}

static void name_colour(const char *name, double *r, double *g, double *b)
{
	unsigned h = 2166136261u;
	for (const char *s = name; *s; s++) {
		h = (h ^ (unsigned char)*s) * 16777619u;
	}
	double hue = (h % 360) / 60.0, sat = 0.45, val = 0.42;
	double c = val * sat, x = c * (1.0 - fabs(fmod(hue, 2.0) - 1.0)), m = val - c;
	double rr, gg, bb;
	switch ((int)hue) {
	case 0: rr = c; gg = x; bb = 0; break;
	case 1: rr = x; gg = c; bb = 0; break;
	case 2: rr = 0; gg = c; bb = x; break;
	case 3: rr = 0; gg = x; bb = c; break;
	case 4: rr = x; gg = 0; bb = c; break;
	default: rr = c; gg = 0; bb = x; break;
	}
	*r = rr + m;
	*g = gg + m;
	*b = bb + m;
}

/* ---- the list ---- */

/* Steam's number in a desktop file's Exec (steam steam://rungameid/N) */
static bool exec_steam(const char *exec, char *out, size_t n)
{
	static const char *const ROUTES[] = { "steam://rungameid/", "steam://run/", "-applaunch " };
	for (size_t i = 0; i < sizeof ROUTES / sizeof ROUTES[0]; i++) {
		const char *p = strstr(exec, ROUTES[i]);
		if (p) {
			p += strlen(ROUTES[i]);
			size_t k = 0;
			while (isdigit((unsigned char)p[k]) && k + 1 < n) {
				out[k] = p[k];
				k++;
			}
			out[k] = '\0';
			return k > 0;
		}
	}
	return false;
}

/* Where a program filed under Game is from, by what it runs: Heroic's
 * shortcuts (heroic://launch/RUNNER/NAME or heroic://launch?appName=NAME&
 * runner=RUNNER: legendary is Epic's, gog GOG's), Lutris' (lutris:rungame…),
 * or the desk's own. heroic gets RUNNER, a tab, NAME. */
static enum desk_game_from exec_from(const char *exec, char *heroic, size_t n)
{
	heroic[0] = '\0';
	const char *h = strstr(exec, "heroic://launch");
	if (h) {
		char runner[32] = "", name[96] = "";
		h += strlen("heroic://launch");
		if (*h == '/') {
			/* heroic://launch/RUNNER/NAME */
			sscanf(h + 1, "%31[^/ \"']/%95[^ \"'&?]", runner, name);
		} else if (*h == '?') {
			const char *a = strstr(h, "appName="), *r = strstr(h, "runner=");
			if (a) {
				sscanf(a + 8, "%95[^& \"']", name);
			}
			if (r) {
				sscanf(r + 7, "%31[^& \"']", runner);
			}
		}
		if (name[0]) {
			fmt(heroic, n, "%s\t%s", runner[0] ? runner : "legendary", name);
		}
		return !strcmp(runner, "gog") ? DESK_GAME_GOG : DESK_GAME_EPIC;
	}
	if (strstr(exec, "lutris:")) {
		return DESK_GAME_LUTRIS;
	}
	return DESK_GAME_DESK;
}

/* A string value in JSON text: the first "key": "value" from s on, before
 * limit (or the end). Plain: no \u escapes are undone (names and titles). */
static bool json_str(const char *s, const char *limit, const char *key, char *out, size_t n)
{
	char pat[64];
	fmt(pat, sizeof pat, "\"%s\"", key);
	const char *p = strstr(s, pat);
	if (!p || (limit && p >= limit)) {
		return false;
	}
	p += strlen(pat);
	while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' || *p == ':') {
		p++;
	}
	if (*p != '"') {
		return false;
	}
	p++;
	size_t k = 0;
	for (; *p && *p != '"' && k + 1 < n; p++) {
		if (*p == '\\' && p[1]) {
			p++;
		}
		out[k++] = *p;
	}
	out[k] = '\0';
	return k > 0;
}

/* Heroic's folders: its own, and its flatpak's */
static int heroic_roots(char roots[3][PATH_MAX])
{
	int n = 0;
	const char *home = getenv("HOME"), *cfg = getenv("XDG_CONFIG_HOME");
	char p[PATH_MAX];
	if (cfg && cfg[0] && fmt(p, sizeof p, "%s/heroic", cfg) && is_dir(p)) {
		fmt(roots[n++], PATH_MAX, "%s", p);
	}
	if (home && fmt(p, sizeof p, "%s/.config/heroic", home) && is_dir(p) && (n == 0 || strcmp(roots[0], p))) {
		fmt(roots[n++], PATH_MAX, "%s", p);
	}
	if (home && fmt(p, sizeof p, "%s/.var/app/com.heroicgameslauncher.hgl/config/heroic", home) && is_dir(p)) {
		fmt(roots[n++], PATH_MAX, "%s", p);
	}
	return n;
}

/* Heroic's installed games: Epic's (Legendary's installed.json: an object
 * of the installed by name, each with "app_name" and "title") and GOG's
 * (gog_store/installed.json: "appName"s; their titles in library.json). */
static void from_heroic(struct desk_game *g, int *n)
{
	char roots[3][PATH_MAX];
	int nr = heroic_roots(roots);
	for (int r = 0; r < nr; r++) {
		char p[PATH_MAX];
		fmt(p, sizeof p, "%s/legendaryConfig/legendary/installed.json", roots[r]);
		char *t = read_all(p, 4u << 20);
		for (const char *at = t; at && *n < DESK_GAMES_MAX;) {
			const char *a = strstr(at, "\"app_name\"");
			if (!a) {
				break;
			}
			const char *next = strstr(a + 10, "\"app_name\"");
			char name[96], title[128];
			if (json_str(a, next, "app_name", name, sizeof name)) {
				/* (the title is before or after the name in its object) */
				const char *ob = a;
				while (ob > t && *ob != '{') {
					ob--;
				}
				if (!json_str(ob, next, "title", title, sizeof title)) {
					fmt(title, sizeof title, "%s", name);
				}
				char id[112];
				fmt(id, sizeof id, "epic:%s", name);
				bool have = false;
				for (int k = 0; k < *n && !have; k++) {
					have = !strcmp(g[k].id, id) || (g[k].from == DESK_GAME_EPIC && strstr(g[k].heroic, name)
						&& !strcmp(strchr(g[k].heroic, '\t') ? strchr(g[k].heroic, '\t') + 1 : "", name));
				}
				if (!have) {
					struct desk_game *e = &g[(*n)++];
					fmt(e->id, sizeof e->id, "%s", id);
					fmt(e->name, sizeof e->name, "%s", title);
					e->from = DESK_GAME_EPIC;
					fmt(e->heroic, sizeof e->heroic, "legendary\t%s", name);
				}
			}
			at = next;
		}
		free(t);
		fmt(p, sizeof p, "%s/gog_store/installed.json", roots[r]);
		t = read_all(p, 4u << 20);
		char lp[PATH_MAX];
		fmt(lp, sizeof lp, "%s/gog_store/library.json", roots[r]);
		char *lib = t ? read_all(lp, 32u << 20) : NULL;
		for (const char *at = t; at && *n < DESK_GAMES_MAX;) {
			const char *a = strstr(at, "\"appName\"");
			if (!a) {
				break;
			}
			char name[96], title[128] = "";
			if (json_str(a, NULL, "appName", name, sizeof name)) {
				/* its title in the library: the object with this name */
				if (lib) {
					char pat[128];
					fmt(pat, sizeof pat, "\"%s\"", name);
					for (const char *q = strstr(lib, pat); q && !title[0]; q = strstr(q + 1, pat)) {
						const char *ob = q;
						while (ob > lib && *ob != '{') {
							ob--;
						}
						const char *oe = strchr(q, '}');
						json_str(ob, oe, "title", title, sizeof title);
					}
				}
				char id[112];
				fmt(id, sizeof id, "gog:%s", name);
				bool have = false;
				for (int k = 0; k < *n && !have; k++) {
					have = !strcmp(g[k].id, id);
				}
				if (!have && title[0]) {
					struct desk_game *e = &g[(*n)++];
					fmt(e->id, sizeof e->id, "%s", id);
					fmt(e->name, sizeof e->name, "%s", title);
					e->from = DESK_GAME_GOG;
					fmt(e->heroic, sizeof e->heroic, "gog\t%s", name);
				}
			}
			at = a + 9;
		}
		free(lib);
		free(t);
	}
}

/* Steam's tall picture of a game's cover (600 x 900): in its library's
 * cache, by its number, or in a folder of its number (and one under that,
 * as newer Steam keeps them). */
static bool steam_cover(const char *root, const char *id, char *out, size_t n)
{
	static const char *const NAMES[] = { "library_600x900.jpg", "library_600x900.png",
		"library_600x900_2x.jpg" };
	char p[PATH_MAX];
	for (size_t i = 0; i < sizeof NAMES / sizeof NAMES[0]; i++) {
		if (fmt(p, sizeof p, "%s/appcache/librarycache/%s_%s", root, id, NAMES[i]) && is_file(p)) {
			return fmt(out, n, "%s", p);
		}
		if (fmt(p, sizeof p, "%s/appcache/librarycache/%s/%s", root, id, NAMES[i]) && is_file(p)) {
			return fmt(out, n, "%s", p);
		}
	}
	char dir[PATH_MAX];
	fmt(dir, sizeof dir, "%s/appcache/librarycache/%s", root, id);
	DIR *d = opendir(dir);
	if (!d) {
		return false;
	}
	bool found = false;
	struct dirent *e;
	while (!found && (e = readdir(d))) {
		if (e->d_name[0] == '.') {
			continue;
		}
		for (size_t i = 0; i < sizeof NAMES / sizeof NAMES[0] && !found; i++) {
			if (fmt(p, sizeof p, "%s/%s/%s", dir, e->d_name, NAMES[i]) && is_file(p)) {
				found = fmt(out, n, "%s", p);
			}
		}
	}
	closedir(d);
	return found;
}

static int by_last(const void *a, const void *b)
{
	const struct desk_game *x = a, *y = b;
	if (x->last != y->last) {
		return x->last < y->last ? 1 : -1;
	}
	return strcasecmp(x->name, y->name);
}

int desk_games_list(struct desk_game **out)
{
	struct desk_game *g = calloc(DESK_GAMES_MAX, sizeof *g);
	*out = g;
	if (!g) {
		return 0;
	}
	int n = 0;
	/* the bookcase's Games */
	const struct desk_app_list *list = desk_apps_acquire();
	if (list) {
		const struct desk_shelf_info *sh = &list->shelf[DESK_SHELF_GAMES];
		for (int i = 0; i < sh->count && n < DESK_GAMES_MAX; i++) {
			const struct desk_app *a = desk_shelf_app(list, DESK_SHELF_GAMES, i);
			if (!a) {
				continue;
			}
			struct desk_game *e = &g[n++];
			fmt(e->app, sizeof e->app, "%s", a->id);
			fmt(e->name, sizeof e->name, "%s", a->name);
			fmt(e->icon, sizeof e->icon, "%s", a->icon_file);
			if (exec_steam(a->exec, e->steam, sizeof e->steam)) {
				fmt(e->id, sizeof e->id, "steam:%s", e->steam);
				e->from = DESK_GAME_STEAM;
			} else {
				fmt(e->id, sizeof e->id, "%s", a->id);
				e->from = exec_from(a->exec, e->heroic, sizeof e->heroic);
			}
		}
		desk_apps_release(list);
	}
	/* Steam's library: each game it has installed, unless the bookcase
	 * already had it by a shortcut */
	char roots[4][PATH_MAX];
	int nr = steam_roots(roots);
	struct steam_time *st = calloc(4096, sizeof *st);
	int nst = 0;
	for (int r = 0; r < nr; r++) {
		char libs[8][PATH_MAX];
		int nl = steam_libraries(roots[r], libs);
		for (int l = 0; l < nl; l++) {
			DIR *d = opendir(libs[l]);
			if (!d) {
				continue;
			}
			struct dirent *e;
			while ((e = readdir(d)) && n < DESK_GAMES_MAX) {
				if (strncmp(e->d_name, "appmanifest_", 12)) {
					continue;
				}
				char p[PATH_MAX], id[16], name[128];
				fmt(p, sizeof p, "%s/%s", libs[l], e->d_name);
				if (!acf_read(p, id, sizeof id, name, sizeof name) || steam_tool(name)) {
					continue;
				}
				bool have = false;
				for (int k = 0; k < n && !have; k++) {
					have = !strcmp(g[k].steam, id);
				}
				if (have) {
					continue;
				}
				struct desk_game *ge = &g[n++];
				fmt(ge->steam, sizeof ge->steam, "%s", id);
				fmt(ge->id, sizeof ge->id, "steam:%s", id);
				fmt(ge->name, sizeof ge->name, "%s", name);
				ge->from = DESK_GAME_STEAM;
			}
			closedir(d);
		}
		if (st && nst < 4096) {
			nst += steam_times(roots[r], st + nst, 4096 - nst);
		}
	}
	/* Heroic's: Epic's and GOG's */
	from_heroic(g, &n);
	/* Steam's pictures of its games (a logo with no ground, a PNG; its tall
	 * cover) */
	for (int i = 0; i < n; i++) {
		if (!g[i].steam[0]) {
			continue;
		}
		for (int r = 0; r < nr && !g[i].cover[0]; r++) {
			steam_cover(roots[r], g[i].steam, g[i].cover, sizeof g[i].cover);
		}
		for (int r = 0; r < nr && !g[i].logo[0]; r++) {
			char p[PATH_MAX];
			fmt(p, sizeof p, "%s/appcache/librarycache/%s/logo.png", roots[r], g[i].steam);
			if (!is_file(p)) {
				fmt(p, sizeof p, "%s/appcache/librarycache/%s_logo.png", roots[r], g[i].steam);
			}
			if (is_file(p)) {
				fmt(g[i].logo, sizeof g[i].logo, "%s", p);
			}
		}
	}
	/* what the desk knows, and Steam's own hours when it has more */
	struct kept *k;
	int nk = kept_read(&k);
	/* the programs put here by hand, that are not here already */
	const struct desk_app_list *al = nk ? desk_apps_acquire() : NULL;
	for (int j = 0; j < nk && al && n < DESK_GAMES_MAX; j++) {
		if (!k[j].added) {
			continue;
		}
		bool have = false;
		for (int i = 0; i < n && !have; i++) {
			have = !strcmp(g[i].id, k[j].id) || !strcmp(g[i].app, k[j].id);
		}
		const struct desk_app *a = have ? NULL : desk_apps_find(al, k[j].id);
		if (!a) {
			continue;
		}
		struct desk_game *e = &g[n++];
		fmt(e->id, sizeof e->id, "%s", a->id);
		fmt(e->app, sizeof e->app, "%s", a->id);
		fmt(e->name, sizeof e->name, "%s", a->name);
		fmt(e->icon, sizeof e->icon, "%s", a->icon_file);
		e->from = exec_from(a->exec, e->heroic, sizeof e->heroic);
		if (exec_steam(a->exec, e->steam, sizeof e->steam)) {
			e->from = DESK_GAME_STEAM;
		}
	}
	if (al) {
		desk_apps_release(al);
	}
	for (int i = 0; i < n; i++) {
		struct kept *e = kept_find(&k, &nk, g[i].id, false);
		if (e) {
			g[i].played = e->played;
			g[i].first = e->first;
			g[i].last = e->last;
			fmt(g[i].note, sizeof g[i].note, "%s", e->note);
			fmt(g[i].shelf, sizeof g[i].shelf, "%s", e->shelf);
			g[i].added = e->added;
		}
		for (int s = 0; s < nst && g[i].steam[0]; s++) {
			if (!strcmp(st[s].id, g[i].steam)) {
				if (st[s].minutes * 60 > g[i].played) {
					g[i].played = st[s].minutes * 60;
				}
				if (st[s].last > g[i].last) {
					g[i].last = st[s].last;
				}
				if (!g[i].first && st[s].last) {
					g[i].first = st[s].last;
				}
			}
		}
		if (!icon_colour(g[i].icon, &g[i].r, &g[i].g, &g[i].b)
			&& !icon_colour(g[i].logo, &g[i].r, &g[i].g, &g[i].b)) {
			name_colour(g[i].name, &g[i].r, &g[i].g, &g[i].b);
		}
	}
	free(k);
	free(st);
	qsort(g, (size_t)n, sizeof *g, by_last);
	return n;
}

pid_t desk_games_run(const struct desk_game *g)
{
	if (g->app[0]) {
		const struct desk_app_list *list = desk_apps_acquire();
		pid_t pid = -1;
		if (list) {
			const struct desk_app *a = desk_apps_find(list, g->app);
			if (a) {
				pid = desk_app_launch(a);
			}
			desk_apps_release(list);
		}
		if (pid > 0) {
			return pid;
		}
	}
	if (g->steam[0]) {
		char url[64];
		fmt(url, sizeof url, "steam://rungameid/%s", g->steam);
		char *argv[] = { "steam", url, NULL };
		return desk_exec_launch(argv, NULL);
	}
	if (g->heroic[0]) {
		/* Heroic's own way in: heroic://launch?appName=NAME&runner=RUNNER */
		char runner[32] = "", name[96] = "", url[192];
		const char *tab = strchr(g->heroic, '\t');
		if (tab) {
			fmt(runner, sizeof runner, "%.*s", (int)(tab - g->heroic), g->heroic);
			fmt(name, sizeof name, "%s", tab + 1);
			fmt(url, sizeof url, "heroic://launch?appName=%s&runner=%s", name, runner);
			char *argv[] = { "xdg-open", url, NULL };
			return desk_exec_launch(argv, NULL);
		}
	}
	return -1;
}

void desk_games_hours(long s, char *buf, size_t n)
{
	if (s < 60) {
		fmt(buf, n, "%s", TR("Not played yet"));
		return;
	}
	long h = s / 3600, m = (s % 3600) / 60;
	if (h > 0) {
		fmt(buf, n, TR("%ld h %ld min"), h, m);
	} else {
		fmt(buf, n, TR("%ld min"), m);
	}
}

void desk_games_when(time_t t, time_t now, char *buf, size_t n)
{
	if (!t) {
		fmt(buf, n, "%s", TR("Not yet"));
		return;
	}
	struct tm a, b;
	localtime_r(&t, &a);
	localtime_r(&now, &b);
	static const char *const MONTH[] = { "January", "February", "March", "April", "May", "June", "July",
		"August", "September", "October", "November", "December" };
	time_t yday = now - 86400;
	struct tm y;
	localtime_r(&yday, &y);
	if (a.tm_year == b.tm_year && a.tm_yday == b.tm_yday) {
		fmt(buf, n, TR("Today, %02d:%02d"), a.tm_hour, a.tm_min);
	} else if (a.tm_year == y.tm_year && a.tm_yday == y.tm_yday) {
		fmt(buf, n, TR("Yesterday, %02d:%02d"), a.tm_hour, a.tm_min);
	} else {
		/* "%d %s %d": the day, the month, the year, in each language's order */
		switch (desk_lang_get()) {
		case DESK_LANG_JA:
		case DESK_LANG_ZH:
			fmt(buf, n, "%d 年 %s %d 日", a.tm_year + 1900, TR(MONTH[a.tm_mon]), a.tm_mday);
			break;
		case DESK_LANG_KO:
			fmt(buf, n, "%d년 %s %d일", a.tm_year + 1900, TR(MONTH[a.tm_mon]), a.tm_mday);
			break;
		case DESK_LANG_ES:
			fmt(buf, n, "%d de %s de %d", a.tm_mday, TR(MONTH[a.tm_mon]), a.tm_year + 1900);
			break;
		case DESK_LANG_DE:
			fmt(buf, n, "%d. %s %d", a.tm_mday, TR(MONTH[a.tm_mon]), a.tm_year + 1900);
			break;
		default:
			fmt(buf, n, "%d %s %d", a.tm_mday, TR(MONTH[a.tm_mon]), a.tm_year + 1900);
			break;
		}
	}
}
