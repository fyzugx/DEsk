/* clock_mid_ivory-case.h: made by clock_mid_ivory.py with clock_mid_ivory-case.bin -- do not edit, make again.
 * The clock's case and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in clock_mid_ivory-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CLOCK_MID_IVORY_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CLOCK_MID_IVORY_CASE_ASPECTS 12
#define CLOCK_MID_IVORY_CASE_HXS 1
#define CLOCK_MID_IVORY_CASE_BIN_SIZE 1017088u

static const struct room_case_bake CLOCK_MID_IVORY_CASE[CLOCK_MID_IVORY_CASE_ASPECTS * CLOCK_MID_IVORY_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 113685u, 1310, 286, 0.14131088, 0.00000000, 0.53517739, 0.02579598 },
	{ 0.420000, 16.0000, 113685u, 90595u, 1368, 250, 0.12914692, 0.00000000, 0.53436019, 0.03110226 },
	{ 0.562500, 16.0000, 204280u, 86721u, 1302, 227, 0.15483120, 0.00000000, 0.53376019, 0.03716437 },
	{ 0.750000, 16.0000, 291001u, 92368u, 1289, 209, 0.16586060, 0.00000000, 0.53257468, 0.04459142 },
	{ 1.000000, 16.0000, 383369u, 85265u, 1298, 197, 0.17154696, 0.00000000, 0.53011050, 0.05441989 },
	{ 1.333000, 16.0000, 468634u, 85389u, 1248, 189, 0.18297872, 0.00000000, 0.51489362, 0.06699752 },
	{ 1.600000, 16.0000, 554023u, 77045u, 1224, 184, 0.19137397, 0.00000000, 0.50748967, 0.07603306 },
	{ 1.778000, 16.0000, 631068u, 79379u, 1240, 182, 0.19331138, 0.00000000, 0.50747403, 0.08198198 },
	{ 2.100000, 16.0000, 710447u, 80475u, 1215, 180, 0.20725135, 0.00000000, 0.50489956, 0.09259259 },
	{ 2.500000, 16.0000, 790922u, 72735u, 1216, 177, 0.21835294, 0.00000000, 0.50447059, 0.10411765 },
	{ 3.000000, 16.0000, 863657u, 75936u, 1234, 175, 0.22757848, 0.00000000, 0.50426009, 0.11768662 },
	{ 4.000000, 16.0000, 939593u, 77495u, 1215, 178, 0.25491803, 0.00000000, 0.50389344, 0.14590164 },
};
