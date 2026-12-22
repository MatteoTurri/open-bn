/*
 * DNAS2 content module (12): one-time initialization and derivation of the session keys.
 */

#ifndef DNAS2_CONTENT_RECORDS_H
#define DNAS2_CONTENT_RECORDS_H

#include "dnas/dnas2_names.h"

int dnas2_content_check_record_entry(void);
int dnas2_content_read_record_id_entry(void *p);
int dnas2_content_derive_console_key(unsigned char *out);
int dnas2_content_derive_seed_key(unsigned char *blk, unsigned char *out);
int dnas2_content_has_access_flag_entry(void);
int dnas2_content_init(void);

#endif
