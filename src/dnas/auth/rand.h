/*
 * DNAS2 auth module (11) random byte helpers: each byte is (double)rand() / 2^31 * 256.
 */

#ifndef DNAS2_AUTH_RAND_H
#define DNAS2_AUTH_RAND_H

#include "dnas/dnas2_names.h"

int dnas2_auth_rand_seed(void);

#endif
