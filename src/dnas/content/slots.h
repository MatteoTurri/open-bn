/*
 * DNAS2 content module (12): protected key-slot decoders and their encrypted tables.
 */

#ifndef DNAS2_CONTENT_SLOTS_H
#define DNAS2_CONTENT_SLOTS_H

#include "dnas/dnas2_names.h"

int dnas2_content_decode_slot3(unsigned char *out, unsigned char *blob, unsigned int pos, unsigned int size);
int dnas2_content_decode_slot2(unsigned char *out, unsigned char *blob, unsigned int pos, unsigned int size);
int dnas2_content_decode_slot4(unsigned char *out, unsigned char *blob, unsigned int pos, unsigned int size);
int dnas2_content_decode_slot5(unsigned char *out, unsigned char *blob, unsigned int pos, unsigned int size);
int dnas2_content_slot_status_ptr(unsigned char **out, unsigned char *base, unsigned int len, unsigned int used);

#endif
