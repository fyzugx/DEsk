#ifndef DESK_GAMEMODE_H
#define DESK_GAMEMODE_H

#include <sys/types.h>

/* GameMode (Feral Interactive's gamemoded), if the machine has it: told
 * when a game has the screen and when it has finished with it, so that it
 * puts the game first -- the processor's governor, its scheduling, the GPU's
 * performance mode, as the machine's gamemode.ini says. Over the session
 * bus, never waited for (nothing comes of it where there is no GameMode, or
 * no bus); with the bus started on demand, a gamemoded that is installed but
 * not running is started by asking. (src/gamemode.c; nothing without a bus) */
void desk_gamemode_begin(pid_t game);
void desk_gamemode_end(pid_t game);

#endif
