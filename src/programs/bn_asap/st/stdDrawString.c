/*
 * Strings that mix the characters of stdDrawChar with the Shift_JIS ones of stdDrawJChar.
 */

#include <string.h>
#include "std.h"
#include "stdDrawJChar.h"

/* The runs of characters of a string that one font draws. */
enum {
	NO_RUN = -1,
	ONE_BYTE_RUN, /* stdDrawChar */
	TWO_BYTE_RUN  /* stdDrawJChar */
};

static int charHeight; /* 1/16 pixel, like the other two */
static int jCharWidth;
static int jCharHeight;

void stdDrawString__Init(void)
{
	int unused;

	stdDrawChar__Init();
	stdDrawChar__GetCharInfo('M', &unused, &unused, &unused, &charHeight, &unused);
	stdDrawJChar__Init();
	stdDrawJChar__GetCharInfo(0, &jCharWidth, &jCharHeight);
}

void stdDrawString__Terminate(void)
{
	stdDrawChar__Terminate();
	stdDrawJChar__Terminate();
}

void stdDrawString__Flip(void)
{
	stdDrawChar__Flip();
	stdDrawJChar__Flip();
}

/* Each run is ended in place while it is drawn. */
void stdDrawString__DrawString(int x16, int y16, char *s)
{
	int x;
	int run = NO_RUN;
	int left, top, width = 0, height;
	int length, start, i;
	char saved;

	if (s == NULL)
		return;

	length = strlen(s);
	x = x16;
	start = 0;
	for (i = 0; i < length; i++) {
		u_char c = s[i];

		if (!STD_IS_SJIS_LEAD(c)) {
			if (run != ONE_BYTE_RUN) {
				if (run == TWO_BYTE_RUN) {
					saved = s[i];
					s[i] = '\0';
					stdDrawJChar__DrawString(x, y16 - jCharHeight, &s[start]);
					s[i] = saved;
				}
				run = ONE_BYTE_RUN;
				x += (i - start) * (jCharWidth >> 1);
				start = i;
			}
		} else {
			if (run != TWO_BYTE_RUN) {
				if (run == ONE_BYTE_RUN) {
					saved = s[i];
					s[i] = '\0';
					stdDrawChar__GetTextRect(&left, &top, &width, &height, &s[start]);
					stdDrawChar__DrawString(x, y16 - charHeight, &s[start]);
					s[i] = saved;
				}
				run = TWO_BYTE_RUN;
				x += width;
				start = i;
			}
			i++;
		}
	}

	switch (run) {
	case ONE_BYTE_RUN:
		if (start < i)
			stdDrawChar__DrawString(x, y16 - charHeight, &s[start]);
		break;
	case TWO_BYTE_RUN:
		if (start < i)
			stdDrawJChar__DrawString(x, y16 - jCharHeight, &s[start]);
		break;
	}
}

void stdDrawString__SetColor(void)
{}

void stdDrawString__SetFont(void)
{}
