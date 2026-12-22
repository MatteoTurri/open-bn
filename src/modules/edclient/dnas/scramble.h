/*
 * DNAS2 kakin module (70) code scrambling: scrambles a region.
 */

#ifndef DNAS2_KAKIN_SCRAMBLE_H
#define DNAS2_KAKIN_SCRAMBLE_H

#include "dnas/dnas2_names.h"

int dnas2_kakin_scramble(void *start, void *end, void *base, int id, void *nexcl, void *excl);

#endif
