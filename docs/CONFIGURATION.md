# DEsk configuration reference

Everything DEsk reads and writes, for v0.3 (BETA). Shell Settings
(`desk-settings`) edits `shell.conf` for you; everything here can also be
edited by hand, and DEsk picks up a changed `shell.conf` within a second.
Unknown keys and bad values are reported in the session log
(`~/.local/state/desk/session.log`) and otherwise ignored.

`$XDG_CONFIG_HOME` is `~/.config`, `$XDG_DATA_HOME` is `~/.local/share`,
`$XDG_STATE_HOME` is `~/.local/state` and `$XDG_CACHE_HOME` is `~/.cache`
unless set otherwise.

## Files

| File | Written by | What it holds |
| --- | --- | --- |
| `$XDG_CONFIG_HOME/desk/shell.conf` | Shell Settings, you | DEsk's settings (below). It is not there until you first change a setting in Shell Settings, which writes it; you can also create it yourself. Until then the machine's defaults (the next row) and the defaults below hold. |
| `/etc/xdg/desk/shell.conf` | the installer | The machine's defaults, under each user's own file; the installer writes the Graphics level it measured. |
| `$XDG_CONFIG_HOME/desk/displays.conf` | DEsk | How a display tool last arranged each set of screens. |
| `$XDG_CONFIG_HOME/desk/drawer` | DEsk | The programs in the drawer, in order. |
| `$XDG_CONFIG_HOME/desk/drawer-looks` | DEsk | What a program in the drawer looks like when it has been given another look (the other button on it): `<look> <what the drawer's file calls it>`, the look one of `card`, `icon`, `terminal`, `compass`, `folder`, `notepad`, `screwdriver`, `calculator`, `typewriter`, `notebook`, `camera`, a look's folder's name (`radio`, `paintbox`, `gamepad`, `headphones` are DEsk's), or `own/<folder or file>`. |
| `$XDG_CONFIG_HOME/desk/desk-mat` | DEsk, `desk-mat` | The prints under the clear mat, the bottom one first: `paper = <print> <x> <y> <width> <turn>`, its middle x, y points from the middle of the mat (right, and down the screen), width points across, turned that many degrees clockwise. DEsk reads it again when it changes. |
| `$XDG_DATA_HOME/desk/mat/` | `desk-mat` | The prints themselves: each picture made a PNG no larger than 2048 pixels across and turned as its camera was held, so the picture can go from where it was and the print stays. One put back in its envelope on the desk is deleted. |
| `$XDG_DATA_HOME/desk/looks/` | you, `desk-look` | Your own looks for a program in the drawer (docs/LOOKS.md): folders, each `look.png` (a thing seen from straight above, nothing round it) and `look.ini` (`Name`, `Name[ja]` and the rest, `Size` and `Thick` in centimetres, `Order`), or only a PNG, as long as a card is. `$XDG_DATA_DIRS/desk/looks/` holds everyone's on the machine. |
| `$XDG_CONFIG_HOME/desk/shelves.conf` | you | Programs filed on a shelf other than their own. |
| `$XDG_CONFIG_HOME/desk/favorites` | DEsk | The favourites: the programs whose sheets have a flag stuck on them, a desktop file id a line, in the order they were flagged. They are the slim binder at the left end of the bookcase's row. DEsk reads it at login and writes it whole when a flag goes on or comes off. |
| `~/.config/desk-mimeapps.list` | you | Default programs inside DEsk only, before `mimeapps.list`. |
| `$XDG_DATA_HOME/desk/calendar` | DEsk | Notes stuck on the calendar. |
| `$XDG_DATA_HOME/desk/memo` | DEsk | The memo pad's sheets. |
| `$XDG_DATA_HOME/desk/calc` | DEsk | What the calculator has worked out, and its memory. |
| `$XDG_STATE_HOME/desk/calculator` | DEsk | How much bigger the calculator has been made (`scale`, 0.6 to 2.2) and whether it was open (`open 1`), for the next time it comes out. |
| `$XDG_DATA_HOME/desk/notebook/` | desk-notepad | The notebook's pages, two files to a page: `page-00001.txt`, what is typed on it, and `page-00001.ink`, what is written on it with a pen (each line one stroke: its ink, the character of the line it hangs from, its points and how hard they were pressed) and in its heading: lines `title`, `year`, `month` and `day`, what is typed there, and lines beginning `h`, what is written there with a pen (its ink, 1 the title or 2 the date, and its points in 24-pixel units from the sheet's top left, or for the date its top right). A blank page has none. `over/` keeps what is written over text files, by the file's name, when the file is saved. The journal's pages (`desk/journal/`) are brought here once, if the notebook has none. |
| `$XDG_STATE_HOME/desk/pencil-case` | DEsk (written), desk-notepad (read) | What is out of the notebook's pencil case: `pen black\|blue\|red\|green`, the refill that is out, and `hand none\|pen\|marker\|rubber`, what has been taken out into the hand; and `by X Y`, where the case lay by the notebook, from its sheet's top left, when they last went from the desk (it comes out there with the next). |
| `$XDG_CONFIG_HOME/desk/notepad.conf` | desk-notepad | The notebook's letter size, wrapping, typewriter letters and the ruling of a file's page; the notebook's page it was open at; and, for when there is no pencil case (not on DEsk, or with the whole screen), the pen chosen on the page under a turned-up one. |
| `$XDG_STATE_HOME/desk/notepad/` | desk-notepad | Copies of what has not been saved, until it is. |
| `$XDG_CACHE_HOME/desk/` | DEsk | The traced room, icons converted from SVG, your picture for the door, the table handwriting is read with (`handwriting-*.table`, made from your fonts). Safe to delete; it is made again. |
| `$XDG_STATE_HOME/desk/session.log`, `session.log.old` | `desk-session` | What DEsk said this session and the one before. |
| `$XDG_STATE_HOME/desk/install.log` | `install_session.sh` | What the last install run through it said (one run straight from `install_<system>.sh` says it only on the terminal). |
| `$XDG_STATE_HOME/desk/cpu-letter` | DEsk | When the "running on the CPU" letter was last sent. |
| `$XDG_STATE_HOME/desk/night` | DEsk | There while NIGHT on the Control Panel's lid is on: every screen keeps its warm colours from one login to the next. |
| `$XDG_STATE_HOME/desk/alarm` | DEsk | The clock's alarm: the time it is set for, and whether it is on (`07:30 on`). |
| `$XDG_STATE_HOME/desk/quiet` | DEsk | There while do not disturb's card hangs on the post box. |
| `$XDG_STATE_HOME/desk/places` | DEsk | Where each program's window was left, and how big: a line to a program (`remember_places`). |

DEsk writes every file to a new name and renames it into place, so a crash
never leaves half a file.

## shell.conf

One `key = value` per line; `#` starts a comment.

### Windows

| Key | Values | Default | |
| --- | --- | --- | --- |
| `paper_for_all_windows` | `yes`, `no` | `yes` | Lay programs that draw their own frame and buttons on paper too. |
| `paper.<program>` | `yes`, `no` | | One program the other way. `<program>` is its desktop file id, app id or X class. |
| `throw_closed_windows` | `yes`, `no` | `yes` | Crumple a closed window and throw it away. |
| `corner_on_hover` | `yes`, `no` | `yes` | Turn a corner up when the pointer rests on it (otherwise only on a click). |
| `corner_style` | `rolled`, `simple`, `classic` | `rolled` | How a window's corner goes. `rolled`: turned up, the corner curls back in a wide roll over all seven lines. `simple`: Fold, Unfold (Refold when opened out) and Discard are printed on the window's heading, where its buttons would be, to be pressed at once, the one under the pointer ringed in pencil; the corner is a little curled up all the time, and resting the pointer on it or clicking it turns it up the rest of the way, to all seven lines. A program that draws its own heading has its own buttons there and gets no marks. `classic`: as DEsk v0.1 had it -- turned down 19 points, folded flat when turned up (151 points), with Fold, Unfold and Discard. `corner_simple = yes` is read as `simple`. A window too small for the words shows the marks alone when its corner is turned up (not with `classic`, which squeezes its three lines as v0.1 did). |
| `console_style` | `made`, `classic` | `made` | The Control Panel as it is made -- in four, with the walnut lid -- or as DEsk v0.1 had it (`classic`): the tube and two meters across the tower, the wireless lever, the Bluetooth toggle, the volume and the lamp's and the screen's faders on the panel, and along the bottom LOCK and the three that end the session under a sheet of glass, with their lock and key. With `classic` none of the other `console_*` settings count. The room is traced again for it. |
| `remember_places` | `yes`, `no` | `yes` | A program's first window comes up where its last one was closed, and is offered the size it was (a program that keeps its own size may pass that over); one left opened out comes up opened out. Not dialogs, the desk's own things or a window on the whole screen; a second window of a program already open comes down the cascade as before; a place no screen is at now, the cascade too. Kept in `$XDG_STATE_HOME/desk/places`, by the program's app id or X class, the last 64. |

### The desk

| Key | Values | Default | |
| --- | --- | --- | --- |
| `scale` | `auto`, a number from `0.5` to `4`, or a percentage (`125%`) | `auto` | Pixels per point. `auto` follows the screen's density. |
| `graphics` | `ultra`, `high`, `medium`, `low`, `2d` | `high` (`2d` when the screen is drawn on the CPU) | How much is drawn. |
| `motion` | `brisk`, `normal`, `gentle` | `normal` | How long movements take. |
| `lamp` | `right`, `left`, `middle` | `right` | Where the lamp that lights the desk stands: at its near right, as the desk was made; at its near left; or in the middle of its near edge. Its pool of light, the shadows across the desk and the paper on it, and the light on what stands at the back go with it. The room is traced again for it, as for another wood. |
| `desks` | `1` to `4` | `1` | How many desks the windows can be spread over: side by side in a row, each with its own windows and folded sheets, and a leather tab for each on the left edge of the screen. Its tab, `Super+1` to `4`, `Super+Ctrl+Left`/`Right` or three fingers across the bare desk go to another: the row slides along, each desk with its paper on it, past any between, while what stands along the back -- the Control Panel, the clock, the post box, the ALL APPS plate -- stays where it is, a board of its own with the steel slide the desks run on along its foot (there whether or not they are moving). A window let go of on a tab goes to that desk; `Super+Shift+Ctrl+Left`/`Right` carries the window in front to the next one, holding it where it is as the desks go by under it. The drawer, the bookcase, the Control Panel, the post box, the clock and the mat are the same at every desk; a film's little window lies on whichever is in front of you. `1` is one desk, as it always was, with no slide. Which window was on which desk is not kept from one login to the next. |
| `binder_ink` | `faded`, `normal`, `dark`, `darkest`, or `0` to `1` | `normal` | How dark the names on the bookcase's binders are typed. |
| `camera_bounce` | `normal`, `low`, `off` | `normal` | How far the view swings past and settles. |
| `games_tv` | `flat`, `tube`, `cabinet` | `flat` | The TV in the game space (ALL APPS, then GAMES on the board under the clock). |
| `games_sign` | `left`, `lower_left`, `lower_right` | `left` | Where the board back to ALL APPS hangs on the game space's wall: left of the TV (as made), lower on the left beside the first case on the board, or lower on the right under the clock. It takes the light of the wall where it hangs; the view widens a little to keep it whole. On the blueprint, choose one of the three on the drawing of the wall. |
| `games_vrr` | `yes`, `no` | `yes` | While a game has the screen, that screen's refresh follows the game (variable refresh, VRR), where the screen can; back as it was after. |
| `games_tearing` | `yes`, `no` | `yes` | A game that asks for its frames to go up at once (tearing-control) has them so, where the screen can: sooner, and a line may show where two meet. |
| `games_other_screens` | `desk`, `dark` | `desk` | The other screens while a game plays: the desk, to use as ever (what DEsk makes ahead waits until the game is done), or black. |
| `games_hold_pointer` | `yes`, `no` | `no` | The pointer kept on the game's screen while it plays, for a game that does not hold it itself. |
| `games_talk_key` | `off`, or a key by its xkbcommon name (`grave`, `v`, `Alt_L`, `F13`) | `off` | A push-to-talk key: while a game of Wayland's own plays, this one key goes to X11's programs as well (a chat program under Xwayland hears it), not only to the game. Nothing else typed is passed on. |
| `games_pad_home` | `yes`, `no` | `yes` | A controller's home button, in its middle, does what `Super+g` does (`game_space`). The pads are read alongside the games, never taken from them; turn it off if the games and their launchers should have the button to themselves. |
| `back` | `console`, `clock`, `post` in any order, with `all_apps` among them or not | `console clock post` | What stands along the back of the desk, left to right: the Control Panel, the clock and the post box, and where the ALL APPS plate lies among them (without `all_apps` it is last, in the right-hand corner, as made). Whatever stands to the right of the plate moves over to make room for it, so nothing stands on anything. Set it on the blueprint (Shell Settings, LAYOUT) by carrying one of the four along the back of the desk; the others move aside for it. The room is traced again for another order, which takes a moment. |
| `shelf_order` | the eight shelves in some order: `development`, `internet`, `office`, `graphics`, `media`, `games`, `utilities`, `system`; and `favourites` and `all_apps` among them | that order, the favourites first and the book of every program last | The bookcase's row, left to right: the eight binders, the favourites and the book of every program (`all_apps`). Either of the two left out stands where it was made, at its end of the row. Each bay holds five, packed out from the stile in the middle. Set it on the blueprint (Shell Settings, LAYOUT, the BOOKCASE page) by carrying anything along the row. The room is traced again for another order. |
| `shelf_cover.<shelf>` | `oxblood`, `green`, `mustard`, `navy`, `black`, `tan`, `grey`, `plum`, `blue`, `red` | as made (oxblood and green by turns, the favourites mustard) | What a binder is bound in: calf (`oxblood`, `black`, `tan`, `plum`) or buckram. `<shelf>` is one of the eight, or `favourites`. On the blueprint, choose a binder and its colour. |
| `shelf_things` | six of `memo`, `calendar`, `clock`, `plant`, `frame`, `hourglass`, `frame2`, `frame3` or `none` | `none memo calendar clock none none` | What stands on the bookcase's lower board at its six places, left to right: the left end of the left bay, where the memo pad, the calendar and the clock were made to stand, the middle of the right bay and its right end. The plant and the hourglass stand only there to be looked at; each of the three photo frames shows a photo of its own -- clicked, a photo is chosen for it (`desk-mat frame N`, kept in `$XDG_DATA_HOME/desk/frames/frame-N.png`), and with none it shows the evening it was made with. Four said are the first four places; three, the second to the fourth. |
| `shelf_front` | `away`, `forward` | `away` | As the bookcase is looked at, the post box and the Control Panel stand in front of its lower board: `away` sends both back into the desk's far edge, out of sight, until you look down at the desk again; `forward` brings the post box a little towards you instead and leaves the Control Panel stowed. The desk itself is the same either way. |
| `drawer_length` | `0.61` to `1.15`, or a percentage | `1` | How long the drawer is across, against how it was made. The things in it close up to fit. |
| `drawer_depth` | `0.8` to `1.3`, or a percentage | `1` | How deep the drawer is, and as much further out it comes when it is pulled (the desk's view takes in a little more of the floor below its front edge for it). On the blueprint, take the drawer by an end or its front edge. |
| `console_lid` | `right`, `left` | `right` | Which side of the Control Panel its walnut lid (with the lock and the key) is on. At the left, the dials over it go to the left too, the other way round, and the meters and the switches move across to the right. On the blueprint (Shell Settings, LAYOUT, the CONTROL PANEL page), carry the lid across. |
| `console_left`, `console_right` | `wireless`, `bluetooth`, `keep_awake`, `performance`, `switchboard`, `custom1`, `custom2`, `none` | `wireless`, `bluetooth` | What is in the Control Panel's two switch places. `keep_awake` is a toggle that keeps the screen lit and asks logind not to put the machine to sleep while nobody is at it (for the session). `performance` is a lever thrown three ways: power saving, balanced, performance (power-profiles-daemon). `switchboard` is a plate with three jacks, NET, BT and SOUND, each bringing up a card with the networks, the Bluetooth devices or the sound devices on it, to plug into. `custom1` and `custom2` are your own toggles (`console_switch<N>.*`). A part is in one place at most. On the blueprint, pull out the parts drawer at the right edge of the CONTROL PANEL page and carry a part onto a place, or one off it into the drawer. |
| `console_lid_order` | four of `airplane`, `power_save`, `night`, `display`, `suspend`, `custom1` … `custom4`, `none` | `airplane power_save night display` | The four places on the lid, read left to right, the top row first: a button in each, or none. Any button may go anywhere on the lid or under it, each once, but `shut_down`, `restart` and `log_out`, which go under the lid only (the lid and its key are what guard them). A button under the lid is pressed with the key turned and the lid up. On the blueprint, carry a button from the parts drawer, or from another place (the two change places). |
| `console_under_order` | four of the same, `shut_down`, `restart`, `log_out` too | `shut_down restart log_out suspend` | And the four places under the lid. |
| `console_size` | `compact`, `standard`, `large` | `standard` | How big the Control Panel is made. `large` has twice the room across and up for its parts, each as big as the others (in the set, half what they are in `standard`), and stands on the desk as the standard one does — its own view, which frames it whole, is where the room shows; the guarded set (the lid with its lock, key and lamp) stays as it was made, for its two rows must be either side of where the desk's edge cuts the panel put away. `compact` is smaller all through (0.85), on the desk too, its parts with it. |
| `console_finish` | `black`, `green`, `navy`, `grey`, `oxblood` | `black` | The crinkle enamel of its case. |
| `console_wood` | `walnut`, `desk` | `walnut` | Its cheeks and lid: walnut, or the desk's own wood under the desk's stain. |
| `console_at.<part>` | two numbers, across and up | where it was made | One of the six on the Control Panel's tower — `tube`, `battery`, `line`, `volume`, `lamp`, `screen` — put somewhere else on it: units across from the tower's middle (the tower is 8.66 wide) and up from its middle (2.9 high). They are put there only if all of them fit together, clear of each other, of the tower's ends and of the aerial's foot; otherwise all go back where they were made. The brass strip between the tower's halves is left out when something stands across its line. A third word, `panel`, puts it on the panel instead (across and up the panel): clear of the lid, the switches, LOCK and SLEEP, and wholly in front of where the desk's edge cuts the panel put away (then the desk sees it) or wholly behind it. On the blueprint's CONTROL PANEL page, carry them about, onto the panel too (red where one will not go). |
| `console_at.lid` | a number, across | where it was made | The Control Panel's lid put somewhere else along its panel (the sloping face under the tower), with everything that goes with it — the four on it and the four under it, the lock and its key, the set's lamp: units across from the panel's middle (the panel is 8.66 wide; the lid's middle as made is 1.89, or −1.89 with `console_lid = left`). Across only: the lid runs the height of the panel. |
| `console_at.left`, `console_at.right`, `console_at.lock`, `console_at.sleep` | two numbers, across and up | where it was made | The left and the right switch's places (what `console_left` / `console_right` put in them goes with them), LOCK and SLEEP, put somewhere else on the panel: units across from its middle and up from its middle (3.4 high). As with the tower's, all of the panel's go where they are put only if they fit together — clear of each other, of the cheeks, the lamps along the lip and the brass along the top — and what stands up (a button's ring and cap, a switch's plate, lever and lamp) is either in the row along the lip that the desk sees with the Control Panel put away (no higher than −0.60) or behind the desk's edge on any screen (from 0.14 up), never across that line; otherwise all go back where they were made. The brass strip down the panel is left out when something stands across its line. On the blueprint's CONTROL PANEL page, carry the lid along the panel — what is in its way goes round to its other side — and the switches, LOCK and SLEEP anywhere on it. |
| `console_scale.<part>` | a number, 0.60 to 1.60 | 1 | How big one of the Control Panel's parts is made, times as it was made: `tube`, `battery`, `line`, `volume`, `lamp`, `screen` on its tower; `left`, `right` (the switches' places, with whatever is in them), `lock`, `sleep` on its panel; and any of the twelve buttons that go in and on its lid — `airplane`, `power_save`, `night`, `display`, `shut_down`, `restart`, `log_out`, `suspend`, `custom1` … `custom4` — wherever it is put. As with where they are put, all of them are made so only if they fit together; otherwise all are as they were made. A standard Control Panel is nearly full as it is made, so to make one bigger make another smaller, move it, or make the Control Panel `large`. The row along the panel's lip (LOCK and SLEEP as made) and the front row of the lid's buttons are as tall as the line the desk's edge cuts the Control Panel at when it is put away, and their buttons can be made smaller there but not bigger; the back row of the lid's buttons comes down the lid to take buttons up to half as big again. On the blueprint, take a part's corner and pull. |
| `console_custom<N>.word` (N 1–4) | up to 14 letters | none | The word cut round one of your own buttons' ring (on the blueprint: press the button, and write on its tag). Put the button on the Control Panel with `console_lid_order` / `console_under_order` (`custom1` … `custom4`). Lettered in capitals where the letters have them. |
| `console_custom<N>.sign` | `none`, `play`, `note`, `star`, `heart`, `home`, `mail`, `globe`, `terminal`, `camera`, `microphone`, `bell`, `gear`, `folder`, `game`, `1` … `4`, or one of the set's own: `power`, `restart`, `log_out`, `suspend`, `lock`, `sleep`, `airplane`, `leaf`, `night`, `display` | `none` | The sign etched into its cap. |
| `console_custom<N>.cap` | `white`, `amber`, `green`, `blue`, `red` | `white` | The glass its cap is cast in (white is opal), lit low, and bright as it goes down. |
| `console_custom<N>.desk` | one of the desk's keys as `shortcut.<action>` names them: `terminal`, `bookcase`, `drawer`, `post_box`, `clipboard`, `camera`, `settings`, `screens`, `lock`, `game_space`, `quiet`, `keep_on_top`, `desk_1` … `desk_4`, `desk_previous`, `desk_next` | none | Pressed, it presses that key. Those that show something of their own (the bookcase, the drawer, the camera…) do it once the Control Panel has gone back down to the desk; the terminal, the lock, Shell Settings and the screens at once. Before `.run` when both are there. |
| `console_custom<N>.run` | a command line | none | Pressed, it runs this, by the shell (`/bin/sh -c`), with the Control Panel left up. Up to 400 bytes. |
| `console_switch<N>.word` (N 1–2) | up to 14 letters | none | The word stamped under one of your own toggles. Put it in a switch place with `console_left` / `console_right` (`custom1`, `custom2`). |
| `console_switch<N>.lamp` | `white`, `amber`, `green`, `blue`, `red` | `white` | The glass of its pilot lamp, lit while it is on. |
| `console_switch<N>.on`, `console_switch<N>.off` | a command line | none | Thrown on, it runs `.on`; thrown off, `.off` (by the shell). It is off when the desk starts. Right-click one of your own on the Control Panel to open its tag on the blueprint. |
| `language` | `auto`, `en`, `ja`, `zh`, `ko`, `es`, `fr`, `de` | `auto` | The desk's words and the names programs are filed under. `auto` follows `LC_ALL`, `LC_MESSAGES`, `LANG`. |
| `clock` | `24h`, `12h` | `24h` | The clock at the back of the desk, the WORLD page's times and the times on letters. |
| `clock_case` | `bakelite`, `teak`, `aluminium`, `ivory` | `bakelite` | What the clock's case is made of: Bakelite, oiled teak, brushed aluminium or ivory plastic gone a little yellow; its keys' caps go with it. The room is traced again for another, which takes a moment (the lamp goes down and comes up on it). On the blueprint (Shell Settings, LAYOUT), the CLOCK page. |
| `clock_display` | `red`, `amber`, `green`, `blue`, `vfd` | `red` | The light its display is lit with: LEDs of that colour behind smoked glass, or a vacuum fluorescent display (blue-green, with its grid over the segments and the filaments across them). The lamps in the keys and the glow in the dark at login go with it. |
| `clock_keys` | four of `clock`, `day`, `media`, `pc`, `world`, `timer`, `alarm` | `clock day media pc` | What the clock's four keys are, row by row from the top left, each once. `world` keeps the time in three towns (`clock_world`): a sun or a moon by whether it is day there, the day of the week there, and how far ahead of the time here. `timer` is a kitchen timer: the wheel over its page sets it a minute at a time (1 to 99), a press on the page or on its mark starts it, holds it and starts it again, the square puts it back to what it was set for. Done, it rings on the clock's buzzer for a minute or until the clock is pressed, and its page comes up; its key's lamp blinks while it runs on another page. `alarm` is an alarm clock's: the wheel over its hours or its minutes sets the time it rings at (and sets it on), the bell on its page (or the time itself) puts it on or off. Set, it rings every day at that time -- its page comes up, two pairs of beeps a second, louder over the first half minute -- until the clock is pressed (quiet till tomorrow) or for two minutes; the Zz mark puts it to sleep for nine minutes. Its key's lamp glows low while it is set. It does not ring without its key on the clock, nor wake a machine that is asleep; what it is set for is kept in `$XDG_STATE_HOME/desk/alarm`. A key pressed again goes back to the time; a page no key turns up any more is the time. On the blueprint's CLOCK page, carry a key onto another (they change places), or choose one and what it is in the column; the clock's right button on the desk opens that page. |
| `clock_seconds` | `on`, `off` | `on` | Whether the time page shows the seconds beside the minutes. |
| `clock_colon` | `blink`, `steady` | `blink` | Whether the colon between the hours and the minutes beats the seconds, or stays lit. |
| `clock_world` | three of `honolulu`, `anchorage`, `los_angeles`, `denver`, `chicago`, `mexico_city`, `toronto`, `new_york`, `sao_paulo`, `buenos_aires`, `reykjavik`, `utc`, `london`, `lagos`, `paris`, `madrid`, `berlin`, `rome`, `stockholm`, `johannesburg`, `cairo`, `athens`, `istanbul`, `nairobi`, `moscow`, `dubai`, `karachi`, `delhi`, `dhaka`, `bangkok`, `jakarta`, `singapore`, `hong_kong`, `shanghai`, `taipei`, `seoul`, `tokyo`, `sydney`, `auckland`, or a zone of the system's own (`America/Halifax`) | `new_york london tokyo` | The WORLD page's three towns, left to right. A zone is shown by its last part, in capitals. The time there is read from the system's zone files (`$TZDIR`, or `/usr/share/zoneinfo`), summer time and all. |
| `desk_wood` | `walnut`, `oak`, `cherry`, `maple`, `ebony`, `metal`, `plastic`, `stone` | `walnut` | What the desk is made of: its top, sides and drawer. `metal`, `plastic` and `stone` are not timbers but a sheet of each, all of a piece, in a finish (`desk_stain`). The bookcase and the console stay walnut. The room is traced again for another, which takes a moment. (Leather and linoleum lie on it as mats: `desk_mat`.) |
| `desk_stain` | `natural`, `honey`, `brown`, `dark`, `grey`; for a desk not of timber, its finish: `steel`, `brass`, `copper`, `black_steel`, `zinc` (metal), `white`, `mustard`, `terracotta`, `black`, `grey` (plastic), `white_marble`, `travertine`, `brown_marble`, `black_marble`, `concrete` (stone) | `natural` | Over the desk's wood, the grain showing through. Ebony is not stained `brown` or `dark` (on black they are one colour): either is taken as `natural` on it. A finish stands in the stain's place, in the same order: a desk of metal stained `honey` is brass, and walnut finished `brass` is walnut stained `honey`. |
| `desk_mat` | `none`, `green`, `navy`, `burgundy`, `charcoal`, `cream`, `#rrggbb`, `leather`, `linoleum`, `photo`, `clear` | `none` | A mat on the desk, under the windows. A colour is felt; `photo` lays the picture in `desk_mat_photo`; `clear` is a clear sheet over all the open desk, with pictures under it (`desk_mat_under`, [The clear mat](#the-clear-mat)). |
| `desk_mat_photo` | an absolute path | (none) | The picture for `desk_mat = photo`, and for a clear mat with `desk_mat_under = whole`; Shell Settings' "The mat's picture" chooses one (`desk-mat pick --whole`). A PNG of up to 4 megapixels is read by DEsk itself; a larger one, and JPEG, WebP and the rest, by gdk-pixbuf's thumbnailer (or ImageMagick for `.png`, `.jpg`, `.webp`, `.gif`, `.bmp` and `.tif`), each in a process of its own. It must be a regular file of up to 64 MB (a PNG up to 48 megapixels). Until it is read, or if it can't be (the log says), the mat is charcoal cloth; it is tried again when the settings are applied again. |
| `desk_mat_out` | `yes`, `no` | `yes` | The mat out on the desk, or rolled up in its leather case in the drawer, kept as it is. The case does it: press it, and the mat is rolled up into it, or comes out and is unrolled over the desk (a green one, the first time, when none has been chosen). |
| `desk_mat_size` | `small`, `medium`, `large`, `full`, or a percentage (`60%`) | `medium` | How big the mat is, in points like the windows, so a larger screen shows more desk rather than a larger mat: about 600 by 380 points, 900 by 530 and 1160 by 650; `full` is all the open desk. A percentage is a place on the way from the least to `full`; no mat is bigger than the open desk. A clear mat is always all the open desk. |
| `desk_mat_under` | `free`, `whole` | `free` | What lies under a clear mat: `free`, prints laid where you like ("Free" in Shell Settings); `whole`, the picture in `desk_mat_photo` all over it ("Full screen"). |
| `lights_at_login` | `yes`, `no` | `yes` | The room starts dark and the lamp comes up as it is made. |
| `update_check` | `yes`, `no` | `yes` | Once a day (the first five minutes after the desk is up), read the list of DEsk's releases from github.com -- nothing else is sent -- and post a letter when there is a newer one, and again five minutes into each login while it is still newer than this DEsk. Its Update (on the back of its corner), and Shell Settings' Update under this row, run `desk-update` in a terminal: the release fetched from DEsk's releases on GitHub, its SHA-256 checked (that it came whole; no key is kept to sign the releases with), and its installer run with the options DEsk was installed with. Shell Settings' Look for a newer DEsk now looks at once, whatever this says, and answers with a letter. What was found is kept in `$XDG_STATE_HOME/desk/update`. Only for a DEsk put in by its installer (`share/desk/installed`). |
| `celebrations` | `yes`, `no` | `yes` | The door and clock on certain days (not in Shell Settings). |

#### The clear mat

`desk_mat = clear` lays a sheet of clear vinyl over all the open desk, as an
office desk has under its glass: the boards are seen through it, the lamp lies
in it, and under it lie pictures.

- **Free** (`desk_mat_under = free`): prints, each where it was laid. Shell
  Settings' "Pictures under the clear mat" chooses pictures (`desk-mat pick`) and
  lays them near the middle, or, where a window is over the middle, in the nearest
  place on the mat that is clear of windows; if the mat was not a clear one with
  its pictures laid where you like, it is made one. To move them, rest the pointer on a corner of the
  mat, where it comes up a little, and press: the mat is lifted at that corner.
  Then a print taken up goes where the pointer goes and stays where it is let go,
  on top of the rest; the wheel over one turns it, and with Ctrl makes it larger
  or smaller. Beside the lifted corner lies the envelope the prints came in:
  pressed, it chooses more; a print put into it is gone. A press anywhere else on
  the desk, on a window, or Escape lays the mat down again.
- **Full screen** (`desk_mat_under = whole`): the picture in `desk_mat_photo`
  under all of it. Lifted, the envelope chooses another.

`desk-mat` does the same from a terminal:

```bash
desk-mat add PICTURE... [--width POINTS]   # prints made of pictures, laid under the mat (made clear, free)
desk-mat whole PICTURE                     # that picture all over the mat (made clear, full screen)
desk-mat pick [--whole]                    # chosen from anywhere (what Shell Settings runs)
desk-mat list                              # what lies under it, and where
desk-mat where                             # where the prints and their file are
```

### Front door

The door the desk is behind while it is locked, and the wall it is in. Shell Settings' FRONT DOOR
sheet chooses them from fans of samples. A change shows the next time the desk is locked: the door's
moves are made again for it then, behind the door as it is. Each of them is how the door is shaded,
not more to draw: the door is as quick in any of them.

| Key | Values | Default | |
| --- | --- | --- | --- |
| `door` | `glazed`, `panelled`, `planks`, `flush` | `glazed` | `glazed`: two panels under frosted glass, the room's light through it. `panelled`: six panels. `planks`: boards, with iron straps across them. `flush`: one flat leaf, a slit of frosted glass up its hinge side. |
| `door_colour` | `walnut`, `oak`, `green`, `blue`, `red`, `white`, `black`, `grey` | `walnut` | Walnut and oak oiled; the others painted, the grain showing through the paint, worn back to the wood on the door's edges. (`gray` is read too.) |
| `door_wall` | `brick`, `white_brick`, `stone`, `plaster`, `boards`, `concrete` | `brick` | The wall round the door: red brick; brick painted white, worn thin here and there; cut stone in courses; plaster; painted boards laid along it, each over the one under it; concrete cast against boards, with the holes of its ties. |

### Screen

| Key | Values | Default | |
| --- | --- | --- | --- |
| `screen_off` | `never`, or minutes (`1` to `1440`) | `10` | Minutes untouched before the screen goes dark. |
| `lock_on_screen_off` | `yes`, `no` | `yes` | Lock (the front door) when it does. |
| `auto_rotate` | `yes`, `no` | `yes` | On a tablet or a laptop that folds back, turn the built-in screen (eDP and the like) the way the machine is held, from iio-sensor-proxy's accelerometer: the desk is laid out again for the new shape, windows and the things on the desk move to stay on the screen, and touch and the pen turn with it. `no` leaves it as it is, and turns it back if it was turned. |
| `night_strength` | `light`, `normal`, `strong`, `strongest` | `normal` | How warm NIGHT on the Control Panel's lid makes the screens; a change is on the screens at once. |

A key or the mouse lights the screen again. Some monitors say they have been
unplugged when they go to sleep (an HDMI or DisplayPort monitor dropping its
hot-plug signal); DEsk then waits for the screen to come back, and a screen
that comes back while the desk is dark stays dark until a key or the mouse.
While there is no screen at all, keys and clicks do nothing. A monitor that
stays asleep like this needs its own power button; turning off its deep-sleep
or power-saving setting, or `screen_off = never`, avoids it.

### Wood Maintenance

Termites that come out onto the desk when it is left alone, and nibble at it.
Their marks are only a picture. The ones in the wood are kept in
`$XDG_STATE_HOME/desk/wood-damage-v1.txt`; Restore the desk in Shell Settings
takes them all away.

| Key | Values | Default | |
| --- | --- | --- | --- |
| `termites_enabled` | `yes`, `no` | `no` | Termites come when the desk is left alone. |
| `termites_wait` | `30`, `60`, `120`, `300` | `60` | Seconds left alone before the first comes. |
| `termites_level` | `curious`, `colony`, `infestation` | `colony` | One, a few, or a lot. |
| `termites_chew_windows` | `yes`, `no` | `yes` | Nibble the edges of windows (the marks go with the window). |
| `termites_chew_folded` | `yes`, `no` | `yes` | Nibble folded windows. |
| `termites_damage_persistent` | `yes`, `no` | `yes` | Keep their marks in the wood until restored. |

### Keyboard and pointer

| Key | Values | Default | |
| --- | --- | --- | --- |
| `tap_to_click` | `yes`, `no` | `yes` | |
| `onscreen_keyboard` | `auto`, `always`, `never` | `auto` | When the keyboard on the screen comes up by itself: with fingers and no keyboard to type on, always, or never. It is in the drawer as well. |
| `touch_screens_swapped` | `yes`, `no` | `no` | Two touch screens (and their pens) on two screens alike, each working the other. |
| `natural_scrolling` | `yes`, `no` | `no` | A touchpad. |
| `natural_scrolling_mouse` | `yes`, `no` | `no` | A mouse's wheel. |
| `touchpad_gestures` | `yes`, `no` | `yes` | Three fingers on a touchpad are a hand on the window under the pointer: thrown to a side, or let go of near the edge, it lies on that half; down, it folds; up, the windows spread out to choose from, and down again puts them back; closed together, it is screwed up and thrown away; opened out, it opens out; across the bare desk, the next desk. Four fingers bring up the drawer and turn to the bookcase, the Control Panel and the post box, and back the other way. Two-finger pinches go to the program under the pointer, and with `no` all of them do. |
| `pointer_speed` | `slow`, `normal`, `fast`, or `-1` to `1` | `normal` | |
| `left_handed` | `yes`, `no` | `no` | |
| `keyboard_layout` | `system`, or an xkb layout (`us`, `jp`, `de`, `us(intl)`) | `system` | |
| `keyboard_second` | `none`, or an xkb layout (`ara`, `ru`, `gr`) | `none` | A second layout to switch to. DEsk's shortcuts go by the first layout's keys while it is on. |
| `keyboard_switch` | `alt_shift`, `super_space`, `ctrl_shift`, `caps_lock` | `alt_shift` | |
| `key_repeat` | `slow`, `normal`, `fast`, or rate and delay (e.g. `33 500`) | `normal` | Rate in keys per second (0 disables repeat), delay in milliseconds. |
| `touchpad_click_method` | `default`, `none`, `areas`, `fingers` | `default` | Physical clicks on the pad. |
| `touchpad_scroll_method` | `default`, `none`, `two_finger`, `edge` | `default` | Scrolling on the pad. |
| `touchpad_disable_while_typing` | `default`, `yes`, `no` | `default` | Ignore accidental touchpad movement while typing. |
| `gnome_gestures` | `yes`, `no` | `no` | Three-finger swipes anywhere switch desks horizontally or show windows and the bookcase vertically. Swipes act on release. Requires touchpad gestures enabled. |
| `gnome_screenshots` | `yes`, `no` | `no` | Shift+Print captures the screen; Ctrl+Alt+Shift+R opens the recording camera. |
| `super_opens_bookcase` | `yes`, `no` | `yes` | The Super key pressed and let go on its own, with no other key, click or wheel in between and within a second and a half, opens the bookcase, as `Super+A` does. Not while a window has asked for every key, at the front door, or while something on the desk is being typed into. Held on its own a little longer (0.9 s), it brings up the key card instead, whatever this says: the desk's keys printed on a card, as shell.conf has them, your own `launch.` lines too; let go and it goes down (another key, a click or the wheel and it goes down and that does what it does). |
| `shortcut.<action>` | keys, or `none` | (below) | One of the desk's keys moved: see [The desk's keys](#the-desks-keys). |
| `launch.<keys>` | a program's desktop file id, or a command line | none | A program started by keys of your own: see [Your own keys for programs](#your-own-keys-for-programs). |

### Importing GNOME or Ubuntu preferences

The optional `scripts/desk-import-gnome` helper (Python 3 with PyGObject)
reads the current user's GNOME GSettings and prints a DEsk configuration
snippet. It works from either desktop and does not modify GNOME. Review the
output and copy it into `~/.config/desk/shell.conf` after backing up that file.
Run it again when you want to import updated preferences.

The snippet includes scrolling, tapping, click and scroll methods, typing
suppression, pointer speed, keyboard layouts and repeat, supported GNOME
shortcut actions and custom program launch shortcuts. It enables four fixed
desks, GNOME-style three-finger navigation and screenshot bindings. DEsk's
normal behavior remains the default without those settings.

DEsk supports two XKB layouts, a shared mouse/touchpad speed and one binding
per shortcut action. The importer selects the first supported accelerator for
each action. Dynamic workspaces, GNOME's dock application shortcuts and
unsupported modifier-only or unmodified custom shortcuts are not imported.
The window spread and searchable bookcase serve as DEsk's overview and
application view.

### The desk's keys

`shortcut.<action> = <keys>` moves one of the desk's keys; `none` takes it
away. The keys are the modifiers held, each followed by `+`, then the key:
`Super`, `Alt`, `Ctrl` and `Shift` (also `Win`, `Logo`, `Control`), and a
key by its xkbcommon name, in any case (`Return` or `Enter`, `Tab`, `Left`,
`comma`, `F9`, `t`). Super, Alt or Ctrl has to be among them: a key alone,
or with Shift, is typing. Every modifier held counts, Caps Lock and Num
Lock aside: `Super+Q` is not `Super+Shift+Q`. With Shift, name the key as
it is with Shift held, as the keymap has it (`Super+Shift+s` is fine, the
case does not matter; `Super+Shift+2` is `Super+Shift+at` on a US keyboard).

Keys another action had are taken from it, and it has none until it is
given some: the last line read wins (the machine's `/etc/xdg/desk/shell.conf`
first, then your own). A line that cannot be read is said in the log, and
the keys stay as they were. Changes are taken up within a second, as with
every setting.

| Action | Keys as they come | |
| --- | --- | --- |
| `terminal` | `Super+Return` | The terminal. |
| `lock` | `Super+l` | The front door. |
| `close` | `Super+q` | The window in front closed, or the thing in your hand put away. |
| `next_program` | `Super+Tab` | The next program's windows. |
| `fold` | `Super+m` | The window folded, or unfolded. |
| `fullscreen` | `Super+f` | The window on the whole screen, or back. |
| `maximize`, `restore`, `toggle_maximize` | `none` | Maximize, restore, or toggle the maximized state of the focused window. |
| `left_half`, `right_half` | `Super+Left`, `Super+Right` | The window on half of its screen, or back. |
| `drawer` | `Super+d` | The drawer out, or in. |
| `bookcase` | `Super+a` | Up to the bookcase (ALL APPS), or back. |
| `control_panel` | `Super+c` | The Control Panel, or back. |
| `post_box` | `Super+n` | The post box, or back. |
| `clipboard` | `Super+v` | The clipboard out of the drawer, or back. |
| `screens` | `Super+p` | The screens the next way round (DISPLAY on the Control Panel). |
| `camera` | `Super+Shift+s` | Print's camera. |
| `settings` | `none` | Shell Settings. |
| `desk_previous`, `desk_next` | `Super+Ctrl+Left`, `Super+Ctrl+Right` | The desk before or after (`desks`). |
| `desk_1` ... `desk_4` | `Super+1` ... `Super+4` | That desk. |
| `move_to_previous_desk`, `move_to_next_desk` | `Super+Shift+Ctrl+Left`, `Super+Shift+Ctrl+Right` | The window in front carried to the desk before or after, and you with it. |
| `game_chat` | `Super+Shift+g` | While a game has the screen: the chat program (a known chat program, or the window used last) in a phone over the game's corner, or put away. At any other time the key is the window's. |
| `keep_on_top` | `none` | A glass paperweight put on the window in front, or taken off it: while it is on, the window stays over the others on its desk. From the window itself: turn its corner up, Paperweight (Lift the weight to take it off). |
| `quiet` | `none` | Do not disturb, on or off: its card hung on the post box (letters come in without a sound and are not shown over a game; one its program says is critical still is), or taken down. At the open post box the card itself is clicked. Kept in `$XDG_STATE_HOME/desk/quiet`. |
| `game_space` | `Super+g` | The game space as a console's home: from anywhere, up to the bookcase and round to it; a game on the screen, out of the TV to the wall (the game left running); out of it already, back into it; at the wall with no game in the TV, back to where you came from. A controller's middle button (PS, Xbox, Home) does the same (`games_pad_home`). |

```ini
shortcut.terminal = Ctrl+Alt+t
shortcut.settings = Super+comma
shortcut.fold = none
```

These stay as they are, ahead of any moved there: `Super+Esc` and
`Alt+Esc` (logging out; `Super+Esc` also gives the desk its keys back from a
window that asked for them all), `Alt+Tab`, `Alt+F4`, `Alt+F1`, Print,
`Ctrl+Alt+Del`, the VT keys, the brightness, sound and player keys, and
`Esc` and the arrows while the bookcase, the Control Panel, the post box or
a card is up. When a shortcut is used, the window in front gets neither the
key going down nor its coming up; it does get the modifiers.

### Your own keys for programs

`launch.<keys> = <program>` starts a program with keys of your own (as many
as 24 lines). The keys are written as for `shortcut.<action>`; the program is
either a desktop file id -- `desk-calculator.desktop`, `desk-notepad.desktop`,
started as the bookcase starts it -- or a command line, run by the shell as
an own button's on the Control Panel is.

```ini
launch.Super+s = desk-calculator.desktop
launch.Super+e = xdg-open ~/Documents
launch.Super+Shift+n = desk-notepad
```

The keys are taken from whatever had them, one of the desk's keys or an
earlier `launch.` line, and a later `shortcut.` line takes them back: the
last line read wins, as for the desk's keys (the log says what was taken
from what). At the front door nothing is started. Holding Super shows them
on the key card, under the desk's own.

### Days and weather

| Key | Values | Default | |
| --- | --- | --- | --- |
| `birthday` | `MM-DD` | none | |
| `weather` | `yes`, `no` | `yes` | Ask open-meteo.com every half hour for the weather at your time zone's city (only its latitude and longitude are sent). |

### Drawer and ALL APPS

| Key | Values | Default | |
| --- | --- | --- | --- |
| `drawer_closes` | `yes`, `no` | `yes` | Close the drawer after something in it is used. |
| `fold_into_drawer` | `yes`, `no` | `no` | Folded windows go into the drawer instead of lying on the desk. |
| `take_sheet` | `yes`, `no` | `yes` | A program taken from ALL APPS has its sheet carried down first. |
| `app.terminal`, `app.browser`, `app.files`, `app.editor` | a desktop file id (`xfce4-terminal.desktop`) | | The standard programs, instead of DEsk's choice. Shell Settings sets `app.terminal` (System, Look and language: Terminal); the others follow Default programs. |

### Sound

| Key | Values | Default | |
| --- | --- | --- | --- |
| `sound` | `off`, `quiet`, `normal` | `normal` | |
| `letter_sound` | `yes`, `no` | `yes` | Hear a letter arrive. |
| `quiet_when_shared` | `yes`, `no` | `yes` | While the screen is shared or recorded (a program copying it, as a share through the portal or OBS does, or Print's camera taping), letters come into the post box without a sound and are not shown over a game, as when do not disturb's card hangs on the box. A moon on the post box's plate says so while it is. |

## displays.conf

Written when a display tool (Xfce's Display settings through
`desk-display-settings`, wdisplays, wlr-randr, kanshi) changes the
screens, and applied again whenever the same set of screens is connected.
The size of a point is not kept here; it is `shell.conf`'s `scale`.

`desk-display-settings` keeps the Display settings' own Xfconf (its saved
profiles) in `$XDG_CONFIG_HOME/desk/display-settings`, apart from the rest
of Xfce's; DEsk writes the screens as they stand to
`$XDG_RUNTIME_DIR/<Wayland display>.screens` for it to go back to.

```
set = <screen> + <screen> ...
screen = <make> / <model> / <serial>    (or the connector name, DP-1, if there is no serial)
enabled = yes | no
mode = <width>x<height>@<Hz> [custom]
position = <x>,<y>                      (pixels; the desk's screen is at 0,0)
transform = normal | 90 | 180 | 270 | flipped | flipped-90 | flipped-180 | flipped-270
```

The screen at position 0,0 is the one the desk is drawn on; any other shows
a plain desk for windows.

## shelves.conf

```
# desktop file id = shelf
org.kde.kate.desktop = Development
```

Shelves: `Development`, `Internet`, `Office`, `Graphics`, `Media`, `Games`,
`Utilities`, `System`.

## favorites

```
# desktop file id, a line
desk-notepad.desktop
desk-calculator.desktop
```

A flag stuck on a program's sheet (in any binder, or in the margin of its
line in the index book) puts it here; peeled off, it goes. The favourites
binder files them by name.

## Environment variables

For users:

| Variable | |
| --- | --- |
| `DESK_SCALE` | Pixels per point (overrides `scale`). |
| `DESK_ROOM_W` | Trace the room at this width (320 to 3840), whatever the GPU. |
| `DESK_NO_GPU` | Trace the room on the CPU. |
| `DESK_GPU_NODE` | Trace the room on this render node (`/dev/dri/renderD129`). |
| `DESK_ON_CPU` | `1` or `0`: say whether the screen is drawn on the CPU instead of detecting it. |
| `DESK_NO_XWAYLAND` | Do not offer X11. |
| `DESK_SLOW` | Make every movement this many times slower. |
| `DESK_SOUND` | `auto`, `pulse`, `alsa`, `off`, or `file:PATH` (`%p` is the process id). |
| `DESK_LOOK` | `0`: do not install DEsk's icons and GTK theme into its dconf layer. |
| `DESK_LOG` | `-`: `desk-session` leaves the log on stderr instead of `session.log`. |
| `DESK_ALLOW_MULTIPLE` | `1`: start even though a DEsk is already running for this user. |
| `DESK_SIZE`, `DESK_RENDERER` | For `desk-window`: the window's size, and `pixman` or `gles2`. |
| `DESK_BLENDER` | For `desk-look bake`: the Blender to render a model with, if `blender` is not on the PATH. |

For development and testing:

| Variable | |
| --- | --- |
| `DESK_PROFILE`, `DESK_PROFILE_FRAMES` | Frame timings in the log; a CSV of every frame. |
| `DESK_TODAY` | Pretend it is this date (`2026-12-24T18:00`). |
| `DESK_WEATHER` | Pretend the weather is `clear`, `clouds`, `overcast`, `fog`, `rain`, `snow` or `storm` (`rain:0.8` for how heavy). |
| `DESK_LOCK_PAM_DIR` | Check the lock's password against this PAM directory (only when not the real session). |
| `DESK_ROOM_GLSL` | Load the room's shader from this file. |
| `DESK_GPU_DUMP` | Write the shader as the driver receives it. |
| `DESK_SOUND_DEBUG` | Log each sound's latency. |
| `DESK_SYSFS` | Read the Control Panel's instruments from this directory instead of `/sys`. |
| `DESK_POWER_DRY` | Say in the log what the Control Panel would ask logind for (`PowerOff`, `Reboot`, `Suspend`) and what it would set the power profile to, and do neither. |
| `DESK_REST_WAIT` | How many seconds after GNOME Software's last window closes it is asked to quit, if nothing is being installed (20). |
| `DESK_REST_BUS` | `session`: ask whether anything is being installed of a PackageKit on the session's bus (a stand-in, for a test) instead of the system's. |

`DESK_SESSION`, `DESK_IM` and `DESK_NESTED` are set by `desk-session` and
`desk-session-helper` for their own use. Old `DESKWM_*` names still work.

## Starting over

- Settings: delete `~/.config/desk/` (or one file in it).
- The traced room: delete `~/.cache/desk/` and it is traced again at the next
  start.
- Notes and memo: `~/.local/share/desk/`.
