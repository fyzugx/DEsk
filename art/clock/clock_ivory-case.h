/* clock_ivory-case.h: made by clock_ivory.py with clock_ivory-case.bin -- do not edit, make again.
 * The clock's case and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in clock_ivory-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CLOCK_IVORY_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CLOCK_IVORY_CASE_ASPECTS 12
#define CLOCK_IVORY_CASE_HXS 1
#define CLOCK_IVORY_CASE_BIN_SIZE 1044521u

static const struct room_case_bake CLOCK_IVORY_CASE[CLOCK_IVORY_CASE_ASPECTS * CLOCK_IVORY_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 112275u, 1298, 286, 0.30998196, 0.00000000, 0.70024053, 0.02579598 },
	{ 0.420000, 16.0000, 112275u, 92080u, 1304, 250, 0.31101896, 0.00000000, 0.69727488, 0.03110226 },
	{ 0.562500, 16.0000, 204355u, 86992u, 1286, 227, 0.31955763, 0.00000000, 0.69383003, 0.03716437 },
	{ 0.750000, 16.0000, 291347u, 96214u, 1272, 209, 0.32745377, 0.00000000, 0.68933144, 0.04459142 },
	{ 1.000000, 16.0000, 387561u, 83855u, 1270, 197, 0.33204420, 0.00000000, 0.68287293, 0.05441989 },
	{ 1.333000, 16.0000, 471416u, 87835u, 1237, 189, 0.34255319, 0.00000000, 0.67154255, 0.06699752 },
	{ 1.600000, 16.0000, 559251u, 79839u, 1196, 184, 0.34659091, 0.00000000, 0.65547521, 0.07603306 },
	{ 1.778000, 16.0000, 639090u, 80383u, 1187, 182, 0.34988599, 0.00000000, 0.65062072, 0.08198198 },
	{ 2.100000, 16.0000, 719473u, 84345u, 1171, 180, 0.35472807, 0.00000000, 0.64159726, 0.09259259 },
	{ 2.500000, 16.0000, 803818u, 78622u, 1229, 177, 0.34658824, 0.00000000, 0.63576471, 0.10411765 },
	{ 3.000000, 16.0000, 882440u, 80377u, 1222, 175, 0.35538117, 0.00000000, 0.62937220, 0.11768662 },
	{ 4.000000, 16.0000, 962817u, 81704u, 1169, 175, 0.37848361, 0.00000000, 0.61803279, 0.14344262 },
};
