/* ================================================================
 * The desk mat's leather case, in the drawer (after PR #72, DaeTheDruid).
 *
 * A long rolled case standing back into the drawer, most of it under the desk's front
 * edge, with the mat's cloth showing at its open end. Pressed, the mat comes out of it and
 * is unrolled over the desk -- a green one, the first time, if none has been chosen --
 * and pressed again, the mat is rolled up and put away in it, kept as it was for the next
 * time; the case then lies flat and empty while the mat is out. Like the screwdriver, it
 * cannot be carried out of the drawer. Whether the mat is out is kept in shell.conf
 * (desk_mat_out); the rolling is the mat's own (wm.c mat_lay).
 * ================================================================ */

#include "thing.h"
#include "desk.h"
#include "i18n.h"

#include <stdio.h>

extern const struct desk_thing desk_thing_matcase;

static cairo_surface_t *mc_lying(double ppu, double turn, double *ax, double *ay)
{
	float cloth[3];
	bool out = desk_mat_case_state(cloth);
	return desk_mat_case_lying(ppu, turn, out, cloth, 67u, ax, ay);
}

static void mc_drawer_item(struct desk_drawer_item *it)
{
	float cloth[3];
	bool out = desk_mat_case_state(cloth);
	it->look = DESK_LOOK_THING;
	it->lying = mc_lying;
	/* rolled, it stands as high as a roll; empty, it lies flat */
	it->thick = out ? 0.12 : 0.95;
	it->tuck = true;
	snprintf(it->name, sizeof it->name, "%s", TR("Desk mat"));
	it->seed = 67;
}

static bool mc_in_drawer(const struct desk_server *server)
{
	(void)server;
	return true;   /* it stays: what comes out of it is the mat */
}

static void mc_take_out(struct desk_server *server)
{
	desk_mat_case_press(server);
}

const struct desk_thing desk_thing_matcase = {
	.name = "mat case",
	.drawer_word = "mat_case",
	.drawer_item = mc_drawer_item,
	.in_drawer = mc_in_drawer,
	.take_out = mc_take_out,
};
