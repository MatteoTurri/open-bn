/*
 * The values of the resources that stLabel and the other widgets with a string share.
 */

#ifndef STLABEL_H
#define STLABEL_H

/* stNgeometryDecidePolicy. */
enum {
	stGeometryFromLabel, /* the widget takes the size of the string */
	stGeometryFromWidget /* the string is aligned in the size of the widget */
};

/* stNalignment and stNverticalAlignment. */
enum {
	stAlignmentLeft,
	stAlignmentCenter,
	stAlignmentRight,
	stAlignmentTop,
	stAlignmentBottom
};

#endif
