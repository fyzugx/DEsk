#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The desk's own keys that shell.conf can move, "shortcut.<name> = <keys>"
 * (Super+Return, Ctrl+Alt+t, none): the table, read and matched with no
 * display and no keymap, so that tests/shortcuts.c can try it. What each
 * does is wm.c's (handle_keybinding). After PR #8, JBMolotov. */
enum desk_shortcut_action {
	DESK_SC_TERMINAL,       /* Super+Return: the terminal */
	DESK_SC_LOCK,           /* Super+L: the front door */
	DESK_SC_CLOSE,          /* Super+Q: the window in front (or the thing in your hand) */
	DESK_SC_NEXT_PROGRAM,   /* Super+Tab: the next program's windows */
	DESK_SC_FOLD,           /* Super+M: the window folded, or unfolded */
	DESK_SC_FULLSCREEN,     /* Super+F */
	DESK_SC_LEFT_HALF,      /* Super+Left */
	DESK_SC_RIGHT_HALF,     /* Super+Right */
	DESK_SC_DRAWER,         /* Super+D */
	DESK_SC_BOOKCASE,       /* Super+A */
	DESK_SC_CONTROL_PANEL,  /* Super+C */
	DESK_SC_POST_BOX,       /* Super+N */
	DESK_SC_CLIPBOARD,      /* Super+V */
	DESK_SC_SCREENS,        /* Super+P: the screens the next way round */
	DESK_SC_CAMERA,         /* Super+Shift+S: Print's camera */
	DESK_SC_SETTINGS,       /* none: Shell Settings */
	DESK_SC_DESK_PREVIOUS,  /* Super+Ctrl+Left: the desk before (more than one desk) */
	DESK_SC_DESK_NEXT,      /* Super+Ctrl+Right */
	DESK_SC_DESK_1,         /* Super+1 .. Super+4: that desk */
	DESK_SC_DESK_2,
	DESK_SC_DESK_3,
	DESK_SC_DESK_4,
	DESK_SC_MOVE_PREVIOUS,  /* Super+Shift+Ctrl+Left: the window in front to the desk before */
	DESK_SC_MOVE_NEXT,      /* Super+Shift+Ctrl+Right */
	DESK_SC_GAME_CHAT,      /* Super+Shift+G: while a game has the screen, the chat program in the
	                         * phone over it, or not (otherwise the key is the window's) */
	DESK_SC_GAME_SPACE,     /* Super+G: to the game space and back, as a console's home button
	                         * (a pad's middle button too) */
	DESK_SC_QUIET,          /* none: do not disturb, on or off (2026-12-16) */
	DESK_SC_KEEP_ON_TOP,    /* none: a paperweight on the window in front, or off it (2026-12-16) */
	DESK_SC_MAXIMIZE,
	DESK_SC_RESTORE,
	DESK_SC_TOGGLE_MAXIMIZE,
	DESK_SC_COUNT
};

/* the modifiers a shortcut is held with, all of them: Super+Q is not
 * Super+Shift+Q */
enum { DESK_SC_SUPER = 1, DESK_SC_ALT = 2, DESK_SC_CTRL = 4, DESK_SC_SHIFT = 8 };

struct desk_shortcut {
	uint32_t sym;    /* the key's keysym, in lower case; 0 for none */
	uint32_t mods;
};

/* A program started by keys of your own (2026-12-16): "launch.<keys> = <what>", what being a
 * program's desktop file id ("steam.desktop", started as the bookcase starts it) or a command line
 * (run by the shell). As many as DESK_LAUNCH_MAX. */
#define DESK_LAUNCH_MAX 24
#define DESK_LAUNCH_WHAT 256
struct desk_launch {
	struct desk_shortcut key;
	char what[DESK_LAUNCH_WHAT];
};

struct desk_shortcuts {
	struct desk_shortcut key[DESK_SC_COUNT];
	int n_launch;
	struct desk_launch launch[DESK_LAUNCH_MAX];
};

/* A key's name to its keysym in lower case (xkbcommon's names: Return,
 * Tab, Left, comma, F9...), 0 for no such key. */
typedef uint32_t (*desk_key_name)(const char *name);

/* The keys as they come. */
void desk_shortcuts_defaults(struct desk_shortcuts *s, desk_key_name name);

/* One line of shell.conf: action is what comes after "shortcut.", value
 * "Super+Return", "Ctrl+Alt+t" or "none". NULL if it is taken; else what
 * is wrong with it, and the table as it was. The keys another action had
 * are taken from it (*took is that action, else -1): the last line said
 * wins. */
const char *desk_shortcut_set(struct desk_shortcuts *s, const char *action,
	const char *value, desk_key_name name, int *took);

/* The action for sym (lower case) with exactly mods held; -1 for none. */
int desk_shortcut_match(const struct desk_shortcuts *s, uint32_t sym, uint32_t mods);

/* One "launch.<keys> = <what>" line: keys as a shortcut's ("Super+s"), what what is started. NULL if
 * it is taken, else what is wrong with it (and the table as it was). Its keys are taken from whatever
 * had them -- an action (*took is that action) or an earlier launch line (*took is -2, that line
 * gone) -- the last line said winning, as for the actions. A shortcut line takes its keys from a
 * launch line the same way (desk_shortcut_set, *took -2). */
const char *desk_launch_set(struct desk_shortcuts *s, const char *keys, const char *what,
	desk_key_name name, int *took);

/* The launch line for sym (lower case) with exactly mods held: its place in s->launch, -1 for none. */
int desk_launch_match(const struct desk_shortcuts *s, uint32_t sym, uint32_t mods);

/* "Super+Shift+s" as it is written for a person to read, from the keys a shortcut is held with (the
 * key's name given): "Super+Shift+S". Into out, n bytes; "" for none. */
void desk_shortcut_text(const struct desk_shortcut *k, const char *key_name, char *out, size_t n);

/* The action's name in shell.conf ("terminal"), NULL past the end. */
const char *desk_shortcut_name(int action);
