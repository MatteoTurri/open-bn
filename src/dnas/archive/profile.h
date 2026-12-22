/*
 * DNAS2 archive module (65) profile loader and record reader: loads the protected profile, opens the session and
 * delivers decrypted record data to the caller.
 */

#ifndef DNAS2_ARCHIVE_PROFILE_H
#define DNAS2_ARCHIVE_PROFILE_H

#include "dnas/dnas2_names.h"

int dnas2_archive_profile_close(void);
int dnas2_archive_profile_stream_length(void);
int dnas2_archive_profile_load(unsigned char *inbuf, unsigned int inbufLen, unsigned char *hdr, void *hdrArg, int fd,
    const char *vendor, const char *title, const char *subtitle, int usepfs);
int dnas2_archive_profile_open(void);
int dnas2_archive_profile_read(void *buf, unsigned int n);

#endif
