#!/bin/sh
# install_boot_screen.sh FROM [--place-only] -- DEsk's boot screen, put in (2026-12-21/22; of the three made).
#
# Run by the installers, as root, after DEsk is installed. FROM is where DEsk installed its Plymouth theme
# (PREFIX/share/desk/plymouth): desk-clock, the desk's clock alone in the dark room, counting the start. It is
# put where Plymouth looks for themes (/usr/share/plymouth/themes). Where Plymouth already shows this computer's
# start -- it is there, and the kernel is started with "splash" (or Fedora's "rhgb") -- desk-clock is made the
# one it shows, with the initramfs made again so that it is there from the first moment
# (plymouth-set-default-theme -R: update-initramfs, dracut or mkinitcpio, as the system has it). Where Plymouth
# is not used, it is only put there, and it says how to use it.
#
# --place-only only put it there (the installers' --no-boot-screen)
#
# It switches only the first time it is put in. Run again (an update), it leaves the choice as it is: if it is
# the one shown and it changed, the initramfs is made again; switched away from, it is not switched back to. It
# says what was shown before, and how to go back to it.
set -eu
from=${1:-}
place_only=0
[ "${2:-}" = --place-only ] && place_only=1
# (DESK_TEST_THEMES, _CMDLINE, _SET_THEME: another folder, another kernel command line, another switcher -- for
# trying it without root)
themes=${DESK_TEST_THEMES:-/usr/share/plymouth/themes}
cmdline=${DESK_TEST_CMDLINE:-/proc/cmdline}
default=desk-clock
say() { printf '%s\n' "$*"; }

if [ -z "$from" ] || [ ! -f "$from/$default/$default.plymouth" ]; then
	say "  boot screens: none to put in (${from:-nothing given})"
	exit 0
fi

# put there: as it is now, and nothing left over from an older one
first=1
changed=""
for d in "$from"/desk-*; do
	[ -f "$d/$(basename "$d").plymouth" ] || continue
	name=$(basename "$d")
	case "$name" in desk-?*) ;; *) continue ;; esac
	[ -d "$themes/$name" ] && first=0
	if [ -d "$themes/$name" ] && diff -rq "$d" "$themes/$name" > /dev/null 2>&1; then
		continue
	fi
	mkdir -p "$themes/$name"
	rm -f "$themes/$name"/*
	cp -f "$d"/* "$themes/$name"/
	chmod 644 "$themes/$name"/*
	changed="$changed $name"
done
say "  $themes/desk-clock (DEsk's boot screen)"

# is Plymouth showing this computer's start?
set_theme=${DESK_TEST_SET_THEME:-}
[ -n "$set_theme" ] || for p in plymouth-set-default-theme /usr/sbin/plymouth-set-default-theme /usr/bin/plymouth-set-default-theme; do
	if command -v "$p" > /dev/null 2>&1; then
		set_theme=$(command -v "$p")
		break
	fi
done
in_use=0
# ("splash", openSUSE's "splash=silent" -- not its "splash=verbose", the start in words -- Fedora's "rhgb")
if [ -n "$set_theme" ] && tr ' ' '\n' < "$cmdline" 2> /dev/null | grep -qE '^(splash|splash=silent|rhgb)$'; then
	in_use=1
fi

if [ "$place_only" = 1 ] || [ "$in_use" = 0 ]; then
	if [ "$place_only" = 1 ]; then
		say "    not switched to (--no-boot-screen)"
	elif [ -z "$set_theme" ]; then
		say "    not switched to: Plymouth is not installed here"
	else
		say "    not switched to: this computer is not started with Plymouth's splash"
	fi
	if [ -n "$set_theme" ]; then
		say "    To use it: sudo plymouth-set-default-theme -R desk-clock"
	fi
	exit 0
fi

was=$("$set_theme" 2> /dev/null || true)
if [ "$first" = 0 ]; then
	# (put in before: the choice stays as it is)
	case " $changed " in
	*" $was "*)
		say "  boot screen: $was, changed; making the initramfs again..."
		"$set_theme" -R || { say "  boot screen: making the initramfs again failed (above)"; exit 1; }
		;;
	*)
		case "$was" in
		desk-*) say "  boot screen: $was, as it was" ;;
		*) say "  boot screen: ${was:-another}, as chosen (sudo plymouth-set-default-theme -R desk-clock"
			say "    for DEsk's)" ;;
		esac
		;;
	esac
	exit 0
fi
say "  boot screen: desk-clock, from the next start (was: ${was:-none}); making the initramfs again..."
if "$set_theme" "$default" -R; then
	say "  boot screen: done"
	if [ -n "$was" ] && [ "$was" != "$default" ]; then
		say "    To go back: sudo plymouth-set-default-theme -R $was"
	fi
else
	# (chosen, and only the initramfs not made -- or not chosen at all: the switcher stops before choosing
	# when the theme's plugin, Plymouth's "script", is not installed)
	now=$("$set_theme" 2> /dev/null || true)
	if [ "$now" = "$default" ]; then
		say "  boot screen: making the initramfs again failed (above). desk-clock is chosen, and shows once"
		say "    the initramfs is made again (sudo plymouth-set-default-theme -R);"
		[ -n "$was" ] && say "    or go back: sudo plymouth-set-default-theme -R $was"
	else
		say "  boot screen: not switched to (above; ${was:-the one before} is shown as it was). Plymouth's"
		say "    \"script\" plugin is needed for it; with that installed: sudo plymouth-set-default-theme -R desk-clock"
	fi
	exit 1
fi
