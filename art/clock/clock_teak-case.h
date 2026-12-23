/* clock_teak-case.h: made by clock_teak.py with clock_teak-case.bin -- do not edit, make again.
 * The clock's case and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in clock_teak-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CLOCK_TEAK_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CLOCK_TEAK_CASE_ASPECTS 12
#define CLOCK_TEAK_CASE_HXS 1
#define CLOCK_TEAK_CASE_BIN_SIZE 1641745u

static const struct room_case_bake CLOCK_TEAK_CASE[CLOCK_TEAK_CASE_ASPECTS * CLOCK_TEAK_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 233997u, 1320, 293, 0.30366807, 0.00000000, 0.70054119, 0.02642735 },
	{ 0.420000, 16.0000, 233997u, 181026u, 1320, 255, 0.30627962, 0.00000000, 0.69727488, 0.03172431 },
	{ 0.562500, 16.0000, 415023u, 148609u, 1315, 231, 0.31111758, 0.00000000, 0.69383003, 0.03781925 },
	{ 0.750000, 16.0000, 563632u, 153193u, 1310, 213, 0.31692745, 0.00000000, 0.68961593, 0.04544485 },
	{ 1.000000, 16.0000, 716825u, 123610u, 1301, 200, 0.32403315, 0.00000000, 0.68342541, 0.05524862 },
	{ 1.333000, 16.0000, 840435u, 118704u, 1286, 190, 0.33377660, 0.00000000, 0.67579787, 0.06735200 },
	{ 1.600000, 16.0000, 959139u, 115154u, 1263, 186, 0.34297521, 0.00000000, 0.66916322, 0.07685950 },
	{ 1.778000, 16.0000, 1074293u, 115588u, 1313, 184, 0.33493793, 0.00000000, 0.66759564, 0.08288288 },
	{ 2.100000, 16.0000, 1189881u, 115884u, 1204, 183, 0.35399314, 0.00000000, 0.64894659, 0.09413580 },
	{ 2.500000, 16.0000, 1305765u, 113809u, 1299, 183, 0.34611765, 0.00000000, 0.65176471, 0.10764706 },
	{ 3.000000, 16.0000, 1419574u, 110297u, 1226, 187, 0.35448430, 0.00000000, 0.62937220, 0.12575656 },
	{ 4.000000, 16.0000, 1529871u, 111874u, 1172, 206, 0.37786885, 0.00000000, 0.61803279, 0.16885246 },
};
