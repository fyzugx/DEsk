**English** | [日本語](README.ja.md) | [中文](README.zh.md) | [한국어](README.ko.md) | [Español](README.es.md) | [Français](README.fr.md) | [Deutsch](README.de.md)

# DEsk

**v0.3 (BETA)** -- the desk made your own, and a place to play: a game space beside the bookcase, where your games stand like boxed games under a TV; more than one desk; a blueprint to rearrange what stands at the back and to put the Control Panel, the clock and the bookcase together your way, with a choice of lamp, desk and front door; more on a window's corner; Shell Settings starting from a contents page; and a letter in the post box when there is a newer DEsk. v0.2 brought a calculator, a notebook, Print as a camera, picture-in-picture as an old phone, touch and a pen, and the Control Panel in four. See [RELEASE-NOTES.md](RELEASE-NOTES.md).

Homepage: https://fyzugx.github.io/DEsk/ -- the highlights, a desk you can try in your browser, the install steps and an FAQ.

I've created a Discord server!
You can also report bugs and submit ideas for new features here!
link : https://discord.gg/bscPSCsram

> **DEsk** is **D**esktop **E**nvironment and **desk** in one word -- a
> name that came from the Reddit community. It used to be called DeskWM:
> the commands are now `desk`, `desk-session`, `desk-settings` and so on, and
> what was set up for DeskWM (its settings, its data, `DESKWM_*` variables)
> carries over by itself.

A Wayland desktop for Linux in realistic skeuomorphism -- the kind iOS 6
had, where everything on the screen is drawn to look like the real thing.
Here the desktop is a desk.

Windows are sheets of paper on a walnut desk. The dock is a drawer, your
apps are filed in binders on a bookshelf behind the desk, notifications
arrive in a post box, and the system controls are a panel built into the
back of the desk. The room is ray-traced, and one desk lamp lights all of it.

![The desk: two programs on paper, the clock, the Control Panel at the back left and the post box at the back right](docs/screenshots/desk.jpg)

> **Status: beta.** DEsk is used day to day on its author's machines and has
> been checked carefully (see [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md),
> section 9), but it is still early days: expect rough edges, and expect
> things to change. Your settings and data will be carried forward.

## Install

Download the latest release from the
[Releases page](https://github.com/fyzugx/DEsk/releases) and unpack it (or
clone this repository). Then, in its folder, run the line for your system:

**Debian 13**

```sh
sudo sh scripts/install_debian.sh
```

**Ubuntu 24.04 / 26.04** (and Linux Mint, Pop!_OS)

```sh
sudo sh scripts/install_ubuntu.sh
```

**Arch Linux** (and EndeavourOS, Manjaro, CachyOS)

```sh
sudo sh scripts/install_arch.sh
```

**Fedora 43 / 44** (and Nobara)

```sh
sudo sh scripts/install_fedora.sh
```

**openSUSE Tumbleweed** (and Slowroll)

```sh
sudo sh scripts/install_opensuse.sh
```

Then log out and choose **DEsk** on the login screen.

**NixOS**: a flake kept by the community is in `packaging/nix`; its README
says how to add it to your system.

- It shows what it will install and asks first. `--yes` takes the suggested
  answers; `--no-apps` installs DEsk without the recommended programs.
- The first login draws the room once: a few seconds on a GPU, longer
  without one. After that it starts at once.
- To update, get the new release and run the same line again. Your settings
  are kept.
  A DEsk put in by its installer also gets a letter in the post box when a
  newer release is out: **Update**, on the back of its corner, opens a terminal
  that fetches it from DEsk's releases on GitHub, checks its SHA-256 (that it
  came whole), and runs its installer with the options you used (the password
  is asked for there). Shell Settings has **Look for a newer DEsk now** and
  **Update** too, and its "Tell me when there is a newer DEsk" turns the daily
  look off; only the list of releases is read from github.com.
- Something went wrong? See [Reporting a problem](#reporting-a-problem).

### Uninstall

Log out of DEsk, and from another desktop (or a text console), in the
folder you installed it from:

```sh
sudo sh scripts/uninstall.sh
```

It shows what it will remove and asks first: DEsk's programs and files,
"DEsk" on the login screen, its settings for the whole machine
(`/etc/xdg/desk`), and the wlroots the installer built for it
(`/opt/desk-wlroots`, on Ubuntu, Arch and some Fedoras; `--keep-wlroots`
leaves it). The packages the installer brought from your distribution stay,
since other programs may use them, and so does everything of yours: to
remove that too, `rm -rf ~/.config/desk ~/.local/share/desk
~/.local/state/desk ~/.cache/desk`.

More options, building by hand and running DEsk in a window are under
[Build](#build) and [Run](#run).

## What's on the desk

Nothing here is a symbol for a thing on a desk. As in the realistic
skeuomorphism of iOS 6, each is drawn to look like the real thing set down
there -- its material, the light on it, its shadow and the wear of use.

- **Windows are paper.** Each window sits on a cream sheet with real fibre,
  thickness and a dog-eared corner. Hold the pointer on the corner and it
  lifts to show what is printed on the back: **Fold** (minimize: folded
  like a letter and left on the desk, under the windows as paper put down
  is), **Unfold / Refold** (maximize and restore), and **Discard** (close:
  crumpled into a ball and tossed).
  Dragging an edge pulls more paper out from behind the sheet.
  Under those on the back of the corner: **Paperweight** (the sheet stays
  over the others), **Tracing paper** (see through it), **Favorite** (into
  the bookshelf's favourites) and **Photocopy** (what is on it, saved and on
  the clipboard). Shell Settings' Window corners chooses how the corner
  goes: rolled back over the sheet, as made; simple, the marks on the
  sheet's heading; or classic, as in v0.1. A program's first window comes up
  where its last one was closed.
- **The drawer is the dock.** Pull the brass handle (or press `Super+D`).
  A window down over the handle? Click its bottom edge and it lifts off
  the handle; click again to lay it back down.
  It holds the things you put in it: any app, or a folded window. Out of
  the box it holds DEsk's standard programs (below) and a screwdriver that
  opens Shell Settings.
- **The bookshelf holds your apps** (`Super+A`, or the ALL APPS plate).
  Each category is a ring binder whose sheets fan from a single ring.
  Take a sheet and it is carried down to the desk, where the app's window
  opens on it. At the end of the row stands an **ALL APPS index book**:
  every program from A to Z, with thumb tabs and a line at the top of the
  page to type into (input methods via IBus work).
- **The game space** is on the wall to the right of the bookshelf (the GAMES
  plate under the clock, or `Super+G`): a TV, and under it a low shelf where
  your games stand like boxed games -- those of the game launchers you have,
  and any program you put there. Take a case out and it opens like a book
  (how long you have played, a note of your own); take its disc to the
  console and you go into the TV, the game on the whole screen, while the
  desk behind it rests. The Super key alone steps back out, and a click on
  the TV goes back in. Shell Settings' GAMES sets the TV, the other screens,
  tearing and variable refresh, and a push-to-talk key.
- **The post box is the notification centre** (`Super+N`). Letters show the
  sender and subject, and a letter taken out lies on the desk, where you
  can carry it anywhere, or click it to put it away.
  On a letter's corner, READ opens it out in front of the box and, with two
  or more, Discard all throws them all away; hang the DO NOT DISTURB card on
  the box and letters come in without a sound. When there is a newer DEsk, a
  letter says so, and its Update runs the installer for you (once a day DEsk
  reads the list of its releases from github.com and sends nothing; Shell
  Settings turns it off).
- **The Control Panel** (`Super+C`) is a valve-era machine built into the
  back of the desk: real meters, a volume knob, network and Bluetooth
  levers, a fader for the room's lamp and one for the screen's own
  backlight (on a laptop, through logind; the brightness keys work too),
  a key to unlock the power buttons, and the system tray as paper slips
  under it (more than fit, and the wheel slides the row along).
- **A desk calendar, a desk memo pad and a clock** stand on the shelf. The
  calendar has a notebook of plans and to-dos, and notes are peeled off and
  stuck onto the day. The memo pad is taken down the same way and written
  on (IBus works there too); its sheets turn over the wire. The clock
  shows the seconds small beside the minutes, under two lamps that light
  only while a camera or a microphone is in use.
  Among the pages the clock's keys can show is an ALARM, and a day in the
  calendar's notebook can hold more than five things to do.
- **The front door is out in the real world.** The lock screen's door has
  the hour's light -- the sun worked out from your time zone's city, the
  porch lamp coming on at dusk -- and, if you let it ask open-meteo.com for
  that city's weather (only its latitude and longitude are sent), the
  weather: rain darkening the brick and streaking past the lamp, snow
  settling on what faces up, fog, lightning. And on certain days of the
  year the door and the clock have something more for you -- there is no
  setting for it; what it is, you will see on the day (give Shell Settings
  your birthday, and that is one of them). Esc stops it.
- **Light.** The room (desk, shelf, console, post box) is ray-traced on the
  GPU (GLES 3), with a CPU tracer as the fallback, and cached per screen
  size. Everything drawn over it is lit by the same lamp. At login the room
  starts dark and the lamp comes up as the room is made, while the clock
  counts how far in glowing red.
- **Sizes are in points.** A bigger screen is a bigger desk, not bigger
  things.
- **More than one screen.** The desk is on one screen; every other shows
  more of the desk's boards, running on from it, for windows to lie on. A
  new window comes onto the screen the pointer is on, Unfold and full
  screen fill the screen the window is on, a window folded there lies
  folded at the front of that screen, and nothing the desk's own
  screen does -- the drawer, turning to the bookshelf -- moves what lies on
  the others or takes it out of reach. A screen taken away puts its
  windows on one that is left.
- **More than one desk**, when you want them (Shell Settings' Desks): up to
  four, side by side, a leather tab for each at the left edge of the screen.
  A tab, `Super+1` to `4`, or three fingers across the bare desk slide the
  row along with all its paper, while what stands at the back stays where it
  is.
- **The touchpad is a hand.** Three fingers do to the window under the
  pointer what a hand does on a touch screen -- thrown to a side it lies on
  that half, down it folds, up the windows spread out, closed together it is
  thrown away -- and four turn to the drawer, the bookshelf, the Control
  Panel and the post box. Pinches reach programs, to zoom.
- **Make it your own.** Shell Settings' LAYOUT opens the blueprint: the desk
  drawn on sheets of blueprint paper laid over it. Carry the Control Panel,
  the clock or the post box to another's place; put the Control Panel
  together (its lid, switches, parts and sizes, and buttons of your own),
  and the clock (its case, display and keys); order and colour the binders,
  and choose what stands on the bookshelf's lower shelf, photo frames with
  your own photos among them; make the drawer longer or deeper. Sign the
  title block and the desk is built that way. Shell Settings also moves the
  lamp (near right, near left or the middle), makes the desk of wood, metal,
  plastic or stone, and chooses the front door.
- **X11 apps** run through Xwayland, and windows that draw their own frames
  sit on paper too.
- **The screen lock is the front door** (`Super+L`, or logind): you walk
  up to it at night, close enough to touch, traced in 3D with its own
  lamps and soft shadows. Your picture and name are on the board hung on
  it, the password goes in at the brass plate, the key beside it; on
  Return (or a click on the key) you lean in and turn the key. Let in, it
  goes round, the door swings open, you walk through into the room and sit
  down at the desk; told no, it will not turn. Locking is the same run
  backwards -- out of the room, the door shut, the key turned -- from
  `Super+L` or the blue LOCK button on the Control Panel. Checked with
  PAM, as at login.
- **Seven languages.** Everything DEsk prints itself, and the names of
  programs, are in English, Japanese, Chinese (simplified), Korean,
  Spanish, French or German: the locale's, or `language = en | ja | zh |
  ko | es | fr | de` in `~/.config/desk/shell.conf` (or the Shell Settings
  app), and switch live. The calendar is printed as one sold there is,
  and Chinese and Korean are set in their own cut of the CJK faces.

## Standard programs

DEsk is meant to be installed as a whole desktop, like GNOME or KDE, so it
picks a standard program for each job the desk has: a terminal, a web
browser, a file manager and a text editor. The drawer's things and
`Super+Enter` open them. For each job, the first of these that is there:

1. `app.terminal`, `app.browser`, `app.files`, `app.editor` in `shell.conf`
   (a `.desktop` id),
2. the default-applications lists in the freedesktop.org order:
   `~/.config/desk-mimeapps.list` (DEsk only), `~/.config/mimeapps.list`
   (what Shell Settings' Default programs, xfce4-mime-settings, writes), and
   the same two in the system's folders, ending with the
   `desk-mimeapps.list` installed with DEsk -- the same answers xdg-open
   and GIO give,
3. the standard set, classic GTK programs first: Xfce Terminal, Firefox
   ESR, Thunar, DEsk's Notepad (then MATE Terminal, Caja, Mousepad, and so on),
4. any program filed under the right category.

## A tour

| | |
| --- | --- |
| ![The turned-down corner of a window, with Fold, Unfold and Discard on its back](docs/screenshots/corner.jpg) | ![The drawer pulled out under the desk, with its five things on green felt](docs/screenshots/drawer.jpg) |
| The corner of every window: Fold, Unfold, Discard. | The drawer: the dock. |
| ![A window folded into a packet and left on the desk](docs/screenshots/folded.jpg) | ![The bookcase: eight binders, the ALL APPS book, the calendar, memo pad, clock and post box](docs/screenshots/bookcase.jpg) |
| A folded window, lying on the desk under the others. | The bookcase behind the desk. |
| ![The ALL APPS book open at A to D](docs/screenshots/book.jpg) | ![The ALL APPS book searching for "term"](docs/screenshots/book-search.jpg) |
| ALL APPS, every program from A to Z ... | ... and a line to type into. |
| ![The Control Panel: meters, levers, the volume knob and the power keys](docs/screenshots/control-panel.jpg) | ![The post box, open, with letters in it](docs/screenshots/post-box.jpg) |
| The Control Panel. | The post box: notifications. |
| ![The desk calendar at October, beside its binder of sticky notes](docs/screenshots/calendar.jpg) | ![Shell Settings, System tab: each row names the program it opens](docs/screenshots/shell-settings.jpg) |
| The desk calendar and its notes. | Shell Settings. |

## Documentation

- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) -- how DEsk is built: the
  programs, the compositor, the ray-traced room, threads, files.
- [docs/MODDING.md](docs/MODDING.md) -- changing DEsk: words and languages,
  settings, borrowed programs, sounds, the room, things on the desk.
- [docs/CONFIGURATION.md](docs/CONFIGURATION.md) -- every setting, file and
  environment variable.
- [RELEASE-NOTES.md](RELEASE-NOTES.md) -- what is in v0.3 and the versions before it,
  and what is known not to work yet.

## As a desktop

DEsk draws the desk; the work done on it is done with free software that
already exists. It reaches completeness by borrowing, and keeps a firm line
between what it makes and what it borrows:

| | DEsk makes | both: DEsk draws it, something else does the work | borrowed |
| --- | --- | --- | --- |
| what | what is drawn as the room and handled as its things; what only the compositor can do | | programs, system settings panels, background helpers |
| examples | windows as paper, the drawer, the bookcase, the clock, the Control Panel, the post box, the front door, the calendar and memo pad, the calculator, the notepad (a text editor); keyboard, pointer and their keys (volume and media keys too), the screens and their power, remembering their arrangement, going idle, the lock; Shell Settings | volume knob and mute (PipeWire/PulseAudio), brightness (logind), Wi-Fi and Bluetooth levers, the post box (the desk is the notification daemon), the tray's slips (the applets' own items), the clock's MEDIA page (MPRIS), screenshots (grim for the whole screen and the window in front; Print's camera cuts its own from the screens held still), films (the desk hands over the screen's frames; ffmpeg makes the film), the input method (a bridge to IBus) | network connections, Bluetooth devices, sound devices, display arrangement, printers, the look of other programs, default programs, disks, polkit agent, keyring, portals -- and the programs themselves |

The rule for new cases: make what is drawn as part of the room, what can only
be done inside the compositor, and a tool for the desk where it belongs in that
world (the calculator, the notepad), leaving the borrowed ones to choose from;
otherwise find an existing program that
works as it is under a wlroots compositor, and make something only as a
last resort. KDE's System Settings and kcmshell (which do not work outside
Plasma), Xfce's and MATE's X11-only dialogs, and Xfce's display and
appearance dialogs (which need xfsettingsd, and xfsettingsd overwrites
GSettings with Xfce's defaults as it starts) are not used.

```sh
sudo sh scripts/install_debian.sh     # DEsk and the whole set (install_ubuntu.sh, install_arch.sh, install_fedora.sh, install_opensuse.sh)
sh scripts/install-desktop.sh         # only the programs (shows them, then asks for sudo)
sh scripts/install-desktop.sh --extras   # and the office suite, mail...
```

`install-desktop.sh` works with apt, dnf, pacman and zypper. On Debian and
Ubuntu the same set is also one package:
`equivs-build packaging/debian/desk-desktop.equivs`.

| For | What comes |
| --- | --- |
| terminal, files, text | Xfce Terminal, Thunar (with tumbler and thunar-volman), DEsk's Notepad (Mousepad is installed too) |
| the web | Firefox (Firefox ESR on Debian, the snap on Ubuntu) |
| pictures, documents, music and video | Ristretto, Atril, Parole |
| tools | Engrampa, GNOME Disks |
| networks, Bluetooth, sound | NetworkManager with its applet and editor, Blueman, PipeWire, pavucontrol |
| displays, looks, defaults | Xfce's Display settings (xfce4-display-settings, opened through DEsk's `desk-display-settings`; else wdisplays), nwg-look (GNOME Tweaks on Ubuntu 24.04 and Fedora), Xfce's MIME settings |
| printing | system-config-printer, CUPS |
| notices | udiskie (memory sticks mounted, with a letter), poweralertd (low battery; batsignal on Arch; none on Fedora or openSUSE), package-update-indicator (updates; Debian and Ubuntu) |
| looking after the machine | the Disk Usage Analyzer (baobab), LXQt's date and time and users (with its translations, lxqt-admin-l10n, on Debian and Ubuntu; not on openSUSE), Mugshot (your name and picture), Seahorse (passwords and keys; where KWallet is installed, it keeps the passwords, gnome-keyring is not added, and Debian and Ubuntu get KWallet Manager in Seahorse's place), GNOME's Software (adding and removing programs), Déjà Dup (backups), Xfce Task Manager, CPU-X (about this computer) -- each in the seven languages; where one is not installed, the one used before (QDirStat, gnome-packagekit, Back In Time, hardinfo2) opens instead; no Mugshot on Fedora |
| passwords | MATE's polkit agent, GNOME Keyring |
| plumbing | xdg-desktop-portal (wlr, gtk), Xwayland, xdg-user-dirs, xdg-utils, wl-clipboard, grim, ffmpeg, curl |
| looks | Qt's GTK platform theme, so Qt programs match the GTK ones |
| typing and fonts | IBus (and Mozc for Japanese), Noto (CJK, emoji), the URW base 35, Klee One (not on Arch, Fedora or openSUSE) |
| `--extras` | LibreOffice (drawn with GTK), Thunderbird, Galculator, Xfce Task Manager, Simple Scan |

The classic GTK programs of Xfce and MATE come first because they are the
kind of window the desk's paper is cut for -- a menu bar, plain tools and
the document -- and they are light, start quickly and run on Wayland as
they are. GTK 3 asks the compositor for its frame through KDE's
server-decoration protocol, so they lie on DEsk's paper with its printed
heading and no GTK title bar. Windows with a header bar (GNOME's programs,
Firefox) keep their own frame, inside a paper margin.

Shell Settings (`desk-settings`) holds DEsk's own settings -- windows, the
size of things, how much is drawn, language, clock, your birthday and the
weather, when the screen goes
off and whether the desk locks then -- on its Shell tab, and on its System
tab rows that open the borrowed programs (network, Bluetooth, sound, displays, printers, the look
of other programs, default programs, disks, disk usage, colour profiles, the
input method, date and time, your name and picture, users, passwords and keys,
adding and removing programs, backups, what the computer is doing, and the
Experience Index), classic-looking programs first, each with the program's
own icon and its name -- "Displays (wdisplays)" -- so you can see what does
the setting. A row whose program is not installed is printed faint with the
package to install, by this distribution's name. The two tabs sit on the
sheet like a folder's index tabs, and in each pocket is a wire-bound pad
with a sheet to each part of the form and a sticky note on each sheet's
edge; taking hold of a note turns the sheets over the wire to it, as on the
desk calendar (Page Up and Down too). Changing tab (a click, Ctrl+Tab or
Ctrl+Page Up/Down) draws the other pad up out of the folder from below, and
the pad comes up the same way when the window opens. Your settings are kept
in `~/.config/desk/shell.conf`, which Shell Settings writes the first time you
change one (you can also write it yourself); until then the machine's defaults
(`/etc/xdg/desk/shell.conf`, from the installer) and DEsk's own hold. Every
setting is in [docs/CONFIGURATION.md](docs/CONFIGURATION.md).

Started as a session (`desk-session`, from a login screen), DEsk tells
D-Bus and systemd where its display is, runs the XDG autostart entries
(leaving out the ones that would fight it, such as another notification
daemon or an X screen locker), and starts an authentication agent, the
keyring, the input method and the network applet with whichever free
program for each is installed. The input method's candidates come up under
the text being written -- in a program's window as on the desk's own pages --
and leave the keys where they are. It turns the screen off when nobody is at the
desk (locking first, by default), lets video players keep it on, and
speaks wlr-output-management (wdisplays, wlr-randr, kanshi), remembering a
display tool's arrangement for each set of screens; a screen turned off there
can be turned on there again. Logging out, restarting
and powering off ask every window to close first, so a program with unsaved
work can ask about it; a window that does not close holds it up and is put in
front.

Shell Settings also sets what only a Wayland compositor can: tap to click,
natural scrolling, pointer speed and left-handed buttons (through libinput),
the keyboard layout, a second layout and the keys that change to it, and key
repeat -- applied at once to what is plugged in.

How much the desk draws is a setting too, Graphics: Ultra (the room traced
finer, and wider where a GPU can, and nothing drawn coarser while it moves),
High (as made, the default), Medium, Low,
and 2D Fallback -- for a machine without a GPU or a virtual machine rendering
on its CPU: no shadows, nothing fading, blurred or moving, nothing ray-traced
as it moves, and the room traced once, small and plain. On two CPU cores
without a GPU the first start goes from nearly ten minutes to about a quarter
of a minute, and a frame from 2 ms to 0.5 ms. The installer takes a quick look
at the machine (`desk-index --suggest`: the graphics, or the processor, for a
couple of seconds, the threads and the memory, and how long the processor takes
to draw a sheet of paper folding) and picks the level for it, as the machine's
default (`/etc/xdg/desk/shell.conf`); each user's own choice wins.

Where the screen is drawn by the processor -- no GPU, a virtual machine without
3D, a GPU without its driver -- the desk runs in 2D Fallback unless you choose
a level yourself, and says so: a letter in the post box (check the graphics
drivers, or the virtual machine's settings) and a line in red beside Graphics
in Shell Settings. 2D Fallback is the same desk with its effects off, not a
second one, its room traced at a sample a pixel and softened; what is read on
it -- text, figures, buttons, needles -- is drawn at the screen's own
resolution at every level, the room alone as small as the level. And a first
start, which traces the room from nothing, leaves a letter in the middle of
the desk saying it may take a minute or two, more on some machines, and that
the desk can be used meanwhile.

It is meant to stay light on old machines. Measured on a machine held to
about a 2010 laptop's pace (a quarter of a core each on two cores, 2 GB, no
GPU for the room): a later login shows the desk in under half a second and
has the light on in 1.4 s; the very first one, which has to trace the room
on the processor, shows a soft first look and the light within seven
seconds instead of a minute and a half in the dark; folding a sheet costs
5 ms a frame at Low. The traced room is kept across updates, and paper in
motion is drawn finer or coarser by the level (whole at High, half at Low).

Programs on the desk are dressed for it too: DEsk's own icons, drawn to look
like the real things set down on the desk, the way iOS 6 drew them -- manila
card folders with papers in them, a typed page with its corner turned down, a
letter signed in blue ink, a ledger, slides in their mounts, instant photos,
a record sliding out of its sleeve, a film slate, a taped carton for an
archive, a deck of punched cards for a program, a block of wood type for a
font, a wire wastebasket you see through, a brass globe for the network, a
drive in its aluminium case -- with the grain of paper, card, wood and
brushed metal and the shadows they cast; and a GTK theme of paper, ink and
brass, for GTK 3 and GTK 4 (the GTK 4 one by VKOWinHecker201). They are set
in a dconf layer of DEsk's own over the user's, so another desktop on the
same machine keeps its look.

Programs made with libadwaita (most of GNOME's, such as Files and
Calculator) do not follow GTK themes. To put them on paper too, add this
line to `~/.config/gtk-4.0/gtk.css` (it then applies in every desktop you
use; remove the line to undo it, and if DEsk went in with another
`--prefix`, the path is under that):

    @import url("file:///usr/local/share/themes/DEsk/gtk-4.0/paper.css");

When something on the desk gets stuck: Ctrl+Alt+Del twice puts everything
of the desk's own away and draws it all again (the windows stay as they are);
three times logs out. `desk-ctl reset` and `desk-ctl logout` do the same from
a terminal or another VT.

### The DEsk Experience Index

`desk-index` rates the machine at what the desk asks of it, the way the
Windows Experience Index did: processor, memory, 2D graphics (the desk's
own drawing), 3D graphics (the room's shader, checked against the CPU) and
disk, each 1.0-9.9, on brass-rimmed meters; the base score is the lowest.
`desk-index --text` prints the same in a terminal.

## Requirements

The simplest way is the installer for your distribution (below), which
brings everything. To build it yourself:

- wlroots 0.18 (Debian 13 has it, Fedora 43 and later as `wlroots0.18`, openSUSE
  Tumbleweed as `wlroots-0_18`;
  Ubuntu 24.04 has 0.17, Ubuntu 26.04 only 0.19 and Arch only 0.20, so the
  installers build 0.18.3 from its release into `/opt/desk-wlroots`, used by
  DEsk alone through its run path)
- wayland, wayland-protocols, xkbcommon, cairo, pixman, fontconfig, libdrm, PAM
- libsystemd (optional): the notification daemon and the system tray.
  Build with `-Dpost=disabled` to leave them out.
- libpulse (optional): the desk's sounds (`-Dsound=disabled`)
- libinput (optional): touchpad and mouse settings
- EGL, GLES, gbm (optional): ray-trace the room on the GPU. Without them
  the CPU does it.
- Xwayland and xcb (optional): X11-only apps.
- Fonts: the URW base 35 (`fonts-urw-base35`) and Noto CJK
  (`fonts-noto-cjk`); `fonts-klee` for the memo pad.
- At run time: `grim` for screenshots, `ffmpeg` for films, `curl` for the weather at the door.

### Minimum and recommended

Measured with the CPU, GPU and memory cut down (`systemd-run` CPUQuota and
MemoryMax, `taskset`; nested, 1440x900, the same hand moves every run).
Once the room is traced, even one core without a GPU dropped no frames; a
frame costs about 2 ms. Only the first login traces the room: 6-9 s on a
GPU, a few minutes without one, as the room is laid from pictures made in
advance (then it is cached).

| | minimum | recommended |
| --- | --- | --- |
| CPU | 2 x86-64 cores (1 works) | 4 cores or more |
| memory | 4 GB (DEsk itself about 370 MB without a GPU, 530-700 MB with one, up to about 900 MB at Ultra on 1920x1080) | 8 GB or more |
| GPU | none needed (a long first login) | OpenGL ES 3.0 with GBM (Mesa Intel, AMD, Nouveau; VMware's SVGA3D) |
| screen | 800x600 (the whole room shrinks; small labels get very small) | 1366x768 or more (1440x900 is the size it was designed at) |
| disk | about 1.5 GB (`--bare`; `--no-apps` adds what Shell Settings opens) | 2.5-3 GB with the whole set |
| system | Debian 13, Ubuntu 24.04 / 26.04 LTS, Arch Linux, Fedora 43 / 44, openSUSE Tumbleweed | the same |

The memory is what DEsk itself held after 10-40 minutes of use (nested, the
screen put together on the CPU; 2026-12-02). It levels off within a few
minutes and stays there.

## Build

```sh
meson setup build
meson compile -C build
```

## Run

Inside your current session, as a window:

```sh
./build/desk -s foot
```

As a session of its own, picked from the login screen (GDM, SDDM, LightDM,
Plasma Login Manager), use the installer for your system
([Install](#install)). All five take the same options:

```sh
sudo sh scripts/install_debian.sh              # or install_ubuntu.sh, install_arch.sh, install_fedora.sh, install_opensuse.sh
sudo sh scripts/install_debian.sh --no-apps    # DEsk, what it needs and what Shell Settings opens
sudo sh scripts/install_debian.sh --bare       # DEsk and what it needs, no programs (containers)
sudo sh scripts/install_debian.sh --prefix /opt/desk
sudo sh scripts/install_debian.sh --no-boot-screen   # leave the computer's start as it is
```

`sh scripts/install_session.sh` picks the right one by itself and keeps what
it says in `~/.local/state/desk/install.log`. Each installer does the same
(derivatives such as Mint, Pop!_OS, EndeavourOS, Manjaro, CachyOS and Nobara are recognised):
packages, a release build in `build-install`, the PAM file, the login entry,
DEsk's boot screen, and the removal of what the old name, DeskWM, left behind
(after asking). The boot screen is a Plymouth theme, `desk-clock`: the desk's
clock counting in the dark as the computer starts. Where Plymouth already shows
the start, it is switched to the first time (`--no-boot-screen` only puts it
there).
Every program Shell Settings' System tab opens is installed, `--no-apps` or
not, and at the end `desk-settings --check` lists what each row opens (or
which package would bring it).
On other distributions, install the requirements and run `scripts/install.sh`.
Or from a TTY: `desk-session`.

To update, get the new copy and run the installer again the same
way ("this updates it", it says): what is installed is replaced, the last build
is reused (or made afresh when it cannot be), and your settings and the traced
room stay. All the installer says is also kept in
`~/.local/state/desk/install.log` (the last run's) -- the thing to look at, or
send, if it stops part way. A copy made for passing round carries SHA256SUMS,
and the installer checks every file against it before building: a copy damaged
on its way says which files are wrong and stops (copy it again; if a fresh copy
is damaged too, suspect the machine's memory or disk -- memtest86+). A Japanese
locale gets the Mozc converter among the suggested programs; IBus itself is
installed for everyone but only runs for languages typed through an input
method, or when one is set up.

The first start at a new screen size spends a little while ray-tracing the
room, on the GPU the screen is drawn with: the desk first, then the bookcase,
the Control Panel and the post box, each there to turn to as soon as its
picture is, and last the films of the camera moves to them (until a film is
done, the move to its view is a cut). Each part is cached as it is done, so a
first start cut short picks up where it stopped. What DEsk says as it runs is
kept in `~/.local/state/desk/session.log` (the session before in
`session.log.old`); its `desk: room:` lines say what the room was traced on
and how long each part took -- the thing to send if a start is slow. A GPU
is tried once, in a child process, before the room is traced on it; one that
fails says why (`failed its trial: ...`), and the processor traces the room
instead -- at High's quality even where Ultra is chosen, Ultra's being a
GPU's to trace.

## Keys

| Key | |
| --- | --- |
| `Super+Enter` | terminal |
| `Super+Q` / `Alt+F4` | close the focused window |
| `Super+M` | fold / unfold the focused sheet |
| `Super+D` | open / close the drawer |
| `Super+A` | look up at the bookshelf |
| `Super` (alone) | the same as `Super+A`, when it is pressed and let go with no other key, click or wheel in between (not held longer than a second and a half, not while a window has asked for every key, at the front door, or while something on the desk is being typed into). Shell Settings, Keyboard and pointer, turns it off |
| `Super` held a moment | the key card: the desk's keys as shell.conf has them, your own too, printed on a card; let go and it goes down |
| `Super+C` | the Control Panel |
| `Super+N` | the post box |
| `Super+G` | the game space; in a game, out to the wall, and the same again back in (a controller's home button too) |
| `Super+F` | the focused window on the whole screen, and back (games) |
| `Super+Left` / `Super+Right` | the focused window on the left / right half of its screen; the same key again puts it back (or let go of a window at the left or right edge of the screen) |
| `Alt+Tab` (Alt held) | every window spread out over the desk, the folded ones too, each labelled with its program's icon and name; `Tab` and `Shift+Tab` go round them last used first, the arrows go to the next one that way, or point at one. Let go of Alt (or `Enter`, or click) to go there, `Esc` (or click the desk) to put them back. A quick `Alt+Tab` goes back to the window before, without spreading them |
| `Super+Tab` / `Alt+F1` | cycle windows (one on the whole screen goes back to its sheet first); folded ones, on the desk or in the drawer, are unfolded when their turn comes |
| `Esc` | back to the desk |
| brightness keys | the screen's backlight (or, with none, the lamp) |
| volume, mute and media keys | the mixer and the player playing (as the clock's MEDIA page) |
| `Print` | a camera put up to your eye, the screen held still as it was and seen through its viewfinder -- the screen a little smaller in the dark, its edge glass, the viewfinder's green display under it: drag out an area and the light falls on it, let go for the shutter. The camera at the foot of the screen has a mode dial (an area, a window, a screen: point at one and click), a self-timer (2 or 10 seconds, the screen yours meanwhile) and a power lever to put it down. `Enter` or the space bar is its shutter button; `Esc` or the right button gives up |
| `Shift+Print` | a film: the camera put up with a tape in it (click the slot on its back to put one in or take it out). Its shutter starts recording the area, window or screen, sound and all, the clock showing how long it has run; Print again, or a click on the clock's face, stops. An .mp4 in Videos/Screencasts |
| `Ctrl+Print` / `Alt+Print` | screenshot of the whole screen / of the window in front. While a film is being made, any Print stops it |
| `Super+Shift+S` | the same as `Print`: the camera put up to your eye (the key other desktops use for a part of the screen) |
| `Super+L` | lock the screen: the front door; type the password, Enter (or click the key) |
| `Super+1` ... `Super+4`, `Super+Ctrl+Left` / `Right` | another desk: the row of desks slides along with all their paper, while the Control Panel, the clock, the post box and the ALL APPS plate stay where they are (or click its leather tab on the screen's left edge, or sweep three fingers across the bare desk) |
| `Super+Shift+Ctrl+Left` / `Right` | the window in front carried to the desk before or after, and you with it: it stays where it is as the desks go by under it (or let go of a window on a tab: it goes there, and you stay) |
| `Super+Esc` / `Alt+Esc` | log out (asking the windows to close first) |

The desk's keys can be moved in `shell.conf`: `shortcut.<action> = <keys>`,
as `shortcut.terminal = Ctrl+Alt+t` (`none` for no key). The actions and how
keys are written are in docs/CONFIGURATION.md, under "The desk's keys". A
shortcut's key reaches no window, going down or coming up (its modifiers do).

Keys of your own start programs: `launch.<keys> = <program>` in `shell.conf`,
a desktop file id or a command line (docs/CONFIGURATION.md, "Your own keys
for programs").

### What Ctrl does

| Where | Keys | |
| --- | --- | --- |
| the calculator on the desk | `Ctrl` + wheel | larger / smaller, a tenth a notch (or pull its corner) |
| typing on the calculator | `Ctrl+C` / `Ctrl+V` | copy the number shown / paste a number |
| a print under the clear mat (its corner turned up first) | `Ctrl` + wheel | larger / smaller, 6% a notch; the wheel alone turns it 3 degrees a notch |
| the same, on a touch screen | a second finger by the one holding the print | apart or together, larger or smaller; turned, the print turns |
| anywhere | `Ctrl+Print` | a screenshot of the whole screen (`Alt+Print`: the window in front) |
| the memo pad | `Ctrl+N` / `Ctrl+Home`, `Ctrl+End` | a clean sheet / the first, the last |
| the notebook | `Ctrl+N` / `Ctrl+PageUp`, `Ctrl+PageDown` | a new page / turn the pages |
| the notebook | `Ctrl+S` / `Ctrl+Shift+S` / `Ctrl+O` / `Ctrl+E` | save / save as / open / a PDF |
| the notebook | `Ctrl+Z` / `Ctrl+Y` (`Ctrl+Shift+Z`) | undo / redo (what was typed and what was written, in one order) |
| the notebook | `Ctrl+F` / `Ctrl+H` / `Ctrl+G` (`Ctrl+Shift+G`) | find / replace / find the next (the one before) |
| the notebook | `Ctrl+T` / `Ctrl++`, `Ctrl+-`, `Ctrl+0` | typewriter letters or handwriting / letters larger, smaller, as they were |
| the notebook | `Ctrl+W` / `Ctrl+Q` | close / close them all |
| the front door | `Ctrl+U` | wipe the password typed |
| anywhere | `Ctrl+Alt+Del` twice / three times | the desk set right again / log out |
| a login session | `Ctrl+Alt+F1`..`F12` | switch VT |

## Reporting a problem

The quickest way: run this in a terminal (any desktop, or a console -- DEsk
need not start), and attach the file it writes, `~/desk-report.txt`:

```sh
desk-report
```

It gathers DEsk's version, your Linux, your graphics cards with their
drivers and the screens plugged into them, the last session's log and
whether DEsk crashed, with your user name, home folder, machine name and
network addresses taken out. Read it through before sending it. Say too
what you did and what happened.

Without it (an older DEsk, or one not installed), attach by hand:

- `~/.local/state/desk/session.log` (and `session.log.old` if the problem was
  in the session before) -- what DEsk said as it ran;
- if the installer stopped, its last lines from the terminal (or
  `~/.local/state/desk/install.log` when it was run through
  `install_session.sh`).

Both are plain text; look them over before sending them. If the desk is stuck,
`desk-ctl reset` from a terminal (or another VT) draws everything again
without closing your windows.

## How it was made

DEsk was built with the help of AI. Much of the code and the documentation
was written by Claude (Anthropic's AI model) under the author's direction:
the author decided what DEsk should be and how it should look, tested it on
real machines, and reviewed what went in. Reports and patches are welcome
all the same.

## License

[MIT](LICENSE)
