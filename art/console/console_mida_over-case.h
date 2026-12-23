/* console_mida_over-case.h: made by console_mida_over.py with console_mida_over-case.bin -- do not edit, make again.
 * The Control Panel, stowed, and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in console_mida_over-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CONSOLE_MIDA_OVER_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CONSOLE_MIDA_OVER_CASE_ASPECTS 12
#define CONSOLE_MIDA_OVER_CASE_HXS 1
#define CONSOLE_MIDA_OVER_CASE_BIN_SIZE 2007701u

static const struct room_case_bake CONSOLE_MIDA_OVER_CASE[CONSOLE_MIDA_OVER_CASE_ASPECTS * CONSOLE_MIDA_OVER_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 222667u, 1670, 434, 0.37251954, 0.00000000, 0.87462417, 0.03914494 },
	{ 0.420000, 16.0000, 222667u, 189800u, 1667, 348, 0.37500000, 0.00000000, 0.86877962, 0.04329435 },
	{ 0.562500, 16.0000, 412467u, 169165u, 1662, 271, 0.37834692, 0.00000000, 0.86204889, 0.04436804 },
	{ 0.750000, 16.0000, 581632u, 163481u, 1650, 224, 0.38406828, 0.00000000, 0.85348506, 0.04779176 },
	{ 1.000000, 16.0000, 745113u, 163716u, 1636, 197, 0.39088398, 0.00000000, 0.84281768, 0.05441989 },
	{ 1.333000, 16.0000, 908829u, 158845u, 1547, 183, 0.41755319, 0.00000000, 0.82898936, 0.06487061 },
	{ 1.600000, 16.0000, 1067674u, 158944u, 1490, 195, 0.43285124, 0.00000000, 0.81766529, 0.08057851 },
	{ 1.778000, 16.0000, 1226618u, 159779u, 1523, 174, 0.42538637, 0.00000000, 0.81124905, 0.07837838 },
	{ 2.100000, 16.0000, 1386397u, 159628u, 1422, 176, 0.44316512, 0.00000000, 0.79152376, 0.09053498 },
	{ 2.500000, 16.0000, 1546025u, 156171u, 1344, 168, 0.45247059, 0.00000000, 0.76870588, 0.09882353 },
	{ 3.000000, 16.0000, 1702196u, 153893u, 1236, 159, 0.46748879, 0.00000000, 0.74461883, 0.10692670 },
	{ 4.000000, 16.0000, 1856089u, 151612u, 1324, 169, 0.45266393, 0.00000000, 0.72397541, 0.13852459 },
};
