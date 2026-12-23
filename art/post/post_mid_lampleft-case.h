/* post_mid_lampleft-case.h: made by post_mid_lampleft.py with post_mid_lampleft-case.bin -- do not edit, make again.
 * The post box and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in post_mid_lampleft-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * POST_MID_LAMPLEFT_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define POST_MID_LAMPLEFT_CASE_ASPECTS 12
#define POST_MID_LAMPLEFT_CASE_HXS 1
#define POST_MID_LAMPLEFT_CASE_BIN_SIZE 1281674u

static const struct room_case_bake POST_MID_LAMPLEFT_CASE[POST_MID_LAMPLEFT_CASE_ASPECTS * POST_MID_LAMPLEFT_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 190197u, 1238, 755, 0.34155141, 0.00000000, 0.71377029, 0.06809777 },
	{ 0.420000, 16.0000, 190197u, 151597u, 1238, 566, 0.34389810, 0.00000000, 0.71060427, 0.07041553 },
	{ 0.562500, 16.0000, 341794u, 128447u, 1236, 444, 0.34662398, 0.00000000, 0.70634459, 0.07269155 },
	{ 0.750000, 16.0000, 470241u, 114504u, 1232, 356, 0.34992888, 0.00000000, 0.70042674, 0.07595477 },
	{ 1.000000, 16.0000, 584745u, 104467u, 1203, 286, 0.35469613, 0.00000000, 0.68701657, 0.07900552 },
	{ 1.333000, 16.0000, 689212u, 97147u, 1134, 236, 0.36010638, 0.00000000, 0.66170213, 0.08365828 },
	{ 1.600000, 16.0000, 786359u, 95073u, 1233, 214, 0.36492769, 0.00000000, 0.68336777, 0.08842975 },
	{ 1.778000, 16.0000, 881432u, 91728u, 1066, 209, 0.36762098, 0.00000000, 0.63769952, 0.09414414 },
	{ 2.100000, 16.0000, 973160u, 86068u, 1033, 200, 0.37432631, 0.00000000, 0.62738854, 0.10288066 },
	{ 2.500000, 16.0000, 1059228u, 78067u, 914, 194, 0.39952941, 0.00000000, 0.61458824, 0.11411765 },
	{ 3.000000, 16.0000, 1137295u, 73602u, 919, 198, 0.40470852, 0.00000000, 0.61076233, 0.13315400 },
	{ 4.000000, 16.0000, 1210897u, 70777u, 993, 264, 0.41352459, 0.00000000, 0.61700820, 0.21639344 },
};
