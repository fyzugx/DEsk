/* Putting borrowed programs to rest.
 *
 * GNOME's Software keeps itself running, out of sight, once its window is closed, to look for
 * updates -- which the desk's own letter (package-update-indicator) tells of already -- and so
 * holds some 166 MB of its own until the session ends. When its
 * window is closed and nothing is being installed, the desk has it quit.
 *
 * wm.c says when a window of a program comes (desk_rest_came) and when the last of them goes
 * (desk_rest_went), by its app_id. REST_WAIT after that, if none has come back, PackageKit is asked
 * on the system bus whether anything is being installed, removed or brought up to date -- whether
 * its name has an owner first, so that one not running is not started for the asking; Software
 * installs through it -- and when nothing is, the program is told to quit its own way
 * (gnome-software --quit). While something is, it is asked again every REST_AGAIN; when a window
 * of the program comes back meanwhile, nothing more is asked. Without libsystemd (DESK_HAVE_POST
 * off), and when the system bus cannot be reached or does not answer, nothing is quit: the program
 * stays, as it would anywhere else.
 *
 * DESK_REST_WAIT=seconds (a desk being tried) waits that long instead, and DESK_REST_BUS=session
 * asks on the session's bus instead of the system's (a stand-in for PackageKit there). */

#include "rest.h"
#include "thing.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wayland-server-core.h>
#include <wlr/util/log.h>

#ifdef DESK_HAVE_POST
#include <systemd/sd-bus.h>

#define REST_WAIT_MS 20000
#define REST_AGAIN_MS 15000

#define PK_NAME "org.freedesktop.PackageKit"
#define PK_PATH "/org/freedesktop/PackageKit"

static const struct {
	const char *app_id, *program;
	const char *const words[2];
} RESTERS[] = {
	{ "org.gnome.Software", "gnome-software", { "--quit", NULL } },
};
#define N_RESTERS (sizeof RESTERS / sizeof *RESTERS)

static struct {
	struct wl_event_source *timer;
	sd_bus_slot *ask;
	bool waiting;
} g_rest[N_RESTERS];

static struct wl_event_loop *g_loop;
static sd_bus *g_bus;
static struct wl_event_source *g_bus_src;

static int rester_of(const char *app_id)
{
	for (size_t i = 0; app_id && i < N_RESTERS; i++) {
		if (!strcmp(RESTERS[i].app_id, app_id)) {
			return (int)i;
		}
	}
	return -1;
}

static int wait_ms(void)
{
	const char *w = getenv("DESK_REST_WAIT");
	int s = w && *w ? atoi(w) : 0;
	return s > 0 ? s * 1000 : REST_WAIT_MS;
}

static void pump(void)
{
	for (int k = 0; g_bus && k < 256; k++) {
		if (sd_bus_process(g_bus, NULL) <= 0) {
			break;
		}
	}
	if (g_bus) {
		sd_bus_flush(g_bus);
	}
}

static void bus_close(void)
{
	for (size_t i = 0; i < N_RESTERS; i++) {
		g_rest[i].ask = sd_bus_slot_unref(g_rest[i].ask);
	}
	if (g_bus_src) {
		wl_event_source_remove(g_bus_src);
		g_bus_src = NULL;
	}
	g_bus = sd_bus_flush_close_unref(g_bus);
}

static int bus_ready(int fd, uint32_t mask, void *data)
{
	(void)fd;
	(void)data;
	if (mask & (WL_EVENT_HANGUP | WL_EVENT_ERROR)) {
		bus_close();
		return 0;
	}
	pump();
	return 0;
}

/* The bus PackageKit is on, opened the first time it is wanted and kept. */
static bool bus_up(void)
{
	if (g_bus) {
		return true;
	}
	const char *which = getenv("DESK_REST_BUS");
	bool session = which && !strcmp(which, "session");
	if ((session ? sd_bus_open_user(&g_bus) : sd_bus_open_system(&g_bus)) < 0) {
		g_bus = NULL;
		return false;
	}
	g_bus_src = wl_event_loop_add_fd(g_loop, sd_bus_get_fd(g_bus), WL_EVENT_READABLE, bus_ready, NULL);
	return true;
}

static void again(size_t i)
{
	wl_event_source_timer_update(g_rest[i].timer, REST_AGAIN_MS);
}

static void quit(size_t i)
{
	g_rest[i].waiting = false;
	wlr_log(WLR_INFO, "rest: %s quits: its window closed, and nothing is being installed",
		RESTERS[i].program);
	desk_run_with(RESTERS[i].program, RESTERS[i].words);
}

static int on_list(sd_bus_message *m, void *data, sd_bus_error *ret)
{
	(void)ret;
	size_t i = (size_t)(uintptr_t)data;
	g_rest[i].ask = sd_bus_slot_unref(g_rest[i].ask);
	if (!g_rest[i].waiting) {
		return 0;
	}
	if (sd_bus_message_is_method_error(m, NULL)) {
		const sd_bus_error *e = sd_bus_message_get_error(m);
		wlr_log(WLR_INFO, "rest: PackageKit did not say what it is doing (%s): asked again later",
			e && e->message ? e->message : "no reason given");
		again(i);
		return 0;
	}
	size_t n = 0;
	const char *path;
	if (sd_bus_message_enter_container(m, 'a', "o") >= 0) {
		while (sd_bus_message_read(m, "o", &path) > 0) {
			n++;
		}
	}
	if (n) {
		wlr_log(WLR_INFO, "rest: %s stays while PackageKit is at %zu thing%s",
			RESTERS[i].program, n, n == 1 ? "" : "s");
		again(i);
	} else {
		quit(i);
	}
	return 0;
}

static int on_owner(sd_bus_message *m, void *data, sd_bus_error *ret)
{
	(void)ret;
	size_t i = (size_t)(uintptr_t)data;
	g_rest[i].ask = sd_bus_slot_unref(g_rest[i].ask);
	if (!g_rest[i].waiting) {
		return 0;
	}
	int has = 0;
	if (sd_bus_message_is_method_error(m, NULL) || sd_bus_message_read(m, "b", &has) < 0) {
		again(i);
		return 0;
	}
	if (!has) {
		quit(i);   /* PackageKit is not even running */
		return 0;
	}
	if (sd_bus_call_method_async(g_bus, &g_rest[i].ask, PK_NAME, PK_PATH, PK_NAME,
			"GetTransactionList", on_list, data, "") < 0) {
		again(i);
	}
	return 0;
}

static int on_timer(void *data)
{
	size_t i = (size_t)(uintptr_t)data;
	if (!g_rest[i].waiting || g_rest[i].ask) {
		return 0;
	}
	if (!bus_up()) {
		wlr_log(WLR_INFO, "rest: no system bus to ask whether anything is being installed: "
			"%s is left running", RESTERS[i].program);
		g_rest[i].waiting = false;
		return 0;
	}
	if (sd_bus_call_method_async(g_bus, &g_rest[i].ask, "org.freedesktop.DBus",
			"/org/freedesktop/DBus", "org.freedesktop.DBus", "NameHasOwner", on_owner, data, "s",
			PK_NAME) < 0) {
		again(i);
		return 0;
	}
	pump();
	return 0;
}

void desk_rest_init(struct wl_event_loop *loop)
{
	g_loop = loop;
}

void desk_rest_came(const char *app_id)
{
	int i = rester_of(app_id);
	if (i < 0 || !g_rest[i].waiting) {
		return;
	}
	g_rest[i].waiting = false;
	g_rest[i].ask = sd_bus_slot_unref(g_rest[i].ask);
	if (g_rest[i].timer) {
		wl_event_source_timer_update(g_rest[i].timer, 0);
	}
	wlr_log(WLR_INFO, "rest: %s's window came back: it stays", RESTERS[i].program);
}

void desk_rest_went(const char *app_id)
{
	int i = rester_of(app_id);
	if (i < 0 || !g_loop) {
		return;
	}
	if (!g_rest[i].timer) {
		g_rest[i].timer = wl_event_loop_add_timer(g_loop, on_timer, (void *)(uintptr_t)i);
		if (!g_rest[i].timer) {
			return;
		}
	}
	g_rest[i].waiting = true;
	wl_event_source_timer_update(g_rest[i].timer, wait_ms());
	wlr_log(WLR_INFO, "rest: %s's last window closed: it is asked to quit in %d s, if nothing "
		"is being installed then", RESTERS[i].program, wait_ms() / 1000);
}

#else

void desk_rest_init(struct wl_event_loop *loop)
{
	(void)loop;
}

void desk_rest_came(const char *app_id)
{
	(void)app_id;
}

void desk_rest_went(const char *app_id)
{
	(void)app_id;
}

#endif
