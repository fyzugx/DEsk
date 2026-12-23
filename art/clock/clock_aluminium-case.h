/* clock_aluminium-case.h: made by clock_aluminium.py with clock_aluminium-case.bin -- do not edit, make again.
 * The clock's case and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in clock_aluminium-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CLOCK_ALUMINIUM_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CLOCK_ALUMINIUM_CASE_ASPECTS 12
#define CLOCK_ALUMINIUM_CASE_HXS 1
#define CLOCK_ALUMINIUM_CASE_BIN_SIZE 1330709u

static const struct room_case_bake CLOCK_ALUMINIUM_CASE[CLOCK_ALUMINIUM_CASE_ASPECTS * CLOCK_ALUMINIUM_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 162624u, 1296, 286, 0.31058328, 0.00000000, 0.70024053, 0.02579598 },
	{ 0.420000, 16.0000, 162624u, 132727u, 1293, 250, 0.31427725, 0.00000000, 0.69727488, 0.03110226 },
	{ 0.562500, 16.0000, 295351u, 111389u, 1283, 227, 0.32013970, 0.00000000, 0.69353900, 0.03716437 },
	{ 0.750000, 16.0000, 406740u, 115405u, 1271, 209, 0.32745377, 0.00000000, 0.68904694, 0.04459142 },
	{ 1.000000, 16.0000, 522145u, 101184u, 1268, 197, 0.33232044, 0.00000000, 0.68259669, 0.05441989 },
	{ 1.333000, 16.0000, 623329u, 104727u, 1219, 189, 0.34228723, 0.00000000, 0.66648936, 0.06699752 },
	{ 1.600000, 16.0000, 728056u, 98583u, 1172, 184, 0.34659091, 0.00000000, 0.64927686, 0.07603306 },
	{ 1.778000, 16.0000, 826639u, 100978u, 1171, 182, 0.34988599, 0.00000000, 0.64656701, 0.08198198 },
	{ 2.100000, 16.0000, 927617u, 102816u, 1171, 180, 0.35472807, 0.00000000, 0.64159726, 0.09259259 },
	{ 2.500000, 16.0000, 1030433u, 101820u, 1229, 177, 0.34658824, 0.00000000, 0.63576471, 0.10411765 },
	{ 3.000000, 16.0000, 1132253u, 99893u, 1222, 175, 0.35538117, 0.00000000, 0.62937220, 0.11768662 },
	{ 4.000000, 16.0000, 1232146u, 98563u, 1170, 173, 0.37827869, 0.00000000, 0.61803279, 0.14180328 },
};
