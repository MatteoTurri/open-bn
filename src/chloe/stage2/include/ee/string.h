/* The string functions of the EE programs. */

#ifndef _STRING_H
#define _STRING_H

#include <stddef.h>

void *memcpy(void *dst, const void *src, size_t n);
void *memset(void *dst, int c, size_t n);
int strcmp(const char *a, const char *b);
char *strncpy(char *dst, const char *src, size_t n);

#endif /* _STRING_H */
