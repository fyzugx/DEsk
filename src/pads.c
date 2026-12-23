/* Controllers (include/pads.h).
 *
 * The
 * button in the middle of a pad -- PS, Xbox, Home, Guide; evdev calls them all BTN_MODE -- does
 * what Super+G does. Only that button is read, and nothing is taken from the games: each pad is
 * opened alongside them to read (never grabbed), as the session gives the user its pads (logind's
 * uaccess). A pad is an input device with that button and a gamepad's or a joystick's buttons.
 * Plugged in later, it is found when /dev/input says so. Steam's own pad, made over a real one,
 * has the button too: two presses in a moment are one. DESK_PAD_TEST=path reads input events
 * from a file or a pipe as if it were a pad (for trying it). */
#include "compat.h"
#include "pads.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>
#include <wlr/util/log.h>

#define PADS_MAX 16
#define BITS_LONG (8 * sizeof(unsigned long))
#define NLONGS(n) (((n) + BITS_LONG - 1) / BITS_LONG)

static struct pad {
	int fd;
	char path[64];
	struct wl_event_source *src;
} g_pad[PADS_MAX];
static int g_pads;
static struct wl_event_loop *g_loop;
static struct wl_event_source *g_watch_src;
static int g_watch = -1;
static void (*g_home)(void *);
static void *g_data;
static double g_last;

static double now_sec(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static bool has(const unsigned long *bits, int b)
{
	return (bits[b / BITS_LONG] >> (b % BITS_LONG)) & 1;
}

static void pad_close(int i)
{
	wlr_log(WLR_INFO, "pads: %s gone", g_pad[i].path);
	if (g_pad[i].src) {
		wl_event_source_remove(g_pad[i].src);
	}
	close(g_pad[i].fd);
	g_pad[i] = g_pad[--g_pads];
}

static int pad_ready(int fd, uint32_t mask, void *data)
{
	(void)data;
	int i = 0;
	while (i < g_pads && g_pad[i].fd != fd) {
		i++;
	}
	if (i == g_pads) {
		return 0;
	}
	struct input_event ev[32];
	for (;;) {
		ssize_t n = read(fd, ev, sizeof ev);
		if (n < 0 && (errno == EAGAIN || errno == EINTR)) {
			break;
		}
		if (n <= 0 || (mask & (WL_EVENT_HANGUP | WL_EVENT_ERROR))) {
			/* (unplugged; a pipe's other end gone) */
			pad_close(i);
			return 0;
		}
		for (size_t k = 0; k < (size_t)n / sizeof ev[0]; k++) {
			if (ev[k].type == EV_KEY && ev[k].code == BTN_MODE && ev[k].value == 1) {
				double t = now_sec();
				if (t - g_last > 0.40) {
					g_last = t;
					wlr_log(WLR_INFO, "pads: the middle button on %s", g_pad[i].path);
					g_home(g_data);
				}
			}
		}
		if ((size_t)n < sizeof ev) {
			break;
		}
	}
	return 0;
}

static void pad_add(int fd, const char *path)
{
	if (g_pads >= PADS_MAX) {
		close(fd);
		return;
	}
	struct pad *p = &g_pad[g_pads];
	p->fd = fd;
	snprintf(p->path, sizeof p->path, "%s", path);
	p->src = wl_event_loop_add_fd(g_loop, fd, WL_EVENT_READABLE, pad_ready, NULL);
	if (!p->src) {
		close(fd);
		return;
	}
	g_pads++;
	char name[128] = "";
	if (ioctl(fd, EVIOCGNAME(sizeof name), name) < 0) {
		name[0] = '\0';
	}
	wlr_log(WLR_INFO, "pads: %s (%s): its middle button is the game space's", path, name[0] ? name : "a pad");
}

/* one /dev/input/eventN: a pad, opened, or not */
static void pad_try(const char *path)
{
	for (int i = 0; i < g_pads; i++) {
		if (!strcmp(g_pad[i].path, path)) {
			return;
		}
	}
	int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
	if (fd < 0) {
		return;   /* (not the user's: a keyboard, the session's own; or not yet) */
	}
	unsigned long keys[NLONGS(KEY_CNT)];
	memset(keys, 0, sizeof keys);
	if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof keys), keys) < 0 || !has(keys, BTN_MODE)
		|| !(has(keys, BTN_SOUTH) || has(keys, BTN_GAMEPAD) || has(keys, BTN_JOYSTICK) || has(keys, BTN_TRIGGER))) {
		close(fd);
		return;
	}
	pad_add(fd, path);
}

static void scan(void)
{
	DIR *d = opendir("/dev/input");
	if (!d) {
		return;
	}
	struct dirent *e;
	while ((e = readdir(d))) {
		if (!strncmp(e->d_name, "event", 5)) {
			char path[64];
			snprintf(path, sizeof path, "/dev/input/%.40s", e->d_name);
			pad_try(path);
		}
	}
	closedir(d);
}

/* /dev/input: a device came, or was given to the user (its rights set after it came) */
static int watch_ready(int fd, uint32_t mask, void *data)
{
	(void)mask;
	(void)data;
	char buf[4096] __attribute__((aligned(__alignof__(struct inotify_event))));
	bool any = false;
	for (;;) {
		ssize_t n = read(fd, buf, sizeof buf);
		if (n <= 0) {
			break;
		}
		for (char *p = buf; p < buf + n;) {
			struct inotify_event *ev = (struct inotify_event *)p;
			any = any || (ev->len && !strncmp(ev->name, "event", 5));
			p += sizeof *ev + ev->len;
		}
	}
	if (any) {
		scan();
	}
	return 0;
}

bool desk_pads_init(struct wl_event_loop *loop, void (*home)(void *data), void *data)
{
	g_loop = loop;
	g_home = home;
	g_data = data;
	const char *test = getenv("DESK_PAD_TEST");
	if (test && test[0]) {
		int fd = open(test, O_RDWR | O_NONBLOCK | O_CLOEXEC);
		if (fd >= 0) {
			pad_add(fd, test);
		}
	}
	g_watch = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
	if (g_watch >= 0 && inotify_add_watch(g_watch, "/dev/input", IN_CREATE | IN_ATTRIB) >= 0) {
		g_watch_src = wl_event_loop_add_fd(loop, g_watch, WL_EVENT_READABLE, watch_ready, NULL);
	}
	scan();
	return g_watch_src != NULL;
}

void desk_pads_finish(void)
{
	while (g_pads > 0) {
		pad_close(g_pads - 1);
	}
	if (g_watch_src) {
		wl_event_source_remove(g_watch_src);
		g_watch_src = NULL;
	}
	if (g_watch >= 0) {
		close(g_watch);
		g_watch = -1;
	}
}

int desk_pads_count(void)
{
	return g_pads;
}
