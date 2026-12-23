/* clock_lampleft-case.h: made by clock_lampleft.py with clock_lampleft-case.bin -- do not edit, make again.
 * The clock's case and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in clock_lampleft-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CLOCK_LAMPLEFT_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CLOCK_LAMPLEFT_CASE_ASPECTS 12
#define CLOCK_LAMPLEFT_CASE_HXS 1
#define CLOCK_LAMPLEFT_CASE_BIN_SIZE 775983u

static const struct room_case_bake CLOCK_LAMPLEFT_CASE[CLOCK_LAMPLEFT_CASE_ASPECTS * CLOCK_LAMPLEFT_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 83402u, 1323, 326, 0.30276609, 0.00000000, 0.70054119, 0.02940381 },
	{ 0.420000, 16.0000, 83402u, 68296u, 1322, 266, 0.30598341, 0.00000000, 0.69757109, 0.03309281 },
	{ 0.562500, 16.0000, 151698u, 64874u, 1319, 242, 0.31024447, 0.00000000, 0.69412107, 0.03962017 },
	{ 0.750000, 16.0000, 216572u, 71772u, 1316, 221, 0.31522048, 0.00000000, 0.68961593, 0.04715170 },
	{ 1.000000, 16.0000, 288344u, 60222u, 1308, 207, 0.32320442, 0.00000000, 0.68453039, 0.05718232 },
	{ 1.333000, 16.0000, 348566u, 59637u, 1264, 197, 0.34202128, 0.00000000, 0.67819149, 0.06983339 },
	{ 1.600000, 16.0000, 408203u, 61474u, 1232, 193, 0.35459711, 0.00000000, 0.67277893, 0.07975207 },
	{ 1.778000, 16.0000, 469677u, 60264u, 1312, 192, 0.33721814, 0.00000000, 0.66962250, 0.08648649 },
	{ 2.100000, 16.0000, 529941u, 60306u, 1196, 193, 0.37114160, 0.00000000, 0.66413523, 0.09927984 },
	{ 2.500000, 16.0000, 590247u, 61701u, 1290, 200, 0.35435294, 0.00000000, 0.65788235, 0.11764706 },
	{ 3.000000, 16.0000, 651948u, 58861u, 1145, 211, 0.39349776, 0.00000000, 0.65022422, 0.14189644 },
	{ 4.000000, 16.0000, 710809u, 65174u, 1146, 225, 0.40266393, 0.00000000, 0.63750000, 0.18442623 },
};
