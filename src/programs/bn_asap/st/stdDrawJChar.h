/*
 * Strings of characters of the Japanese font.
 */

#ifndef STDDRAWJCHAR_H
#define STDDRAWJCHAR_H

#include <sys/types.h>

extern u_char stdFontDataJ[]; /* the font */

void stdDrawJChar__Init(void);
void stdDrawJChar__Terminate(void);
void stdDrawJChar__Flip(void);
void stdDrawJChar__DrawString(int x16, int y16, char *s);
void stdDrawJChar__GetCharInfo(int code, int *width16, int *height16);

#endif
