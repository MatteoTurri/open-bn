/*
 * DNAS2 auth module (11) SHA-1: state setup, compression, one-shot and streaming digests.
 */

#ifndef DNAS2_AUTH_SHA1_H
#define DNAS2_AUTH_SHA1_H

#include "dnas/dnas2_names.h"

void dnas2_auth_sha1(unsigned char *data, int len, unsigned char *out);

#endif
