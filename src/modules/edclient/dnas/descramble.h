/*
 * DNAS2 kakin module (70) code scrambling: descrambles a region.
 */

#ifndef DNAS2_KAKIN_DESCRAMBLE_H
#define DNAS2_KAKIN_DESCRAMBLE_H

#include "dnas/dnas2_names.h"

int dnas2_kakin_descramble(void *start, void *end, void *base, int id, void *nexcl, void *excl);

#endif
