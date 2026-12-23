/* console_mida-case.h: made by console_mida.py with console_mida-case.bin -- do not edit, make again.
 * The Control Panel, stowed, and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in console_mida-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CONSOLE_MIDA_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CONSOLE_MIDA_CASE_ASPECTS 12
#define CONSOLE_MIDA_CASE_HXS 1
#define CONSOLE_MIDA_CASE_BIN_SIZE 2575933u

static const struct room_case_bake CONSOLE_MIDA_CASE[CONSOLE_MIDA_CASE_ASPECTS * CONSOLE_MIDA_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 321466u, 1717, 433, 0.22399278, 0.00000000, 0.74022850, 0.03905475 },
	{ 0.420000, 16.0000, 321466u, 269760u, 1709, 348, 0.23015403, 0.00000000, 0.73637441, 0.04329435 },
	{ 0.562500, 16.0000, 591226u, 237911u, 1666, 269, 0.24738068, 0.00000000, 0.73224680, 0.04404060 },
	{ 0.750000, 16.0000, 829137u, 221751u, 1606, 230, 0.26998578, 0.00000000, 0.72688478, 0.04907190 },
	{ 1.000000, 16.0000, 1050888u, 210619u, 1578, 206, 0.28425414, 0.00000000, 0.72016575, 0.05690608 },
	{ 1.333000, 16.0000, 1261507u, 197573u, 1492, 181, 0.31409574, 0.00000000, 0.71090426, 0.06416164 },
	{ 1.600000, 16.0000, 1459080u, 194166u, 1436, 181, 0.33264463, 0.00000000, 0.70351240, 0.07479339 },
	{ 1.778000, 16.0000, 1653246u, 190837u, 1475, 187, 0.32607043, 0.00000000, 0.69977198, 0.08423423 },
	{ 2.100000, 16.0000, 1844083u, 189668u, 1419, 190, 0.34100931, 0.00000000, 0.68863302, 0.09773663 },
	{ 2.500000, 16.0000, 2033751u, 183517u, 1385, 181, 0.34470588, 0.00000000, 0.67058824, 0.10647059 },
	{ 3.000000, 16.0000, 2217268u, 180070u, 1223, 167, 0.37982063, 0.00000000, 0.65403587, 0.11230666 },
	{ 4.000000, 16.0000, 2397338u, 178595u, 1380, 174, 0.35737705, 0.00000000, 0.64016393, 0.14262295 },
};
