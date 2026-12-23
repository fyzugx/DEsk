/* post_mid-case.h: made by post_mid.py with post_mid-case.bin -- do not edit, make again.
 * The post box and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in post_mid-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * POST_MID_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define POST_MID_CASE_ASPECTS 12
#define POST_MID_CASE_HXS 1
#define POST_MID_CASE_BIN_SIZE 1876822u

static const struct room_case_bake POST_MID_CASE[POST_MID_CASE_ASPECTS * POST_MID_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 316051u, 1464, 755, 0.14912808, 0.00000000, 0.58929645, 0.06809777 },
	{ 0.420000, 16.0000, 316051u, 248356u, 1494, 565, 0.14514218, 0.00000000, 0.58767773, 0.07029112 },
	{ 0.562500, 16.0000, 564407u, 203315u, 1471, 444, 0.15803260, 0.00000000, 0.58614668, 0.07269155 },
	{ 0.750000, 16.0000, 767722u, 176212u, 1426, 353, 0.17866287, 0.00000000, 0.58435277, 0.07531470 },
	{ 1.000000, 16.0000, 943934u, 149121u, 1300, 282, 0.22237569, 0.00000000, 0.58149171, 0.07790055 },
	{ 1.333000, 16.0000, 1093055u, 131396u, 1233, 236, 0.25000000, 0.00000000, 0.57792553, 0.08365828 },
	{ 1.600000, 16.0000, 1224451u, 122478u, 1264, 221, 0.24819215, 0.00000000, 0.57463843, 0.09132231 },
	{ 1.778000, 16.0000, 1346929u, 118411u, 1272, 218, 0.24879655, 0.00000000, 0.57106663, 0.09819820 },
	{ 2.100000, 16.0000, 1465340u, 109649u, 1178, 207, 0.26335130, 0.00000000, 0.55193533, 0.10648148 },
	{ 2.500000, 16.0000, 1574989u, 101890u, 1027, 206, 0.27623529, 0.00000000, 0.51788235, 0.12117647 },
	{ 3.000000, 16.0000, 1676879u, 97482u, 976, 217, 0.28789238, 0.00000000, 0.50672646, 0.14593141 },
	{ 4.000000, 16.0000, 1774361u, 102461u, 1180, 267, 0.26331967, 0.00000000, 0.50512295, 0.21885246 },
};
