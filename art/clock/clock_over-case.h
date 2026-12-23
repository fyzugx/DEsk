/* clock_over-case.h: made by clock_over.py with clock_over-case.bin -- do not edit, make again.
 * The clock's case and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in clock_over-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CLOCK_OVER_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CLOCK_OVER_CASE_ASPECTS 12
#define CLOCK_OVER_CASE_HXS 1
#define CLOCK_OVER_CASE_BIN_SIZE 839239u

static const struct room_case_bake CLOCK_OVER_CASE[CLOCK_OVER_CASE_ASPECTS * CLOCK_OVER_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 85986u, 1402, 331, 0.40799759, 0.00000000, 0.82952495, 0.02985478 },
	{ 0.420000, 16.0000, 85986u, 71488u, 1403, 269, 0.40876777, 0.00000000, 0.82434834, 0.03346604 },
	{ 0.562500, 16.0000, 157474u, 69896u, 1394, 242, 0.41298021, 0.00000000, 0.81868452, 0.03962017 },
	{ 0.750000, 16.0000, 227370u, 74052u, 1386, 224, 0.41678521, 0.00000000, 0.81109531, 0.04779176 },
	{ 1.000000, 16.0000, 301422u, 64944u, 1386, 209, 0.41906077, 0.00000000, 0.80193370, 0.05773481 },
	{ 1.333000, 16.0000, 366366u, 65923u, 1340, 196, 0.43244681, 0.00000000, 0.78882979, 0.06947891 },
	{ 1.600000, 16.0000, 432289u, 70583u, 1325, 191, 0.43646694, 0.00000000, 0.77866736, 0.07892562 },
	{ 1.778000, 16.0000, 502872u, 66596u, 1382, 190, 0.42563973, 0.00000000, 0.77577907, 0.08558559 },
	{ 2.100000, 16.0000, 569468u, 68932u, 1259, 188, 0.44683978, 0.00000000, 0.75526703, 0.09670782 },
	{ 2.500000, 16.0000, 638400u, 66040u, 1328, 192, 0.44258824, 0.00000000, 0.75505882, 0.11294118 },
	{ 3.000000, 16.0000, 704440u, 64285u, 1218, 198, 0.45291480, 0.00000000, 0.72600897, 0.13315400 },
	{ 4.000000, 16.0000, 768725u, 70514u, 1183, 212, 0.45860656, 0.00000000, 0.70102459, 0.17377049 },
};
