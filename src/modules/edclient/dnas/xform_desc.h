/*
 * DNAS2 kakin module (70) code scrambling: the descriptor of a region, the list of its transforms.
 */

#ifndef DNAS2_KAKIN_XFORM_DESC_H
#define DNAS2_KAKIN_XFORM_DESC_H

#include "dnas/dnas2_names.h"

/* The descriptor: the number of transforms in the top 4 bits, and their indices in the 4-bit fields from bit 0 up. */
#define DNAS2_DESC_COUNT(desc) ((int)((unsigned int)(desc) >> 28))
#define DNAS2_DESC_INDEX(desc, i) (((desc) >> ((i) * 4)) & 0xF)

#define DNAS2_DESC_MAX_COUNT 7
#define DNAS2_NUM_TRANSFORMS 8

int dnas2_kakin_xform_desc(int id);

#endif
