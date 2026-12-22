/*
 * DNAS2 auth module (11) transform descriptor: reduce each 4-bit nibble of id modulo 8; the top
 * nibble (the round count) defaults to 5 when its low three bits are zero.
 */

#ifndef DNAS2_AUTH_XFORM_DESC_H
#define DNAS2_AUTH_XFORM_DESC_H

#include "dnas/dnas2_names.h"

int dnas2_auth_xform_desc(int id);

#endif
