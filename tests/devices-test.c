/* meson test: what is behind the Control Panel's levers and knob (src/devices.c, after PR #71,
 * DaeTheDruid), read from made-up nmcli, bluetoothctl and pactl written here into a folder of
 * their own and put first on PATH: the lists as they are parsed, and the sound going to another
 * speaker at once while a network is still being joined (a thread for each). */

#define _GNU_SOURCE
#include "devices.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <wayland-server-core.h>

static int g_changes;
static struct wl_event_loop *g_loop;   /* kept to the end, as the desk's is */

static void changed(void *data)
{
	(void)data;
	g_changes++;
}

static double now(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (double)ts.tv_sec + ts.tv_nsec * 1e-9;
}

static void put(const char *dir, const char *name, const char *text)
{
	char path[512];
	snprintf(path, sizeof path, "%s/%s", dir, name);
	FILE *f = fopen(path, "w");
	assert(f);
	fputs(text, f);
	fclose(f);
	chmod(path, 0755);
}

static const char NMCLI[] =
	"#!/bin/sh\n"
	"case \"$*\" in\n"
	"'radio wifi') echo enabled ;;\n"
	"*'connection show') printf 'Home:802-11-wireless:yes\\nCafe:802-11-wireless:no\\nWired:802-3-ethernet:yes\\n' ;;\n"
	"*'device wifi list --rescan no') printf '*:Home:80:WPA2\\n :Cafe:55:WPA2\\n :Free\\\\:Net:40:--\\n :Home:30:WPA2\\n :::--\\n' ;;\n"
	"'connection up id Cafe') sleep 3; exit 0 ;;\n"
	"'device wifi rescan') exit 0 ;;\n"
	"*) exit 1 ;;\n"
	"esac\n";

static const char BLUETOOTHCTL[] =
	"#!/bin/sh\n"
	"case \"$*\" in\n"
	"show) printf 'Controller AA:BB:CC:00:11:22 (public)\\n\\tPowered: yes\\n' ;;\n"
	"'devices Paired') printf 'Device 11:22:33:44:55:66 Earbuds\\nDevice 77:88:99:AA:BB:CC Keyboard\\n' ;;\n"
	"'devices Connected') printf 'Device 77:88:99:AA:BB:CC Keyboard\\n' ;;\n"
	"devices) printf 'Device 11:22:33:44:55:66 Earbuds\\nDevice DE:AD:BE:EF:00:01 Speaker\\nDevice DE:AD:BE:EF:00:02 DE-AD-BE-EF-00-02\\n' ;;\n"
	"*) exit 0 ;;\n"
	"esac\n";

static const char PACTL[] =
	"#!/bin/sh\n"
	"D=\"$(dirname \"$0\")\"\n"
	"case \"$*\" in\n"
	"get-default-sink) cat \"$D/sink\" 2>/dev/null || echo alsa_output.analog ;;\n"
	"get-default-source) echo alsa_input.mic ;;\n"
	"'list sinks') printf 'Sink #1\\n\\tName: alsa_output.analog\\n\\tDescription: Speakers\\nSink #2\\n\\tName: alsa_output.hdmi\\n\\tDescription: HDMI\\n' ;;\n"
	"'list sources') printf 'Source #1\\n\\tName: alsa_output.analog.monitor\\n\\tDescription: Monitor of Speakers\\nSource #2\\n\\tName: alsa_input.mic\\n\\tDescription: Microphone\\n' ;;\n"
	"set-default-sink*) echo \"$2\" > \"$D/sink\" ;;\n"
	"*) exit 1 ;;\n"
	"esac\n";

/* the loop run until done() or secs have gone by */
static bool wait_for(struct wl_event_loop *loop, bool (*done)(void), double secs)
{
	double t0 = now();
	while (!done() && now() - t0 < secs) {
		wl_event_loop_dispatch(loop, 50);
	}
	return done();
}

static bool all_read(void)
{
	struct desk_dev_list w, b, s, r;
	desk_devices_get(DESK_DEV_WIFI, &w);
	desk_devices_get(DESK_DEV_BT, &b);
	desk_devices_get(DESK_DEV_SINK, &s);
	desk_devices_get(DESK_DEV_SOURCE, &r);
	return w.read && b.read && s.read && r.read && !w.busy && !b.busy && !s.busy;
}

static bool hdmi_in_use(void)
{
	struct desk_dev_list s;
	desk_devices_get(DESK_DEV_SINK, &s);
	return !s.busy && s.n == 2 && !strcmp(s.d[1].id, "alsa_output.hdmi") && s.d[1].active;
}

static bool wifi_done(void)
{
	struct desk_dev_list w;
	desk_devices_get(DESK_DEV_WIFI, &w);
	return !w.busy;
}

int main(void)
{
	char dir[] = "/tmp/desk-devices-test-XXXXXX";
	assert(mkdtemp(dir));
	put(dir, "nmcli", NMCLI);
	put(dir, "bluetoothctl", BLUETOOTHCTL);
	put(dir, "pactl", PACTL);
	char path[4096];
	snprintf(path, sizeof path, "%s:%s", dir, getenv("PATH") ? getenv("PATH") : "/usr/bin:/bin");
	setenv("PATH", path, 1);

	struct wl_event_loop *loop = g_loop = wl_event_loop_create();
	assert(loop);
	desk_devices_init(loop, changed, NULL);
	desk_devices_refresh(DESK_DEV_WIFI);
	desk_devices_refresh(DESK_DEV_BT);
	desk_devices_refresh(DESK_DEV_SINK);
	assert(wait_for(loop, all_read, 20.0));
	assert(g_changes > 0);

	/* Wi-Fi: the one in use first, a saved one, then the rest; one network on two bands is
	 * one (the stronger); an escaped ':' in a name; a hidden one left out */
	struct desk_dev_list w;
	desk_devices_get(DESK_DEV_WIFI, &w);
	assert(w.have && !w.off && w.n == 3);
	assert(!strcmp(w.d[0].id, "Home") && w.d[0].active && w.d[0].known && w.d[0].signal == 80);
	assert(!strcmp(w.d[1].id, "Cafe") && !w.d[1].active && w.d[1].known && w.d[1].secure);
	assert(!strcmp(w.d[2].id, "Free:Net") && !w.d[2].known && !w.d[2].secure);
	/* Bluetooth: the paired ones, the connected one known */
	struct desk_dev_list b;
	desk_devices_get(DESK_DEV_BT, &b);
	assert(b.have && !b.off && b.n == 2);
	assert(!strcmp(b.d[0].label, "Earbuds") && !b.d[0].active);
	assert(!strcmp(b.d[1].label, "Keyboard") && b.d[1].active);
	/* sound: the default in use; a sink's monitor is no microphone */
	struct desk_dev_list s, r;
	desk_devices_get(DESK_DEV_SINK, &s);
	desk_devices_get(DESK_DEV_SOURCE, &r);
	assert(s.n == 2 && s.d[0].active && !strcmp(s.d[0].label, "Speakers"));
	assert(r.n == 1 && !strcmp(r.d[0].id, "alsa_input.mic") && r.d[0].active);

	/* a network being joined (three seconds) does not keep the sound waiting */
	double t0 = now();
	desk_devices_act(DESK_DEV_WIFI, DESK_DEV_CONNECT, "Cafe");
	desk_devices_act(DESK_DEV_SINK, DESK_DEV_DEFAULT, "alsa_output.hdmi");
	assert(wait_for(loop, hdmi_in_use, 10.0));
	double sound_s = now() - t0;
	struct desk_dev_list w2;
	desk_devices_get(DESK_DEV_WIFI, &w2);
	assert(w2.busy);   /* still joining */
	assert(wait_for(loop, wifi_done, 20.0));
	double wifi_s = now() - t0;
	printf("devices: the sound went to HDMI in %.2f s, the network was joined in %.2f s\n", sound_s,
		wifi_s);
	assert(sound_s < 2.0 && wifi_s >= 2.9);

	/* a Bluetooth scan shows what it found that is not paired, with a name */
	desk_devices_act(DESK_DEV_BT, DESK_DEV_SCAN, NULL);
	struct desk_dev_list b2;
	double t1 = now();
	do {
		wl_event_loop_dispatch(loop, 50);
		desk_devices_get(DESK_DEV_BT, &b2);
	} while ((b2.busy || b2.n != 3) && now() - t1 < 15.0);
	assert(b2.n == 3 && !strcmp(b2.d[2].label, "Speaker") && !b2.d[2].known);

	char cmd[600];
	snprintf(cmd, sizeof cmd, "rm -rf '%s'", dir);
	if (system(cmd) != 0) {
		/* (a folder left in /tmp) */
	}
	puts("devices: ok");
	return 0;
}
