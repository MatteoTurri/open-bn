/*
 * DNAS2 content module (12): message decoding (dnas2_content_decode_message).
 */

#ifndef DNAS2_CONTENT_DECODE_H
#define DNAS2_CONTENT_DECODE_H

#include "dnas/dnas2_names.h"

int dnas2_content_decode_message(unsigned char *buf, unsigned int cap, unsigned int *lenp, unsigned char *src,
    unsigned int n, void *wrappedKeys, void *wrapKey);

#endif
