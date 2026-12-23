/* clock_over_ivory-case.h: made by clock_over_ivory.py with clock_over_ivory-case.bin -- do not edit, make again.
 * The clock's case and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in clock_over_ivory-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CLOCK_OVER_IVORY_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CLOCK_OVER_IVORY_CASE_ASPECTS 12
#define CLOCK_OVER_IVORY_CASE_HXS 1
#define CLOCK_OVER_IVORY_CASE_BIN_SIZE 672013u

static const struct room_case_bake CLOCK_OVER_IVORY_CASE[CLOCK_OVER_IVORY_CASE_ASPECTS * CLOCK_OVER_IVORY_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 68874u, 1358, 286, 0.42062538, 0.00000000, 0.82892363, 0.02579598 },
	{ 0.420000, 16.0000, 68874u, 57867u, 1381, 250, 0.41498815, 0.00000000, 0.82405213, 0.03110226 },
	{ 0.562500, 16.0000, 126741u, 54839u, 1347, 227, 0.42607683, 0.00000000, 0.81810244, 0.03716437 },
	{ 0.750000, 16.0000, 181580u, 60339u, 1330, 209, 0.43214794, 0.00000000, 0.81052632, 0.04459142 },
	{ 1.000000, 16.0000, 241919u, 54524u, 1317, 197, 0.43674033, 0.00000000, 0.80055249, 0.05441989 },
	{ 1.333000, 16.0000, 296443u, 58976u, 1262, 189, 0.44893617, 0.00000000, 0.78457447, 0.06699752 },
	{ 1.600000, 16.0000, 355419u, 55655u, 1236, 184, 0.45067149, 0.00000000, 0.76988636, 0.07603306 },
	{ 1.778000, 16.0000, 411074u, 50615u, 1291, 182, 0.44768178, 0.00000000, 0.77476564, 0.08198198 },
	{ 2.100000, 16.0000, 461689u, 57300u, 1185, 180, 0.45369917, 0.00000000, 0.74399804, 0.09259259 },
	{ 2.500000, 16.0000, 518989u, 50098u, 1266, 177, 0.45482353, 0.00000000, 0.75270588, 0.10411765 },
	{ 3.000000, 16.0000, 569087u, 51765u, 1165, 175, 0.45739910, 0.00000000, 0.71860987, 0.11768662 },
	{ 4.000000, 16.0000, 620852u, 51161u, 1155, 174, 0.46106557, 0.00000000, 0.69774590, 0.14262295 },
};
