/* meson test: the table of the desk's keys (src/shortcuts.c), with keys
 * of its own so that it needs neither a display nor xkbcommon. After
 * PR #8, JBMolotov. */

#include "shortcuts.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

static const char *const KEYNAMES[] = { "Return", "l", "q", "Tab", "m", "f", "Left", "Right",
	"d", "a", "c", "n", "v", "p", "s", "t", "F9", "comma", "1", "2", "3", "4" };

static uint32_t key(const char *name)
{
	for (unsigned i = 0; i < sizeof KEYNAMES / sizeof *KEYNAMES; i++) {
		if (!strcasecmp(name, KEYNAMES[i])) {
			return i + 1;
		}
	}
	return 0;
}

int main(void)
{
	struct desk_shortcuts s;
	int took;
	desk_shortcuts_defaults(&s, key);
	/* as they come */
	assert(desk_shortcut_match(&s, key("Return"), DESK_SC_SUPER) == DESK_SC_TERMINAL);
	assert(desk_shortcut_match(&s, key("q"), DESK_SC_SUPER) == DESK_SC_CLOSE);
	assert(desk_shortcut_match(&s, key("s"), DESK_SC_SUPER | DESK_SC_SHIFT) == DESK_SC_CAMERA);
	assert(desk_shortcut_match(&s, key("s"), DESK_SC_SUPER) == -1);
	assert(desk_shortcut_match(&s, key("Left"), DESK_SC_SUPER) == DESK_SC_LEFT_HALF);
	/* the desks */
	assert(desk_shortcut_match(&s, key("Left"), DESK_SC_SUPER | DESK_SC_CTRL) == DESK_SC_DESK_PREVIOUS);
	assert(desk_shortcut_match(&s, key("3"), DESK_SC_SUPER) == DESK_SC_DESK_3);
	assert(desk_shortcut_match(&s, key("Right"), DESK_SC_SUPER | DESK_SC_CTRL | DESK_SC_SHIFT)
		== DESK_SC_MOVE_NEXT);
	/* every modifier held counts */
	assert(desk_shortcut_match(&s, key("q"), DESK_SC_SUPER | DESK_SC_SHIFT) == -1);
	assert(desk_shortcut_match(&s, key("Return"), DESK_SC_SUPER | DESK_SC_CTRL) == -1);
	assert(desk_shortcut_match(&s, 0, 0) == -1);
	/* Shell Settings has no key until one is given */
	assert(s.key[DESK_SC_SETTINGS].sym == 0);
	assert(!desk_shortcut_set(&s, "settings", "Super+comma", key, &took) && took == -1);
	assert(desk_shortcut_match(&s, key("comma"), DESK_SC_SUPER) == DESK_SC_SETTINGS);
	/* moved: the old keys do nothing */
	assert(!desk_shortcut_set(&s, "terminal", "Ctrl+Alt+t", key, &took) && took == -1);
	assert(desk_shortcut_match(&s, key("t"), DESK_SC_CTRL | DESK_SC_ALT) == DESK_SC_TERMINAL);
	assert(desk_shortcut_match(&s, key("Return"), DESK_SC_SUPER) == -1);
	/* names and modifiers in any case, and the other names for them */
	assert(!desk_shortcut_set(&s, "lock", "win+control+F9", key, &took));
	assert(desk_shortcut_match(&s, key("F9"), DESK_SC_SUPER | DESK_SC_CTRL) == DESK_SC_LOCK);
	/* none */
	assert(!desk_shortcut_set(&s, "fold", "none", key, &took));
	assert(desk_shortcut_match(&s, key("m"), DESK_SC_SUPER) == -1);
	/* the last line said wins, and the action it took the keys from has none */
	assert(!desk_shortcut_set(&s, "bookcase", "Super+d", key, &took) && took == DESK_SC_DRAWER);
	assert(desk_shortcut_match(&s, key("d"), DESK_SC_SUPER) == DESK_SC_BOOKCASE);
	assert(s.key[DESK_SC_DRAWER].sym == 0);
	/* what is refused leaves the table as it was */
	struct desk_shortcuts before = s;
	assert(desk_shortcut_set(&s, "terminal", "Shift+t", key, &took));      /* typing */
	assert(desk_shortcut_set(&s, "terminal", "t", key, &took));
	assert(desk_shortcut_set(&s, "terminal", "Super+Super+t", key, &took));
	assert(desk_shortcut_set(&s, "terminal", "Hyper+t", key, &took));
	assert(desk_shortcut_set(&s, "terminal", "Super+nosuchkey", key, &took));
	assert(desk_shortcut_set(&s, "terminal", "Super+", key, &took));
	assert(desk_shortcut_set(&s, "nosuchaction", "Super+t", key, &took));
	assert(!memcmp(&before, &s, sizeof s));
	/* every action has a name, and the table ends */
	for (int i = 0; i < DESK_SC_COUNT; i++) {
		assert(desk_shortcut_name(i) && *desk_shortcut_name(i));
	}
	assert(!desk_shortcut_name(DESK_SC_COUNT) && !desk_shortcut_name(-1));
	/* (2026-12-16) programs started by keys of your own: launch.<keys> = <what> */
	assert(!desk_launch_set(&s, "Super+s", " steam.desktop ", key, &took) && took == -1);
	assert(desk_launch_match(&s, key("s"), DESK_SC_SUPER) == 0);
	assert(!strcmp(s.launch[0].what, "steam.desktop"));
	assert(desk_launch_match(&s, key("s"), DESK_SC_SUPER | DESK_SC_SHIFT) == -1);
	assert(desk_shortcut_match(&s, key("s"), DESK_SC_SUPER | DESK_SC_SHIFT) == DESK_SC_CAMERA);
	/* one takes its keys from an action ... */
	assert(!desk_launch_set(&s, "Super+Shift+s", "flameshot gui", key, &took) && took == DESK_SC_CAMERA);
	assert(desk_shortcut_match(&s, key("s"), DESK_SC_SUPER | DESK_SC_SHIFT) == -1);
	assert(desk_launch_match(&s, key("s"), DESK_SC_SUPER | DESK_SC_SHIFT) == 1);
	/* ... and from an earlier launch line, which is gone */
	assert(!desk_launch_set(&s, "Super+s", "firefox", key, &took) && took == -2);
	assert(s.n_launch == 2 && desk_launch_match(&s, key("s"), DESK_SC_SUPER) == 1
		&& !strcmp(s.launch[1].what, "firefox"));
	/* an action's line takes its keys back */
	assert(!desk_shortcut_set(&s, "camera", "Super+Shift+s", key, &took) && took == -2);
	assert(s.n_launch == 1 && desk_launch_match(&s, key("s"), DESK_SC_SUPER | DESK_SC_SHIFT) == -1);
	assert(desk_shortcut_match(&s, key("s"), DESK_SC_SUPER | DESK_SC_SHIFT) == DESK_SC_CAMERA);
	/* refused: no keys, typing, nothing to start */
	struct desk_shortcuts kept = s;
	assert(desk_launch_set(&s, "none", "steam", key, &took));
	assert(desk_launch_set(&s, "Shift+s", "steam", key, &took));
	assert(desk_launch_set(&s, "Super+x", "   ", key, &took));
	assert(!memcmp(&kept, &s, sizeof s));
	/* as many as there is room for, and no more */
	char k[32];
	for (unsigned i = 0; s.n_launch < DESK_LAUNCH_MAX; i++) {
		snprintf(k, sizeof k, "%s+%s", i < 22 ? "Alt" : "Ctrl+Alt", KEYNAMES[i % 22]);
		assert(!desk_launch_set(&s, k, "true", key, &took));
	}
	assert(desk_launch_set(&s, "Super+Ctrl+Alt+t", "true", key, &took));
	/* written for a person */
	char t[64];
	struct desk_shortcut w = { key("s"), DESK_SC_SUPER | DESK_SC_SHIFT };
	desk_shortcut_text(&w, "s", t, sizeof t);
	assert(!strcmp(t, "Super+Shift+S"));
	struct desk_shortcut none = { 0, 0 };
	desk_shortcut_text(&none, "s", t, sizeof t);
	assert(!t[0]);
	puts("shortcuts: ok");
	return 0;
}
