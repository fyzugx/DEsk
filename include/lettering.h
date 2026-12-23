/* A draftsman's lettering (src/lettering.c): capitals, figures and marks as a pen draws them on a drawing,
 * single strokes, a little different every time a letter is made (2026-12-14). */
#ifndef DESK_LETTERING_H
#define DESK_LETTERING_H

#include <cairo.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* whether it has a letter for c (a character) */
bool desk_letter_has(uint32_t c);

/* How far across the first n bytes of s go, lettered at size (as a face's size: its capitals some 0.7 of
 * it), each letter spacing further on besides. With cr, drawn on it: the line's foot at y, from x, the pen
 * pen across, in cr's source as it is (its colour and alpha), as seed has them -- the same seed, the same
 * letters; the next run of the line its own seed (the letters are not all made alike). */
double desk_letter_run(cairo_t *cr, const char *s, size_t n, double x, double y, double size, double spacing,
	double pen, unsigned seed);

#endif
