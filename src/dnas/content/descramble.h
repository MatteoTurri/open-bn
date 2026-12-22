/*
 * DNAS2 content module (12): table dispatcher dnas2_content_descramble (same scheme as
 * auth/scramble.c).
 */

#ifndef DNAS2_CONTENT_DESCRAMBLE_H
#define DNAS2_CONTENT_DESCRAMBLE_H

#include "dnas/dnas2_names.h"

int dnas2_content_descramble(void *start, void *end, void *base, int id, void *nexcl, void *excl);

#endif
