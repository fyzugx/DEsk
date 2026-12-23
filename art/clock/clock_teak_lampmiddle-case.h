/* clock_teak_lampmiddle-case.h: made by clock_teak_lampmiddle.py with clock_teak_lampmiddle-case.bin -- do not edit, make again.
 * The clock's case and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in clock_teak_lampmiddle-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CLOCK_TEAK_LAMPMIDDLE_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CLOCK_TEAK_LAMPMIDDLE_CASE_ASPECTS 12
#define CLOCK_TEAK_LAMPMIDDLE_CASE_HXS 1
#define CLOCK_TEAK_LAMPMIDDLE_CASE_BIN_SIZE 1251402u

static const struct room_case_bake CLOCK_TEAK_LAMPMIDDLE_CASE[CLOCK_TEAK_LAMPMIDDLE_CASE_ASPECTS * CLOCK_TEAK_LAMPMIDDLE_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 179353u, 1320, 293, 0.30366807, 0.00000000, 0.70054119, 0.02642735 },
	{ 0.420000, 16.0000, 179353u, 138705u, 1320, 255, 0.30627962, 0.00000000, 0.69727488, 0.03172431 },
	{ 0.562500, 16.0000, 318058u, 111793u, 1316, 231, 0.31082654, 0.00000000, 0.69383003, 0.03781925 },
	{ 0.750000, 16.0000, 429851u, 109526u, 1311, 213, 0.31664296, 0.00000000, 0.68961593, 0.04544485 },
	{ 1.000000, 16.0000, 539377u, 96488u, 1303, 199, 0.32375691, 0.00000000, 0.68370166, 0.05497238 },
	{ 1.333000, 16.0000, 635865u, 91371u, 1258, 189, 0.34175532, 0.00000000, 0.67632979, 0.06699752 },
	{ 1.600000, 16.0000, 727236u, 89128u, 1236, 184, 0.35149793, 0.00000000, 0.67071281, 0.07603306 },
	{ 1.778000, 16.0000, 816364u, 88740u, 1320, 182, 0.33367114, 0.00000000, 0.66810236, 0.08198198 },
	{ 2.100000, 16.0000, 905104u, 90390u, 1211, 180, 0.36379226, 0.00000000, 0.66046056, 0.09259259 },
	{ 2.500000, 16.0000, 995494u, 86419u, 1309, 177, 0.34752941, 0.00000000, 0.65552941, 0.10411765 },
	{ 3.000000, 16.0000, 1081913u, 83664u, 1184, 176, 0.38004484, 0.00000000, 0.64551570, 0.11835911 },
	{ 4.000000, 16.0000, 1165577u, 85825u, 1165, 182, 0.39180328, 0.00000000, 0.63053279, 0.14918033 },
};
