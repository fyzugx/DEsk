/* clock_mid_lampmiddle-case.h: made by clock_mid_lampmiddle.py with clock_mid_lampmiddle-case.bin -- do not edit, make again.
 * The clock's case and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in clock_mid_lampmiddle-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CLOCK_MID_LAMPMIDDLE_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CLOCK_MID_LAMPMIDDLE_CASE_ASPECTS 12
#define CLOCK_MID_LAMPMIDDLE_CASE_HXS 1
#define CLOCK_MID_LAMPMIDDLE_CASE_BIN_SIZE 807605u

static const struct room_case_bake CLOCK_MID_LAMPMIDDLE_CASE[CLOCK_MID_LAMPMIDDLE_CASE_ASPECTS * CLOCK_MID_LAMPMIDDLE_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 86121u, 1398, 343, 0.12958509, 0.00000000, 0.54990980, 0.03093713 },
	{ 0.420000, 16.0000, 86121u, 68750u, 1402, 276, 0.13388626, 0.00000000, 0.54917062, 0.03433690 },
	{ 0.562500, 16.0000, 154871u, 65233u, 1396, 243, 0.14202561, 0.00000000, 0.54831199, 0.03978389 },
	{ 0.750000, 16.0000, 220104u, 63570u, 1389, 223, 0.15163585, 0.00000000, 0.54679943, 0.04757841 },
	{ 1.000000, 16.0000, 283674u, 60948u, 1382, 209, 0.16325967, 0.00000000, 0.54502762, 0.05773481 },
	{ 1.333000, 16.0000, 344622u, 62850u, 1334, 198, 0.18670213, 0.00000000, 0.54148936, 0.07018788 },
	{ 1.600000, 16.0000, 407472u, 66321u, 1319, 194, 0.19808884, 0.00000000, 0.53873967, 0.08016529 },
	{ 1.778000, 16.0000, 473793u, 64467u, 1330, 190, 0.20344565, 0.00000000, 0.54041044, 0.08558559 },
	{ 2.100000, 16.0000, 538260u, 68116u, 1263, 189, 0.21876531, 0.00000000, 0.52817246, 0.09722222 },
	{ 2.500000, 16.0000, 606376u, 66573u, 1366, 194, 0.20988235, 0.00000000, 0.53129412, 0.11411765 },
	{ 3.000000, 16.0000, 672949u, 65248u, 1333, 202, 0.22959641, 0.00000000, 0.52847534, 0.13584398 },
	{ 4.000000, 16.0000, 738197u, 69408u, 1177, 213, 0.26741803, 0.00000000, 0.50860656, 0.17459016 },
};
