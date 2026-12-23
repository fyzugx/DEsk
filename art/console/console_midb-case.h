/* console_midb-case.h: made by console_midb.py with console_midb-case.bin -- do not edit, make again.
 * The Control Panel, stowed, and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in console_midb-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CONSOLE_MIDB_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CONSOLE_MIDB_CASE_ASPECTS 12
#define CONSOLE_MIDB_CASE_HXS 1
#define CONSOLE_MIDB_CASE_BIN_SIZE 2548509u

static const struct room_case_bake CONSOLE_MIDB_CASE[CONSOLE_MIDB_CASE_ASPECTS * CONSOLE_MIDB_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 325911u, 1811, 431, 0.00000000, 0.00000000, 0.54449790, 0.03887436 },
	{ 0.420000, 16.0000, 325911u, 271305u, 1834, 348, 0.00000000, 0.00000000, 0.54324645, 0.04329435 },
	{ 0.562500, 16.0000, 597216u, 238000u, 1659, 274, 0.05966240, 0.00000000, 0.54249127, 0.04485920 },
	{ 0.750000, 16.0000, 835216u, 219029u, 1654, 236, 0.07083926, 0.00000000, 0.54139403, 0.05035204 },
	{ 1.000000, 16.0000, 1054245u, 208204u, 1955, 209, 0.00000000, 0.00000000, 0.54005525, 0.05773481 },
	{ 1.333000, 16.0000, 1262449u, 194050u, 1556, 193, 0.12367021, 0.00000000, 0.53750000, 0.06841546 },
	{ 1.600000, 16.0000, 1456499u, 189931u, 1520, 191, 0.14256198, 0.00000000, 0.53512397, 0.07892562 },
	{ 1.778000, 16.0000, 1646430u, 185708u, 1540, 191, 0.14365341, 0.00000000, 0.53382316, 0.08603604 },
	{ 2.100000, 16.0000, 1832138u, 183512u, 1534, 195, 0.15311122, 0.00000000, 0.52890740, 0.10030864 },
	{ 2.500000, 16.0000, 2015650u, 180004u, 1423, 192, 0.17929412, 0.00000000, 0.51411765, 0.11294118 },
	{ 3.000000, 16.0000, 2195654u, 175099u, 1293, 189, 0.21569507, 0.00000000, 0.50560538, 0.12710155 },
	{ 4.000000, 16.0000, 2370753u, 177756u, 1547, 184, 0.18360656, 0.00000000, 0.50061475, 0.15081967 },
};
