/* clock_mid_lampleft-case.h: made by clock_mid_lampleft.py with clock_mid_lampleft-case.bin -- do not edit, make again.
 * The clock's case and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in clock_mid_lampleft-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CLOCK_MID_LAMPLEFT_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CLOCK_MID_LAMPLEFT_CASE_ASPECTS 12
#define CLOCK_MID_LAMPLEFT_CASE_HXS 1
#define CLOCK_MID_LAMPLEFT_CASE_BIN_SIZE 842290u

static const struct room_case_bake CLOCK_MID_LAMPLEFT_CASE[CLOCK_MID_LAMPLEFT_CASE_ASPECTS * CLOCK_MID_LAMPLEFT_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 85808u, 1433, 344, 0.13710162, 0.00000000, 0.56794949, 0.03102733 },
	{ 0.420000, 16.0000, 85808u, 70263u, 1434, 275, 0.14247630, 0.00000000, 0.56723934, 0.03421249 },
	{ 0.562500, 16.0000, 156071u, 69406u, 1429, 243, 0.14959255, 0.00000000, 0.56548312, 0.03978389 },
	{ 0.750000, 16.0000, 225477u, 74223u, 1424, 223, 0.15817923, 0.00000000, 0.56330014, 0.04757841 },
	{ 1.000000, 16.0000, 299700u, 63647u, 1417, 208, 0.16988950, 0.00000000, 0.56132597, 0.05745856 },
	{ 1.333000, 16.0000, 363347u, 66773u, 1373, 196, 0.18936170, 0.00000000, 0.55452128, 0.06947891 },
	{ 1.600000, 16.0000, 430120u, 70538u, 1323, 192, 0.20454545, 0.00000000, 0.54622934, 0.07933884 },
	{ 1.778000, 16.0000, 500658u, 65841u, 1401, 192, 0.20065873, 0.00000000, 0.55561186, 0.08648649 },
	{ 2.100000, 16.0000, 566499u, 68936u, 1258, 187, 0.22831945, 0.00000000, 0.53650171, 0.09619342 },
	{ 2.500000, 16.0000, 635435u, 67242u, 1363, 187, 0.22376471, 0.00000000, 0.54447059, 0.11000000 },
	{ 3.000000, 16.0000, 702677u, 66542u, 1221, 204, 0.25695067, 0.00000000, 0.53071749, 0.13718897 },
	{ 4.000000, 16.0000, 769219u, 73071u, 1195, 212, 0.28135246, 0.00000000, 0.52622951, 0.17377049 },
};
