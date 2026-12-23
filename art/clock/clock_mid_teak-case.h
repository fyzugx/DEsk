/* clock_mid_teak-case.h: made by clock_mid_teak.py with clock_mid_teak-case.bin -- do not edit, make again.
 * The clock's case and its shadow, rendered through the room's camera for each
 * of these shapes of screen (width over height) and desks (half their
 * width, in room units): where its picture is in clock_mid_teak-case.bin (a PNG),
 * and where that goes in the frame of the room it was rendered in
 * (room_cam_plan_at; 0..1 from its top left). In rows of
 * CLOCK_MID_TEAK_CASE_ASPECTS shapes, a row to a desk; room_cases_paint in draw.c. */

#define CLOCK_MID_TEAK_CASE_ASPECTS 12
#define CLOCK_MID_TEAK_CASE_HXS 1
#define CLOCK_MID_TEAK_CASE_BIN_SIZE 1588529u

static const struct room_case_bake CLOCK_MID_TEAK_CASE[CLOCK_MID_TEAK_CASE_ASPECTS * CLOCK_MID_TEAK_CASE_HXS] = {
	{ 0.300000, 16.0000, 0u, 236379u, 1350, 293, 0.12958509, 0.00000000, 0.53547805, 0.02642735 },
	{ 0.420000, 16.0000, 236379u, 179963u, 1389, 255, 0.12322275, 0.00000000, 0.53465640, 0.03172431 },
	{ 0.562500, 16.0000, 416342u, 148418u, 1343, 231, 0.14289872, 0.00000000, 0.53376019, 0.03781925 },
	{ 0.750000, 16.0000, 564760u, 148591u, 1339, 215, 0.15220484, 0.00000000, 0.53314367, 0.04587156 },
	{ 1.000000, 16.0000, 713351u, 123678u, 1332, 201, 0.16353591, 0.00000000, 0.53149171, 0.05552486 },
	{ 1.333000, 16.0000, 837029u, 114884u, 1303, 193, 0.18218085, 0.00000000, 0.52872340, 0.06841546 },
	{ 1.600000, 16.0000, 951913u, 111689u, 1293, 189, 0.19111570, 0.00000000, 0.52505165, 0.07809917 },
	{ 1.778000, 16.0000, 1063602u, 109733u, 1411, 187, 0.17000253, 0.00000000, 0.52748923, 0.08423423 },
	{ 2.100000, 16.0000, 1173335u, 106610u, 1226, 185, 0.20676139, 0.00000000, 0.50710436, 0.09516461 },
	{ 2.500000, 16.0000, 1279945u, 102589u, 1236, 186, 0.21458824, 0.00000000, 0.50541176, 0.10941176 },
	{ 3.000000, 16.0000, 1382534u, 102734u, 1321, 194, 0.20852018, 0.00000000, 0.50470852, 0.13046402 },
	{ 4.000000, 16.0000, 1485268u, 103261u, 1217, 208, 0.25450820, 0.00000000, 0.50389344, 0.17049180 },
};
