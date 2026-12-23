/* post_mid_lampmiddle-case.h: made by post_mid_lampmiddle.py with post_mid_lampmiddle-case.bin -- do not edit, make again.
 * The post box and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in post_mid_lampmiddle-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * POST_MID_LAMPMIDDLE_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define POST_MID_LAMPMIDDLE_CASE_ASPECTS 12
#define POST_MID_LAMPMIDDLE_CASE_HXS 1
#define POST_MID_LAMPMIDDLE_CASE_BIN_SIZE 1246382u

static const struct room_case_bake POST_MID_LAMPMIDDLE_CASE[POST_MID_LAMPMIDDLE_CASE_ASPECTS * POST_MID_LAMPMIDDLE_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 186079u, 1109, 754, 0.25586290, 0.00000000, 0.58929645, 0.06800758 },
	{ 0.420000, 16.0000, 186079u, 148881u, 1108, 565, 0.25947867, 0.00000000, 0.58767773, 0.07029112 },
	{ 0.562500, 16.0000, 334960u, 125741u, 1108, 444, 0.26367870, 0.00000000, 0.58614668, 0.07269155 },
	{ 0.750000, 16.0000, 460701u, 113280u, 1107, 353, 0.26941679, 0.00000000, 0.58435277, 0.07531470 },
	{ 1.000000, 16.0000, 573981u, 104109u, 1104, 278, 0.27651934, 0.00000000, 0.58149171, 0.07679558 },
	{ 1.333000, 16.0000, 678090u, 100139u, 1099, 220, 0.28590426, 0.00000000, 0.57819149, 0.07798653 },
	{ 1.600000, 16.0000, 778229u, 96307u, 1088, 196, 0.29416322, 0.00000000, 0.57515496, 0.08099174 },
	{ 1.778000, 16.0000, 874536u, 92648u, 1071, 182, 0.30149481, 0.00000000, 0.57284013, 0.08198198 },
	{ 2.100000, 16.0000, 967184u, 83575u, 1009, 165, 0.32165605, 0.00000000, 0.56883880, 0.08487654 },
	{ 2.500000, 16.0000, 1050759u, 73099u, 921, 145, 0.33811765, 0.00000000, 0.55482353, 0.08529412 },
	{ 3.000000, 16.0000, 1123858u, 63293u, 813, 129, 0.35538117, 0.00000000, 0.53766816, 0.08675185 },
	{ 4.000000, 16.0000, 1187151u, 59231u, 798, 111, 0.35860656, 0.00000000, 0.52213115, 0.09098361 },
};
