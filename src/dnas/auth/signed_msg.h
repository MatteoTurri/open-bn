/*
 * DNAS2 auth module (11): dnas2_auth_make_answer, which answers the challenge of the server,
 * and its helpers.
 */

#ifndef DNAS2_AUTH_SIGNED_MSG_H
#define DNAS2_AUTH_SIGNED_MSG_H

#include "dnas/dnas2_names.h"

int dnas2_auth_make_answer(unsigned char *blk, unsigned char *src, unsigned char *ctx, unsigned char *out,
    unsigned char *out16);

#endif
