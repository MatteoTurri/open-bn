/*
 * DNAS2 auth module (11) table dispatcher dnas2_auth_scramble: runs a list of handlers packed
 * in the descriptor of `id`.
 */

#ifndef DNAS2_AUTH_SCRAMBLE_H
#define DNAS2_AUTH_SCRAMBLE_H

#include "dnas/dnas2_names.h"

int dnas2_auth_scramble(void *start, void *end, void *base, int id, void *nexcl, void *excl);

#endif
