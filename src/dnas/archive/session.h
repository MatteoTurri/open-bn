/*
 * DNAS2 archive module (65) session stream: receives the protected content records from the host,
 * decrypts and verifies them, and delivers the stream encrypted again for the console.
 */

#ifndef DNAS2_ARCHIVE_SESSION_H
#define DNAS2_ARCHIVE_SESSION_H

#include "dnas/dnas2_names.h"

int dnas2_archive_session_stream_length(void);
int dnas2_archive_session_open(unsigned char *vendor, unsigned char *title, unsigned char *subtitle,
    unsigned int *streamLen, int (*io)(void *, int));
int dnas2_archive_session_read(unsigned char *out, unsigned int n);

#endif
