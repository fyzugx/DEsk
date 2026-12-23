/* clock_over_aluminium-case.h: made by clock_over_aluminium.py with clock_over_aluminium-case.bin -- do not edit, make again.
 * The clock's case and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in clock_over_aluminium-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CLOCK_OVER_ALUMINIUM_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CLOCK_OVER_ALUMINIUM_CASE_ASPECTS 12
#define CLOCK_OVER_ALUMINIUM_CASE_HXS 1
#define CLOCK_OVER_ALUMINIUM_CASE_BIN_SIZE 987100u

static const struct room_case_bake CLOCK_OVER_ALUMINIUM_CASE[CLOCK_OVER_ALUMINIUM_CASE_ASPECTS * CLOCK_OVER_ALUMINIUM_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 110810u, 1360, 286, 0.42002405, 0.00000000, 0.82892363, 0.02579598 },
	{ 0.420000, 16.0000, 110810u, 96795u, 1383, 250, 0.41439573, 0.00000000, 0.82405213, 0.03110226 },
	{ 0.562500, 16.0000, 207605u, 83442u, 1351, 227, 0.42491269, 0.00000000, 0.81810244, 0.03716437 },
	{ 0.750000, 16.0000, 291047u, 80503u, 1340, 209, 0.42901849, 0.00000000, 0.81024182, 0.04459142 },
	{ 1.000000, 16.0000, 371550u, 77900u, 1312, 197, 0.43812155, 0.00000000, 0.80055249, 0.05441989 },
	{ 1.333000, 16.0000, 449450u, 80437u, 1262, 189, 0.44734043, 0.00000000, 0.78297872, 0.06699752 },
	{ 1.600000, 16.0000, 529887u, 77157u, 1242, 184, 0.44860537, 0.00000000, 0.76936983, 0.07603306 },
	{ 1.778000, 16.0000, 607044u, 75828u, 1311, 182, 0.44261464, 0.00000000, 0.77476564, 0.08198198 },
	{ 2.100000, 16.0000, 682872u, 80209u, 1191, 180, 0.45345419, 0.00000000, 0.74522293, 0.09259259 },
	{ 2.500000, 16.0000, 763081u, 75409u, 1274, 177, 0.45270588, 0.00000000, 0.75247059, 0.10411765 },
	{ 3.000000, 16.0000, 838490u, 75178u, 1169, 175, 0.45739910, 0.00000000, 0.71950673, 0.11768662 },
	{ 4.000000, 16.0000, 913668u, 73432u, 1155, 173, 0.46106557, 0.00000000, 0.69774590, 0.14180328 },
};
