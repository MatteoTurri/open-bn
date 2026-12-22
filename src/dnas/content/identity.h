/*
 * DNAS2 content module (12) protected functions: identity block reader, key-slot handling and
 * PFS file helpers; counterparts of the auth functions in auth/identity.c.
 */

#ifndef DNAS2_CONTENT_IDENTITY_H
#define DNAS2_CONTENT_IDENTITY_H

#include "dnas/dnas2_names.h"

extern int dnas2_content_opened;  /* 1 while the module is open */

int dnas2_content_check_record(void);
int dnas2_content_read_record_id(unsigned char *out);
int dnas2_content_has_access_flag(void);
int dnas2_content_read_data_file(const char *name, char *buf, unsigned int maxlen, int *outlen);
int dnas2_content_close(void);

#endif
