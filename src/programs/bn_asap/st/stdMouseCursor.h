/*
 * The mouse cursor.
 */

#ifndef STDMOUSECURSOR_H
#define STDMOUSECURSOR_H

#include "std.h"

typedef struct stdMouseCursor stdMouseCursor;

extern stdFontImage stMouseCursorImage; /* all the shapes */

void stdMouseCursor__GetInfo(int *a, int *b, int *c, int *d);
stdMouseCursor *stdMouseCursor__Create(void);
void stdMouseCursor__Destroy(stdMouseCursor *cursor);
void stdMouseCursor__Draw(stdMouseCursor *cursor, int x16, int y16);
void stdMouseCursor__SetType(stdMouseCursor *cursor, int type); /* stdCursor* */
int stdMouseCursor__GetType(stdMouseCursor *cursor);

#endif
