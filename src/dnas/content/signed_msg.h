/*
 * DNAS2 content module (12): dnas2_content_make_answer, which answers the challenge of the server,
 * and its helpers.
 */

#ifndef DNAS2_CONTENT_SIGNED_MSG_H
#define DNAS2_CONTENT_SIGNED_MSG_H

#include "dnas/dnas2_names.h"

int dnas2_content_make_answer(unsigned char *blk, unsigned char *src, unsigned char *ctx, unsigned char *out,
    unsigned char *out16);

#endif
