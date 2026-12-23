/* post_mid_over-case.h: made by post_mid_over.py with post_mid_over-case.bin -- do not edit, make again.
 * The post box and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in post_mid_over-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * POST_MID_OVER_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define POST_MID_OVER_CASE_ASPECTS 12
#define POST_MID_OVER_CASE_HXS 1
#define POST_MID_OVER_CASE_BIN_SIZE 1307967u

static const struct room_case_bake POST_MID_OVER_CASE[POST_MID_OVER_CASE_ASPECTS * POST_MID_OVER_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 196532u, 1368, 754, 0.28893566, 0.00000000, 0.70024053, 0.06800758 },
	{ 0.420000, 16.0000, 196532u, 157024u, 1370, 563, 0.29146919, 0.00000000, 0.69727488, 0.07004230 },
	{ 0.562500, 16.0000, 353556u, 132576u, 1370, 444, 0.29511059, 0.00000000, 0.69383003, 0.07269155 },
	{ 0.750000, 16.0000, 486132u, 119615u, 1364, 353, 0.30156472, 0.00000000, 0.68961593, 0.07531470 },
	{ 1.000000, 16.0000, 605747u, 105553u, 1289, 282, 0.32734807, 0.00000000, 0.68342541, 0.07790055 },
	{ 1.333000, 16.0000, 711300u, 97920u, 1224, 235, 0.35053191, 0.00000000, 0.67606383, 0.08330379 },
	{ 1.600000, 16.0000, 809220u, 95122u, 1189, 216, 0.36311983, 0.00000000, 0.67019628, 0.08925620 },
	{ 1.778000, 16.0000, 904342u, 93294u, 1223, 219, 0.35469977, 0.00000000, 0.66455536, 0.09864865 },
	{ 2.100000, 16.0000, 997636u, 86499u, 1063, 191, 0.37824596, 0.00000000, 0.63865752, 0.09825103 },
	{ 2.500000, 16.0000, 1084135u, 78076u, 916, 187, 0.39011765, 0.00000000, 0.60564706, 0.11000000 },
	{ 3.000000, 16.0000, 1162211u, 72699u, 900, 179, 0.39349776, 0.00000000, 0.59529148, 0.12037660 },
	{ 4.000000, 16.0000, 1234910u, 73057u, 988, 259, 0.38401639, 0.00000000, 0.58647541, 0.21229508 },
};
