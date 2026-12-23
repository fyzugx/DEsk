/* clock_mid-case.h: made by clock_mid.py with clock_mid-case.bin -- do not edit, make again.
 * The clock's case and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in clock_mid-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CLOCK_MID_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CLOCK_MID_CASE_ASPECTS 12
#define CLOCK_MID_CASE_HXS 1
#define CLOCK_MID_CASE_BIN_SIZE 1159191u

static const struct room_case_bake CLOCK_MID_CASE[CLOCK_MID_CASE_ASPECTS * CLOCK_MID_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 137993u, 1361, 342, 0.12627781, 0.00000000, 0.53547805, 0.03084694 },
	{ 0.420000, 16.0000, 137993u, 109309u, 1400, 276, 0.11996445, 0.00000000, 0.53465640, 0.03433690 },
	{ 0.562500, 16.0000, 247302u, 98403u, 1350, 242, 0.14115250, 0.00000000, 0.53405122, 0.03962017 },
	{ 0.750000, 16.0000, 345705u, 105600u, 1342, 225, 0.15135135, 0.00000000, 0.53314367, 0.04800512 },
	{ 1.000000, 16.0000, 451305u, 91365u, 1344, 210, 0.16049724, 0.00000000, 0.53176796, 0.05801105 },
	{ 1.333000, 16.0000, 542670u, 88420u, 1315, 200, 0.18031915, 0.00000000, 0.53005319, 0.07089685 },
	{ 1.600000, 16.0000, 631090u, 89890u, 1307, 196, 0.19034091, 0.00000000, 0.52789256, 0.08099174 },
	{ 1.778000, 16.0000, 720980u, 89443u, 1416, 194, 0.16974918, 0.00000000, 0.52850266, 0.08738739 },
	{ 2.100000, 16.0000, 810423u, 88252u, 1291, 195, 0.20651641, 0.00000000, 0.52278295, 0.10030864 },
	{ 2.500000, 16.0000, 898675u, 85915u, 1315, 195, 0.21341176, 0.00000000, 0.52282353, 0.11470588 },
	{ 3.000000, 16.0000, 984590u, 85312u, 1401, 206, 0.20829596, 0.00000000, 0.52242152, 0.13853396 },
	{ 4.000000, 16.0000, 1069902u, 89289u, 1220, 221, 0.25409836, 0.00000000, 0.50409836, 0.18114754 },
};
