/* GameMode, told when a game has the screen (include/gamemode.h). */
#include "compat.h"
#include "gamemode.h"

#include <unistd.h>
#include <wlr/util/log.h>

#ifdef DESK_HAVE_POST
#include <systemd/sd-bus.h>

static sd_bus *g_bus;

static sd_bus *bus(void)
{
	if (!g_bus && sd_bus_open_user(&g_bus) < 0) {
		g_bus = NULL;
	}
	if (g_bus) {
		/* (the answers, read and let go: nothing waits on them) */
		while (sd_bus_process(g_bus, NULL) > 0) {
		}
	}
	return g_bus;
}

static void ask(const char *method, pid_t game)
{
	sd_bus *b = bus();
	if (!b || game <= 0) {
		return;
	}
	int r = sd_bus_call_method_async(b, NULL, "com.feralinteractive.GameMode", "/com/feralinteractive/GameMode",
		"com.feralinteractive.GameMode", method, NULL, NULL, "ii", (int)getpid(), (int)game);
	if (r >= 0) {
		sd_bus_flush(b);
		wlr_log(WLR_INFO, "games: GameMode asked to %s %d", method, (int)game);
	}
}

void desk_gamemode_begin(pid_t game)
{
	ask("RegisterGameByPID", game);
}

void desk_gamemode_end(pid_t game)
{
	ask("UnregisterGameByPID", game);
}
#else
void desk_gamemode_begin(pid_t game)
{
	(void)game;
}

void desk_gamemode_end(pid_t game)
{
	(void)game;
}
#endif
