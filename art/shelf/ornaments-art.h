/* Made by art/shelf/cut.py from what art/shelf/ornaments.py rendered: the lower board's ornaments
 * (plant, frame, hourglass): picture size, foot middle (px), foot width (px), foot width (room units). */
struct orn_art { int w, h; double foot[2], foot_px, foot_units; };
static const struct orn_art ORN_ART[3] = {
	{ 640, 640, { 320.00, 501.58 }, 375.98, 4.600 },   /* plant */
	{ 640, 640, { 320.00, 501.58 }, 395.06, 4.000 },   /* frame */
	{ 640, 640, { 320.00, 501.58 }, 249.00, 2.600 },   /* hourglass */
};
static const double ORN_PHOTO[4][2] = { { 204.83, 259.71 }, { 412.17, 278.44 }, { 421.09, 468.56 }, { 213.74, 449.83 } };   /* the frame's photo: top left, right, bottom right, left */
