/* clock_over_teak-case.h: made by clock_over_teak.py with clock_over_teak-case.bin -- do not edit, make again.
 * The clock's case and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in clock_over_teak-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CLOCK_OVER_TEAK_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CLOCK_OVER_TEAK_CASE_ASPECTS 12
#define CLOCK_OVER_TEAK_CASE_HXS 1
#define CLOCK_OVER_TEAK_CASE_BIN_SIZE 1269183u

static const struct room_case_bake CLOCK_OVER_TEAK_CASE[CLOCK_OVER_TEAK_CASE_ASPECTS * CLOCK_OVER_TEAK_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 180837u, 1393, 292, 0.41040289, 0.00000000, 0.82922429, 0.02633715 },
	{ 0.420000, 16.0000, 180837u, 141517u, 1396, 255, 0.41084123, 0.00000000, 0.82434834, 0.03172431 },
	{ 0.562500, 16.0000, 322354u, 114463u, 1388, 232, 0.41472643, 0.00000000, 0.81868452, 0.03798297 },
	{ 0.750000, 16.0000, 436817u, 116816u, 1376, 214, 0.41963016, 0.00000000, 0.81109531, 0.04565820 },
	{ 1.000000, 16.0000, 553633u, 98881u, 1365, 199, 0.42458564, 0.00000000, 0.80165746, 0.05497238 },
	{ 1.333000, 16.0000, 652514u, 93124u, 1321, 189, 0.43696809, 0.00000000, 0.78829787, 0.06699752 },
	{ 1.600000, 16.0000, 745638u, 91172u, 1301, 185, 0.44085744, 0.00000000, 0.77685950, 0.07644628 },
	{ 1.778000, 16.0000, 836810u, 90576u, 1355, 184, 0.43222701, 0.00000000, 0.77552572, 0.08288288 },
	{ 2.100000, 16.0000, 927386u, 90663u, 1233, 181, 0.44953454, 0.00000000, 0.75159236, 0.09310700 },
	{ 2.500000, 16.0000, 1018049u, 84580u, 1319, 181, 0.44447059, 0.00000000, 0.75482353, 0.10647059 },
	{ 3.000000, 16.0000, 1102629u, 82510u, 1198, 184, 0.45560538, 0.00000000, 0.72421525, 0.12373907 },
	{ 4.000000, 16.0000, 1185139u, 84044u, 1167, 204, 0.46004098, 0.00000000, 0.69918033, 0.16721311 },
};
