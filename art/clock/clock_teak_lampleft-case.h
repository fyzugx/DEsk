/* clock_teak_lampleft-case.h: made by clock_teak_lampleft.py with clock_teak_lampleft-case.bin -- do not edit, make again.
 * The clock's case and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in clock_teak_lampleft-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CLOCK_TEAK_LAMPLEFT_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CLOCK_TEAK_LAMPLEFT_CASE_ASPECTS 12
#define CLOCK_TEAK_LAMPLEFT_CASE_HXS 1
#define CLOCK_TEAK_LAMPLEFT_CASE_BIN_SIZE 1235118u

static const struct room_case_bake CLOCK_TEAK_LAMPLEFT_CASE[CLOCK_TEAK_LAMPLEFT_CASE_ASPECTS * CLOCK_TEAK_LAMPLEFT_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 180612u, 1320, 293, 0.30366807, 0.00000000, 0.70054119, 0.02642735 },
	{ 0.420000, 16.0000, 180612u, 138349u, 1320, 255, 0.30627962, 0.00000000, 0.69727488, 0.03172431 },
	{ 0.562500, 16.0000, 318961u, 112070u, 1315, 231, 0.31111758, 0.00000000, 0.69383003, 0.03781925 },
	{ 0.750000, 16.0000, 431031u, 115923u, 1309, 214, 0.31721195, 0.00000000, 0.68961593, 0.04565820 },
	{ 1.000000, 16.0000, 546954u, 95896u, 1289, 200, 0.32845304, 0.00000000, 0.68453039, 0.05524862 },
	{ 1.333000, 16.0000, 642850u, 89053u, 1240, 191, 0.34840426, 0.00000000, 0.67819149, 0.06770649 },
	{ 1.600000, 16.0000, 731903u, 85709u, 1208, 187, 0.36079545, 0.00000000, 0.67277893, 0.07727273 },
	{ 1.778000, 16.0000, 817612u, 83990u, 1239, 185, 0.35571320, 0.00000000, 0.66962250, 0.08333333 },
	{ 2.100000, 16.0000, 901602u, 84818u, 1149, 185, 0.38265556, 0.00000000, 0.66413523, 0.09516461 },
	{ 2.500000, 16.0000, 986420u, 82951u, 1147, 186, 0.38800000, 0.00000000, 0.65788235, 0.10941176 },
	{ 3.000000, 16.0000, 1069371u, 81742u, 1145, 191, 0.39349776, 0.00000000, 0.65022422, 0.12844654 },
	{ 4.000000, 16.0000, 1151113u, 84005u, 1146, 210, 0.40266393, 0.00000000, 0.63750000, 0.17213115 },
};
