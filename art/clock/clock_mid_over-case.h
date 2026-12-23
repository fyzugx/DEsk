/* clock_mid_over-case.h: made by clock_mid_over.py with clock_mid_over-case.bin -- do not edit, make again.
 * The clock's case and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in clock_mid_over-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CLOCK_MID_OVER_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CLOCK_MID_OVER_CASE_ASPECTS 12
#define CLOCK_MID_OVER_CASE_HXS 1
#define CLOCK_MID_OVER_CASE_BIN_SIZE 780687u

static const struct room_case_bake CLOCK_MID_OVER_CASE[CLOCK_MID_OVER_CASE_ASPECTS * CLOCK_MID_OVER_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 84494u, 1374, 337, 0.23782321, 0.00000000, 0.65093205, 0.03039596 },
	{ 0.420000, 16.0000, 84494u, 69352u, 1399, 270, 0.23430095, 0.00000000, 0.64869668, 0.03359045 },
	{ 0.562500, 16.0000, 153846u, 65201u, 1361, 240, 0.25000000, 0.00000000, 0.64610012, 0.03929273 },
	{ 0.750000, 16.0000, 219047u, 70294u, 1355, 221, 0.25718350, 0.00000000, 0.64267425, 0.04715170 },
	{ 1.000000, 16.0000, 289341u, 60806u, 1335, 207, 0.26906077, 0.00000000, 0.63784530, 0.05718232 },
	{ 1.333000, 16.0000, 350147u, 60698u, 1301, 197, 0.28563830, 0.00000000, 0.63164894, 0.06983339 },
	{ 1.600000, 16.0000, 410845u, 62549u, 1283, 193, 0.29493802, 0.00000000, 0.62629132, 0.07975207 },
	{ 1.778000, 16.0000, 473394u, 60516u, 1323, 192, 0.29009374, 0.00000000, 0.62528503, 0.08648649 },
	{ 2.100000, 16.0000, 533910u, 61880u, 1253, 191, 0.30548751, 0.00000000, 0.61244488, 0.09825103 },
	{ 2.500000, 16.0000, 595790u, 62067u, 1380, 201, 0.28988235, 0.00000000, 0.61458824, 0.11823529 },
	{ 3.000000, 16.0000, 657857u, 58669u, 1257, 206, 0.31390135, 0.00000000, 0.59573991, 0.13853396 },
	{ 4.000000, 16.0000, 716526u, 64161u, 1188, 221, 0.33729508, 0.00000000, 0.58073770, 0.18114754 },
};
