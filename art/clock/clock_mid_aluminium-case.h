/* clock_mid_aluminium-case.h: made by clock_mid_aluminium.py with clock_mid_aluminium-case.bin -- do not edit, make again.
 * The clock's case and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in clock_mid_aluminium-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CLOCK_MID_ALUMINIUM_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CLOCK_MID_ALUMINIUM_CASE_ASPECTS 12
#define CLOCK_MID_ALUMINIUM_CASE_HXS 1
#define CLOCK_MID_ALUMINIUM_CASE_BIN_SIZE 1285212u

static const struct room_case_bake CLOCK_MID_ALUMINIUM_CASE[CLOCK_MID_ALUMINIUM_CASE_ASPECTS * CLOCK_MID_ALUMINIUM_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 165407u, 1303, 286, 0.14341551, 0.00000000, 0.53517739, 0.02579598 },
	{ 0.420000, 16.0000, 165407u, 135384u, 1353, 250, 0.13359005, 0.00000000, 0.53436019, 0.03110226 },
	{ 0.562500, 16.0000, 300791u, 110316u, 1306, 227, 0.15366705, 0.00000000, 0.53376019, 0.03716437 },
	{ 0.750000, 16.0000, 411107u, 113146u, 1286, 210, 0.16671408, 0.00000000, 0.53257468, 0.04480478 },
	{ 1.000000, 16.0000, 524253u, 100522u, 1276, 197, 0.17651934, 0.00000000, 0.52900552, 0.05441989 },
	{ 1.333000, 16.0000, 624775u, 97564u, 1222, 189, 0.18297872, 0.00000000, 0.50797872, 0.06699752 },
	{ 1.600000, 16.0000, 722339u, 97154u, 1217, 184, 0.19137397, 0.00000000, 0.50568182, 0.07603306 },
	{ 1.778000, 16.0000, 819493u, 95549u, 1249, 182, 0.18900431, 0.00000000, 0.50544718, 0.08198198 },
	{ 2.100000, 16.0000, 915042u, 97439u, 1214, 180, 0.20725135, 0.00000000, 0.50465458, 0.09259259 },
	{ 2.500000, 16.0000, 1012481u, 91751u, 1215, 177, 0.21858824, 0.00000000, 0.50447059, 0.10411765 },
	{ 3.000000, 16.0000, 1104232u, 90586u, 1235, 175, 0.22735426, 0.00000000, 0.50426009, 0.11768662 },
	{ 4.000000, 16.0000, 1194818u, 90394u, 1216, 182, 0.25471311, 0.00000000, 0.50389344, 0.14918033 },
};
