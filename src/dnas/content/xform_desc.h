/*
 * DNAS2 content module (12) transform descriptor: reduce each 4-bit nibble of id modulo 8; the top
 * nibble (the round count) defaults to 5 when its low three bits are zero.
 */

#ifndef DNAS2_CONTENT_XFORM_DESC_H
#define DNAS2_CONTENT_XFORM_DESC_H

#include "dnas/dnas2_names.h"

int dnas2_content_xform_desc(int id);

#endif
