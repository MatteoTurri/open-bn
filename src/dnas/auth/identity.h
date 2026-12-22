/*
 * DNAS2 auth module (11) protected functions: identity block reader, key-slot handling and
 * PFS file helpers.
 */

#ifndef DNAS2_AUTH_IDENTITY_H
#define DNAS2_AUTH_IDENTITY_H

#include "dnas/dnas2_names.h"

int dnas2_auth_check_record(void);
int dnas2_auth_read_record_id(unsigned char *out);
int dnas2_auth_read_password(void *password);
int dnas2_auth_answer_challenge(void *blk, void *src, void *ctx, void *out, void *out16);
int dnas2_auth_make_identity(void *arg, unsigned char *out);
int dnas2_auth_has_access_flag(void);
int dnas2_auth_open(unsigned char *blk);
int dnas2_auth_save_registration(void *rec, void *password);
int dnas2_auth_write_password(void *password);
int dnas2_auth_close(void);

#endif
