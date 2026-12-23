/* The blueprint (desk-blueprint, src/blueprint.c): sheets of blueprint
 * paper laid over the desk, not a sheet of the desk's own paper. It does
 * not fold, turn a corner, open out or get screwed up; it is put down over
 * the middle of the desk, as big as the desk takes it, and its own picture
 * has its shadows and its sheets' tabs. */
#include "thing.h"

#include <string.h>

static bool blueprint_claims(const struct desk_toplevel *view)
{
	const char *id = view_program_id(view);
	return id && !strcmp(id, "desk-blueprint");
}

static void blueprint_first_size(const struct wlr_box *screen, int *w, int *h)
{
	/* the sheet's shape (1360 by 836), as big as goes with a margin of desk */
	double s = (double)screen->width * 0.96 / 1360.0;
	if (836.0 * s > screen->height * 0.95) {
		s = screen->height * 0.95 / 836.0;
	}
	*w = (int)(1360.0 * s);
	*h = (int)(836.0 * s);
}

/* over the middle of the desk */
static void blueprint_place(struct desk_toplevel *view)
{
	struct wlr_scene_tree *tree = view_tree(view);
	if (!tree || view_w(view) <= 0) {
		return;
	}
	struct wlr_box wa = work_area(view_server(view));
	int x = wa.x + (wa.width - view_w(view)) / 2;
	int y = wa.y + (wa.height - view_h(view)) / 2;
	wlr_scene_node_set_position(&tree->node, x > wa.x ? x : wa.x, y > wa.y ? y : wa.y);
	view_send_position(view);
}

static void blueprint_paint(cairo_t *cr, struct desk_toplevel *view, double x, double y, double w,
	double h, const char *title, bool focused, bool resting)
{
	(void)cr;
	(void)view;
	(void)x;
	(void)y;
	(void)w;
	(void)h;
	(void)title;
	(void)focused;
	(void)resting;
}

const struct desk_thing desk_thing_blueprint = {
	.name = "blueprint",
	.claims = blueprint_claims,
	.no = THING_NO_FOLD | THING_NO_OPEN_OUT | THING_NO_HALF | THING_NO_CORNER | THING_NO_CRUMPLE
		| THING_NO_CREASES | THING_NO_SHADOW,
	/* its own frame, whatever it says: the sheet's edge is in its picture */
	.frame_always = true,
	.pad = 0,
	.first_size = blueprint_first_size,
	.put_down = blueprint_place,
	.paint = blueprint_paint,
};
