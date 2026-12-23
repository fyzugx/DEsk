/* clock_lampmiddle-case.h: made by clock_lampmiddle.py with clock_lampmiddle-case.bin -- do not edit, make again.
 * The clock's case and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in clock_lampmiddle-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CLOCK_LAMPMIDDLE_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CLOCK_LAMPMIDDLE_CASE_ASPECTS 12
#define CLOCK_LAMPMIDDLE_CASE_HXS 1
#define CLOCK_LAMPMIDDLE_CASE_BIN_SIZE 815416u

static const struct room_case_bake CLOCK_LAMPMIDDLE_CASE[CLOCK_LAMPMIDDLE_CASE_ASPECTS * CLOCK_LAMPMIDDLE_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 83572u, 1322, 327, 0.30306675, 0.00000000, 0.70054119, 0.02949400 },
	{ 0.420000, 16.0000, 83572u, 69071u, 1322, 266, 0.30598341, 0.00000000, 0.69757109, 0.03309281 },
	{ 0.562500, 16.0000, 152643u, 66165u, 1320, 241, 0.30995343, 0.00000000, 0.69412107, 0.03945645 },
	{ 0.750000, 16.0000, 218808u, 67482u, 1317, 221, 0.31493599, 0.00000000, 0.68961593, 0.04715170 },
	{ 1.000000, 16.0000, 286290u, 60673u, 1310, 206, 0.32182320, 0.00000000, 0.68370166, 0.05690608 },
	{ 1.333000, 16.0000, 346963u, 63820u, 1278, 194, 0.33670213, 0.00000000, 0.67659574, 0.06876994 },
	{ 1.600000, 16.0000, 410783u, 67481u, 1259, 188, 0.34581612, 0.00000000, 0.67097107, 0.07768595 },
	{ 1.778000, 16.0000, 478264u, 63891u, 1321, 185, 0.33341779, 0.00000000, 0.66810236, 0.08333333 },
	{ 2.100000, 16.0000, 542155u, 68237u, 1224, 182, 0.36109750, 0.00000000, 0.66095051, 0.09362140 },
	{ 2.500000, 16.0000, 610392u, 66449u, 1311, 179, 0.34729412, 0.00000000, 0.65576471, 0.10529412 },
	{ 3.000000, 16.0000, 676841u, 65580u, 1197, 178, 0.37780269, 0.00000000, 0.64618834, 0.11970410 },
	{ 4.000000, 16.0000, 742421u, 72995u, 1180, 195, 0.39057377, 0.00000000, 0.63237705, 0.15983607 },
};
