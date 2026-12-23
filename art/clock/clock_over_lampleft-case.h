/* clock_over_lampleft-case.h: made by clock_over_lampleft.py with clock_over_lampleft-case.bin -- do not edit, make again.
 * The clock's case and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in clock_over_lampleft-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CLOCK_OVER_LAMPLEFT_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CLOCK_OVER_LAMPLEFT_CASE_ASPECTS 12
#define CLOCK_OVER_LAMPLEFT_CASE_HXS 1
#define CLOCK_OVER_LAMPLEFT_CASE_BIN_SIZE 772603u

static const struct room_case_bake CLOCK_OVER_LAMPLEFT_CASE[CLOCK_OVER_LAMPLEFT_CASE_ASPECTS * CLOCK_OVER_LAMPLEFT_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 87917u, 1495, 327, 0.41401082, 0.00000000, 0.86349970, 0.02949400 },
	{ 0.420000, 16.0000, 87917u, 70944u, 1502, 269, 0.41498815, 0.00000000, 0.85989336, 0.03346604 },
	{ 0.562500, 16.0000, 158861u, 64252u, 1488, 242, 0.41734575, 0.00000000, 0.85040745, 0.03962017 },
	{ 0.750000, 16.0000, 223113u, 68243u, 1471, 225, 0.42019915, 0.00000000, 0.83869132, 0.04800512 },
	{ 1.000000, 16.0000, 291356u, 60278u, 1455, 212, 0.42624309, 0.00000000, 0.82817680, 0.05856354 },
	{ 1.333000, 16.0000, 351634u, 59522u, 1377, 200, 0.43882979, 0.00000000, 0.80505319, 0.07089685 },
	{ 1.600000, 16.0000, 411156u, 60382u, 1347, 196, 0.45015496, 0.00000000, 0.79803719, 0.08099174 },
	{ 1.778000, 16.0000, 471538u, 60654u, 1489, 194, 0.42944008, 0.00000000, 0.80668862, 0.08738739 },
	{ 2.100000, 16.0000, 532192u, 59522u, 1262, 193, 0.46423322, 0.00000000, 0.77339539, 0.09927984 },
	{ 2.500000, 16.0000, 591714u, 60641u, 1337, 197, 0.46658824, 0.00000000, 0.78117647, 0.11588235 },
	{ 3.000000, 16.0000, 652355u, 58632u, 1301, 211, 0.47690583, 0.00000000, 0.76860987, 0.14189644 },
	{ 4.000000, 16.0000, 710987u, 61616u, 1216, 223, 0.47950820, 0.00000000, 0.72868852, 0.18278689 },
};
