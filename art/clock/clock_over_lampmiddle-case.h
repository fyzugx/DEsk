/* clock_over_lampmiddle-case.h: made by clock_over_lampmiddle.py with clock_over_lampmiddle-case.bin -- do not edit, make again.
 * The clock's case and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in clock_over_lampmiddle-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CLOCK_OVER_LAMPMIDDLE_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CLOCK_OVER_LAMPMIDDLE_CASE_ASPECTS 12
#define CLOCK_OVER_LAMPMIDDLE_CASE_HXS 1
#define CLOCK_OVER_LAMPMIDDLE_CASE_BIN_SIZE 828115u

static const struct room_case_bake CLOCK_OVER_LAMPMIDDLE_CASE[CLOCK_OVER_LAMPMIDDLE_CASE_ASPECTS * CLOCK_OVER_LAMPMIDDLE_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 86850u, 1440, 330, 0.41401082, 0.00000000, 0.84696332, 0.02976459 },
	{ 0.420000, 16.0000, 86850u, 71007u, 1442, 268, 0.41498815, 0.00000000, 0.84212085, 0.03334163 },
	{ 0.562500, 16.0000, 157857u, 66733u, 1437, 242, 0.41734575, 0.00000000, 0.83556461, 0.03962017 },
	{ 0.750000, 16.0000, 224590u, 65238u, 1432, 224, 0.42019915, 0.00000000, 0.82759602, 0.04779176 },
	{ 1.000000, 16.0000, 289828u, 63244u, 1423, 211, 0.42430939, 0.00000000, 0.81740331, 0.05828729 },
	{ 1.333000, 16.0000, 353072u, 64352u, 1364, 197, 0.43590426, 0.00000000, 0.79867021, 0.06983339 },
	{ 1.600000, 16.0000, 417424u, 67118u, 1324, 192, 0.44524793, 0.00000000, 0.78719008, 0.07933884 },
	{ 1.778000, 16.0000, 484542u, 66375u, 1441, 191, 0.42766658, 0.00000000, 0.79275399, 0.08603604 },
	{ 2.100000, 16.0000, 550917u, 68630u, 1261, 189, 0.45492406, 0.00000000, 0.76384125, 0.09722222 },
	{ 2.500000, 16.0000, 619547u, 67888u, 1354, 192, 0.45058824, 0.00000000, 0.76917647, 0.11294118 },
	{ 3.000000, 16.0000, 687435u, 66866u, 1274, 202, 0.46345291, 0.00000000, 0.74910314, 0.13584398 },
	{ 4.000000, 16.0000, 754301u, 73814u, 1186, 215, 0.47356557, 0.00000000, 0.71659836, 0.17622951 },
};
