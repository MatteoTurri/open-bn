/*
 * DNAS2 auth module (11): table dispatcher dnas2_auth_descramble (same scheme as
 * auth/scramble.c).
 */

#ifndef DNAS2_AUTH_DESCRAMBLE_H
#define DNAS2_AUTH_DESCRAMBLE_H

#include "dnas/dnas2_names.h"

int dnas2_auth_descramble(void *start, void *end, void *base, int id, void *nexcl, void *excl);

#endif
