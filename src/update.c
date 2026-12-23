/* A newer DEsk, looked for once a day (update.h). The asking and the
 * checking are desk-update's (scripts/desk-update): this only runs it, on a
 * thread of its own, keeps what it found, and says on the compositor's loop
 * what that was. */

#define _DEFAULT_SOURCE
#define _GNU_SOURCE
#include "update.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <pthread.h>
#include <signal.h>
#include <spawn.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <wayland-server-core.h>
#include <wlr/util/log.h>

extern char **environ;

#define UPDATE_EVERY_S (24 * 3600)   /* a day after the last time */
#define UPDATE_RETRY_S 3600          /* an hour, when it could not find out */
#define UPDATE_FIRST_S 300.0         /* not before the desk has been up a while */

static char g_version[32];
static void (*g_found)(const struct desk_update_news *news, void *data);
static void (*g_answered)(int result, void *data);
static void *g_data;
static int g_wake[2] = { -1, -1 };
static atomic_bool g_on;
static atomic_bool g_busy;
static double g_started;
static double g_first_s = UPDATE_FIRST_S;
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
/* under g_lock: */
static struct desk_update_news g_news;      /* the newest newer one known */
static bool g_have_news;
static bool g_ended;                        /* a look ended, not yet said on the loop */
static bool g_asked;                        /* the look going on was asked for (Look now) */
static bool g_asked_ended;                  /* and the one that ended */
static int g_result = -1;                   /* how the last look ended; -1 none yet */
static long long g_looked;                  /* when, 0 never */
static time_t g_next;                       /* when to look again */
/* on the compositor's loop only: */
static char g_told[32];                     /* the version told of in this login */
static bool g_retold;                       /* what was kept, told again in this login */

static double mono(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (double)ts.tv_sec + ts.tv_nsec * 1e-9;
}

/* "0.3.1" -> 0, 3, 1 ("0.3" -> 0, 3, 0); false for anything else */
static bool parse_version(const char *s, int v[3])
{
	v[0] = v[1] = v[2] = 0;
	if (!s) {
		return false;
	}
	if (*s == 'v') {
		s++;
	}
	for (int i = 0; i < 3; i++) {
		if (*s < '0' || *s > '9') {
			return false;
		}
		char *end;
		long n = strtol(s, &end, 10);
		if (n < 0 || n > 1000000) {
			return false;
		}
		v[i] = (int)n;
		s = end;
		if (*s == '\0') {
			return i >= 1;
		}
		if (*s != '.' || i == 2) {
			return false;
		}
		s++;
	}
	return false;
}

bool desk_update_newer(const char *a, const char *b)
{
	int x[3], y[3];
	if (!parse_version(a, x) || !parse_version(b, y)) {
		return false;
	}
	for (int i = 0; i < 3; i++) {
		if (x[i] != y[i]) {
			return x[i] > y[i];
		}
	}
	return false;
}

/* $XDG_STATE_HOME/desk/update: when it last looked and how that ended, when
 * to look again, and the newer DEsk it found (Shell Settings reads it too) */
static bool state_path(char *out, size_t n)
{
	const char *st = getenv("XDG_STATE_HOME"), *home = getenv("HOME");
	if (st && *st == '/') {
		snprintf(out, n, "%s/desk/update", st);
	} else if (home && *home) {
		snprintf(out, n, "%s/.local/state/desk/update", home);
	} else {
		return false;
	}
	return true;
}

/* the rest of the line after "key ", into v */
static bool field(const char *line, const char *key, char *v, size_t n)
{
	size_t k = strlen(key);
	if (strncmp(line, key, k) || line[k] != ' ') {
		return false;
	}
	const char *src = line + k + 1;
	size_t len = strcspn(src, "\n");
	if (len >= n) {
		len = n - 1;   /* as much as there is room for */
	}
	memcpy(v, src, len);
	v[len] = '\0';
	return true;
}

/* (under g_lock) */
static void state_read(void)
{
	char path[512];
	g_next = 0;
	g_have_news = false;
	if (!state_path(path, sizeof path)) {
		return;
	}
	FILE *f = fopen(path, "re");
	if (!f) {
		return;
	}
	struct desk_update_news n;
	memset(&n, 0, sizeof n);
	char line[1024], yes[8] = "";
	while (fgets(line, sizeof line, f)) {
		long long t;
		int r;
		if (sscanf(line, "next %lld", &t) == 1) {
			g_next = (time_t)t;
		} else if (sscanf(line, "looked %lld", &t) == 1) {
			g_looked = t;
		} else if (sscanf(line, "result %d", &r) == 1) {
			g_result = r;
		} else if (field(line, "version", n.version, sizeof n.version)
			|| field(line, "tag", n.tag, sizeof n.tag)
			|| field(line, "name", n.name, sizeof n.name)
			|| field(line, "page", n.page, sizeof n.page)
			|| field(line, "install", yes, sizeof yes)
			|| field(line, "notes", n.notes, sizeof n.notes)) {
			/* (read) */
		}
	}
	fclose(f);
	n.can_install = !strcmp(yes, "yes");
	/* kept only while it is newer than this DEsk: after the update, it is this one */
	if (n.tag[0] && desk_update_newer(n.version, g_version)) {
		g_news = n;
		g_have_news = true;
	}
}

static void mkdirs(char *path)
{
	for (char *p = path + 1; *p; p++) {
		if (*p == '/') {
			*p = '\0';
			mkdir(path, 0755);
			*p = '/';
		}
	}
}

/* (under g_lock) */
static void state_write(void)
{
	char path[512], tmp[540];
	if (!state_path(path, sizeof path)) {
		return;
	}
	mkdirs(path);
	snprintf(tmp, sizeof tmp, "%s.new", path);
	FILE *f = fopen(tmp, "we");
	if (!f) {
		return;
	}
	fprintf(f, "next %lld\nlooked %lld\nresult %d\n", (long long)g_next, g_looked, g_result);
	if (g_have_news) {
		fprintf(f, "version %s\ntag %s\nname %s\npage %s\ninstall %s\nnotes %s\n",
			g_news.version, g_news.tag, g_news.name, g_news.page,
			g_news.can_install ? "yes" : "no", g_news.notes);
	}
	bool ok = fclose(f) == 0;
	if (!ok || rename(tmp, path) != 0) {
		unlink(tmp);
	}
}

const char *desk_update_helper(void)
{
	static char path[PATH_MAX];
	const char *env = getenv("DESK_UPDATE_HELPER");
	if (env && *env) {
		return env;
	}
	/* beside this program (where the installer put both), else on $PATH */
	char exe[PATH_MAX];
	ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
	exe[n > 0 ? n : 0] = '\0';
	char *slash = strrchr(exe, '/');
	size_t len = slash ? (size_t)(slash - exe) : 0;
	if (slash && len + sizeof "/desk-update" <= sizeof path) {
		memcpy(path, exe, len);
		memcpy(path + len, "/desk-update", sizeof "/desk-update");
		if (access(path, X_OK) == 0) {
			return path;
		}
	}
	return "desk-update";
}

/* what desk-update check says, n at most, and how it ended (-1: not run) */
static int run_check(char *out, size_t n)
{
	int fd[2];
	if (pipe2(fd, O_CLOEXEC) < 0) {
		return -1;
	}
	const char *helper = desk_update_helper();
	char *argv[] = { (char *)helper, "check", g_version, NULL };
	posix_spawn_file_actions_t fa;
	posix_spawn_file_actions_init(&fa);
	posix_spawn_file_actions_adddup2(&fa, fd[1], 1);
	posix_spawn_file_actions_addopen(&fa, 0, "/dev/null", O_RDONLY, 0);
	posix_spawn_file_actions_addopen(&fa, 2, "/dev/null", O_WRONLY, 0);
	posix_spawnattr_t at;
	posix_spawnattr_init(&at);
	sigset_t none;
	sigemptyset(&none);
	posix_spawnattr_setsigmask(&at, &none);
	posix_spawnattr_setflags(&at, POSIX_SPAWN_SETSIGMASK);
	pid_t pid;
	int err = posix_spawnp(&pid, helper, &fa, &at, argv, environ);
	posix_spawn_file_actions_destroy(&fa);
	posix_spawnattr_destroy(&at);
	close(fd[1]);
	if (err != 0) {
		close(fd[0]);
		return -1;
	}
	size_t got = 0;
	while (got + 1 < n) {
		ssize_t k = read(fd[0], out + got, n - 1 - got);
		if (k > 0) {
			got += (size_t)k;
		} else if (k < 0 && errno == EINTR) {
			continue;
		} else {
			break;
		}
	}
	out[got] = '\0';
	close(fd[0]);
	int st = 0;
	while (waitpid(pid, &st, 0) < 0 && errno == EINTR) {
	}
	return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}

/* the value of key= in out, into v */
static void value(const char *out, const char *key, char *v, size_t n)
{
	size_t k = strlen(key);
	v[0] = '\0';
	for (const char *p = out; p && *p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : NULL) {
		if (!strncmp(p, key, k) && p[k] == '=') {
			const char *e = strchr(p + k + 1, '\n');
			size_t len = e ? (size_t)(e - (p + k + 1)) : strlen(p + k + 1);
			if (len >= n) {
				len = n - 1;
			}
			memcpy(v, p + k + 1, len);
			v[len] = '\0';
			return;
		}
	}
}

static void *look(void *arg)
{
	(void)arg;
	char out[4096];
	int rc = run_check(out, sizeof out);
	time_t now = time(NULL);
	pthread_mutex_lock(&g_lock);
	if (rc == DESK_UPDATE_FOUND) {
		struct desk_update_news n;
		memset(&n, 0, sizeof n);
		value(out, "version", n.version, sizeof n.version);
		value(out, "tag", n.tag, sizeof n.tag);
		value(out, "name", n.name, sizeof n.name);
		value(out, "page", n.page, sizeof n.page);
		value(out, "notes", n.notes, sizeof n.notes);
		char yes[8];
		value(out, "install", yes, sizeof yes);
		n.can_install = !strcmp(yes, "yes");
		if (n.tag[0] && desk_update_newer(n.version, g_version)) {
			g_news = n;
			g_have_news = true;
		} else {
			rc = DESK_UPDATE_FAILED;   /* an answer it could not read */
		}
	} else if (rc == DESK_UPDATE_NONE || rc == DESK_UPDATE_NOT_INSTALLER) {
		g_have_news = false;
	} else {
		rc = DESK_UPDATE_FAILED;   /* (what it knew stays known) */
	}
	g_result = rc;
	g_looked = (long long)now;
	g_next = now + (rc == DESK_UPDATE_FAILED ? UPDATE_RETRY_S : UPDATE_EVERY_S);
	g_ended = true;
	g_asked_ended = g_asked;
	g_asked = false;
	state_write();
	pthread_mutex_unlock(&g_lock);
	wlr_log(WLR_INFO, "update: looked for a newer DEsk: %s",
		rc == DESK_UPDATE_FOUND ? "there is one" : rc == DESK_UPDATE_NONE ? "none newer"
		: rc == DESK_UPDATE_NOT_INSTALLER ? "not put in by the installer: nothing to do"
		: "could not find out");
	char c = 1;
	if (write(g_wake[1], &c, 1) < 0) {
		/* told already */
	}
	atomic_store(&g_busy, false);
	return NULL;
}

static void tell(const struct desk_update_news *n, const char *why)
{
	snprintf(g_told, sizeof g_told, "%s", n->version);
	wlr_log(WLR_INFO, "update: %s is out (%s; %s)", n->name, why, n->can_install
		? "Update offered" : "no archive to put in: its page offered");
	if (g_found) {
		g_found(n, g_data);
	}
}

static int woken(int fd, uint32_t mask, void *data)
{
	(void)mask;
	(void)data;
	char buf[16];
	while (read(fd, buf, sizeof buf) > 0) {
	}
	struct desk_update_news n;
	pthread_mutex_lock(&g_lock);
	bool ended = g_ended, asked = g_asked_ended, have = g_have_news;
	int rc = g_result;
	g_ended = false;
	g_asked_ended = false;
	n = g_news;
	pthread_mutex_unlock(&g_lock);
	if (!ended) {
		return 0;
	}
	if (rc == DESK_UPDATE_FOUND && have && (asked || strcmp(n.version, g_told))) {
		tell(&n, asked ? "looked for when asked" : "found");
	} else if (asked && g_answered) {
		g_answered(rc, g_data);
	}
	return 0;
}

static void start_look(void)
{
	sigset_t all, old;
	sigfillset(&all);
	pthread_sigmask(SIG_SETMASK, &all, &old);
	pthread_attr_t at;
	pthread_attr_init(&at);
	pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
	pthread_t t;
	if (pthread_create(&t, &at, look, NULL) != 0) {
		pthread_mutex_lock(&g_lock);
		g_asked = false;
		pthread_mutex_unlock(&g_lock);
		atomic_store(&g_busy, false);
	}
	pthread_attr_destroy(&at);
	pthread_sigmask(SIG_SETMASK, &old, NULL);
}

void desk_update_init(struct wl_event_loop *loop, const char *version,
	void (*found)(const struct desk_update_news *news, void *data),
	void (*answered)(int result, void *data), void *data)
{
	snprintf(g_version, sizeof g_version, "%s", version);
	g_found = found;
	g_answered = answered;
	g_data = data;
	g_started = mono();
	const char *first = getenv("DESK_UPDATE_FIRST_S");
	if (first && *first) {
		g_first_s = atof(first);
	}
	/* what was found before, for Update from Shell Settings at once, and for its letter */
	pthread_mutex_lock(&g_lock);
	state_read();
	pthread_mutex_unlock(&g_lock);
	if (pipe2(g_wake, O_CLOEXEC | O_NONBLOCK) == 0) {
		wl_event_loop_add_fd(loop, g_wake[0], WL_EVENT_READABLE, woken, NULL);
	} else {
		g_wake[0] = g_wake[1] = -1;
	}
}

void desk_update_set(bool on)
{
	atomic_store(&g_on, on);
}

void desk_update_tick(void)
{
	if (!atomic_load(&g_on) || g_wake[1] < 0 || mono() - g_started < g_first_s) {
		return;
	}
	/* a newer DEsk found before, still newer than this one: its letter again, once in
	 * each login (the letters of the last one went with it) */
	if (!g_retold) {
		g_retold = true;
		struct desk_update_news n;
		pthread_mutex_lock(&g_lock);
		bool have = g_have_news;
		n = g_news;
		pthread_mutex_unlock(&g_lock);
		if (have && strcmp(n.version, g_told)) {
			tell(&n, "kept from before, still newer");
		}
	}
	if (atomic_exchange(&g_busy, true)) {
		return;
	}
	pthread_mutex_lock(&g_lock);
	bool due = time(NULL) >= g_next;
	pthread_mutex_unlock(&g_lock);
	if (!due) {
		atomic_store(&g_busy, false);
		return;
	}
	start_look();
}

void desk_update_look_now(void)
{
	if (g_wake[1] < 0) {
		return;
	}
	pthread_mutex_lock(&g_lock);
	g_asked = true;   /* the look going on, if there is one, is told when it ends */
	pthread_mutex_unlock(&g_lock);
	if (atomic_exchange(&g_busy, true)) {
		return;
	}
	wlr_log(WLR_INFO, "update: Look now, from Shell Settings");
	start_look();
}

bool desk_update_last(struct desk_update_news *news)
{
	pthread_mutex_lock(&g_lock);
	bool have = g_have_news;
	if (have) {
		*news = g_news;
	}
	pthread_mutex_unlock(&g_lock);
	return have;
}
