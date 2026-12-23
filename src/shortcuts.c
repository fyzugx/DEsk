/* The table of the desk's keys that shell.conf can move (shortcuts.h).
 * After PR #8, JBMolotov. */

#include "shortcuts.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>

static const char *const NAMES[DESK_SC_COUNT] = {
	"terminal", "lock", "close", "next_program", "fold", "fullscreen", "left_half",
	"right_half", "drawer", "bookcase", "control_panel", "post_box", "clipboard", "screens",
	"camera", "settings", "desk_previous", "desk_next", "desk_1", "desk_2", "desk_3", "desk_4",
	"move_to_previous_desk", "move_to_next_desk", "game_chat", "game_space", "quiet",
	"keep_on_top", "maximize", "restore", "toggle_maximize",
};

/* as they come: Super and the key, but for the camera (Super+Shift+S, as
 * on other desks) and Shell Settings, which has none */
static const char *const KEYS[DESK_SC_COUNT] = {
	"Super+Return", "Super+l", "Super+q", "Super+Tab", "Super+m", "Super+f", "Super+Left",
	"Super+Right", "Super+d", "Super+a", "Super+c", "Super+n", "Super+v", "Super+p",
	"Super+Shift+s", "none", "Super+Ctrl+Left", "Super+Ctrl+Right", "Super+1", "Super+2",
	"Super+3", "Super+4", "Super+Shift+Ctrl+Left", "Super+Shift+Ctrl+Right", "Super+Shift+g", "Super+g",
	"none", "none", "none", "none", "none",
};

const char *desk_shortcut_name(int action)
{
	return action >= 0 && action < DESK_SC_COUNT ? NAMES[action] : NULL;
}

/* "Super+Shift+s" to the key and its modifiers; NULL, or what is wrong */
static const char *parse(const char *value, desk_key_name name, struct desk_shortcut *out)
{
	out->sym = 0;
	out->mods = 0;
	if (!strcasecmp(value, "none")) {
		return NULL;
	}
	char buf[128];
	if (strlen(value) >= sizeof buf) {
		return "too long";
	}
	snprintf(buf, sizeof buf, "%s", value);
	char *part = buf, *plus;
	while ((plus = strchr(part, '+')) && plus[1]) {
		*plus = '\0';
		uint32_t m = !strcasecmp(part, "Super") || !strcasecmp(part, "Logo")
				|| !strcasecmp(part, "Win") ? DESK_SC_SUPER
			: !strcasecmp(part, "Alt") ? DESK_SC_ALT
			: !strcasecmp(part, "Ctrl") || !strcasecmp(part, "Control") ? DESK_SC_CTRL
			: !strcasecmp(part, "Shift") ? DESK_SC_SHIFT : 0;
		if (!m) {
			return "not Super, Alt, Ctrl or Shift before a +";
		}
		if (out->mods & m) {
			return "a modifier twice";
		}
		out->mods |= m;
		part = plus + 1;
	}
	if (!(out->mods & (DESK_SC_SUPER | DESK_SC_ALT | DESK_SC_CTRL))) {
		/* a key alone, or with Shift, is typing */
		return "Super, Alt or Ctrl has to be held";
	}
	out->sym = *part && !strchr(part, ' ') ? name(part) : 0;
	if (!out->sym) {
		return "no such key";
	}
	return NULL;
}

/* the launch lines with these keys taken out, the rest kept in order; whether there were any */
static bool launch_drop(struct desk_shortcuts *s, const struct desk_shortcut *k)
{
	bool any = false;
	int n = 0;
	for (int i = 0; i < s->n_launch; i++) {
		if (s->launch[i].key.sym == k->sym && s->launch[i].key.mods == k->mods) {
			any = true;
			continue;
		}
		if (n != i) {
			s->launch[n] = s->launch[i];
		}
		n++;
	}
	s->n_launch = n;
	return any;
}

void desk_shortcuts_defaults(struct desk_shortcuts *s, desk_key_name name)
{
	s->n_launch = 0;
	for (int i = 0; i < DESK_SC_COUNT; i++) {
		if (parse(KEYS[i], name, &s->key[i])) {
			s->key[i].sym = s->key[i].mods = 0;
		}
	}
}

const char *desk_shortcut_set(struct desk_shortcuts *s, const char *action,
	const char *value, desk_key_name name, int *took)
{
	*took = -1;
	int a = -1;
	for (int i = 0; i < DESK_SC_COUNT; i++) {
		if (!strcmp(action, NAMES[i])) {
			a = i;
		}
	}
	if (a < 0) {
		return "no such action";
	}
	struct desk_shortcut k;
	const char *bad = parse(value, name, &k);
	if (bad) {
		return bad;
	}
	if (k.sym) {
		for (int i = 0; i < DESK_SC_COUNT; i++) {
			if (i != a && s->key[i].sym == k.sym && s->key[i].mods == k.mods) {
				s->key[i].sym = s->key[i].mods = 0;
				*took = i;
			}
		}
		if (launch_drop(s, &k)) {
			*took = -2;
		}
	}
	s->key[a] = k;
	return NULL;
}

const char *desk_launch_set(struct desk_shortcuts *s, const char *keys, const char *what,
	desk_key_name name, int *took)
{
	*took = -1;
	struct desk_shortcut k;
	const char *bad = parse(keys, name, &k);
	if (bad) {
		return bad;
	}
	if (!k.sym) {
		return "a launch line needs keys, not none";
	}
	while (*what == ' ' || *what == '\t') {
		what++;
	}
	size_t len = strlen(what);
	while (len && (what[len - 1] == ' ' || what[len - 1] == '\t')) {
		len--;
	}
	if (!len) {
		return "nothing to start";
	}
	if (len >= DESK_LAUNCH_WHAT) {
		return "too long";
	}
	for (int i = 0; i < DESK_SC_COUNT; i++) {
		if (s->key[i].sym == k.sym && s->key[i].mods == k.mods) {
			s->key[i].sym = s->key[i].mods = 0;
			*took = i;
		}
	}
	if (launch_drop(s, &k) && *took < 0) {
		*took = -2;
	}
	if (s->n_launch >= DESK_LAUNCH_MAX) {
		return "too many launch lines";
	}
	struct desk_launch *l = &s->launch[s->n_launch++];
	l->key = k;
	memcpy(l->what, what, len);
	l->what[len] = '\0';
	return NULL;
}

int desk_launch_match(const struct desk_shortcuts *s, uint32_t sym, uint32_t mods)
{
	if (!sym) {
		return -1;
	}
	for (int i = 0; i < s->n_launch; i++) {
		if (s->launch[i].key.sym == sym && s->launch[i].key.mods == mods) {
			return i;
		}
	}
	return -1;
}

void desk_shortcut_text(const struct desk_shortcut *k, const char *key_name, char *out, size_t n)
{
	if (!n) {
		return;
	}
	out[0] = '\0';
	if (!k->sym || !key_name || !*key_name) {
		return;
	}
	char name[64];
	snprintf(name, sizeof name, "%s", key_name);
	/* a letter as it is printed on its key */
	if (name[0] >= 'a' && name[0] <= 'z' && !name[1]) {
		name[0] = (char)(name[0] - 'a' + 'A');
	}
	snprintf(out, n, "%s%s%s%s%s", k->mods & DESK_SC_SUPER ? "Super+" : "",
		k->mods & DESK_SC_CTRL ? "Ctrl+" : "", k->mods & DESK_SC_ALT ? "Alt+" : "",
		k->mods & DESK_SC_SHIFT ? "Shift+" : "", name);
}

int desk_shortcut_match(const struct desk_shortcuts *s, uint32_t sym, uint32_t mods)
{
	if (!sym) {
		return -1;
	}
	for (int i = 0; i < DESK_SC_COUNT; i++) {
		if (s->key[i].sym == sym && s->key[i].mods == mods) {
			return i;
		}
	}
	return -1;
}
