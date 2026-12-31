/*
 * The drawing layer under ST: memory, screen parameters, fonts, strings, the mouse cursor, the bars of the profile.
 */

#ifndef STD_H
#define STD_H

#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Memory for a structure, in whole quadwords. */
#define STD_MALLOC(size) _stdMalloc(((size) + 15) / 16 * 16)

void *_stdMalloc(u_int size);
void _stdFree(void *p);
char *_stdStrdup(const char *s);

/* std.c */
void stdInit(void);
void stdTerminate(void);
void stdFlip(void);
void stdCountFrame(void);

/* The screen, in pixels, and the state of the frame being drawn. */
extern int stllFrameBuffer; /* base pointers of the buffers */
extern int stllFrameBuffer2;
extern int stllZBuffer;
extern int stllFrameCount;
extern int stllHalfOffset; /* 1 when the lines of this field are shifted by half a pixel */
extern int stllScreenWidth;
extern int stllScreenHeight;
extern int stllXOffset16; /* drawing offset, 1/16 pixel */
extern int stllYOffset16;
extern int stllBaseXOffset16; /* the same without the changes that the widgets make while they draw */
extern int stllBaseYOffset16;
extern int stllOddEven; /* 0 while a frame for the odd field is drawn, else 1 */

/* stdFont.c */

typedef struct {
	/* 0x0 */ u_char level; /* gray level; in a font how much of the pixel is covered, 255 for all of it */
	/* 0x1 */ u_char alpha;
} stdPixel; /* size = 0x2 */

/* An image with all the characters of a font, or all the mouse cursors. */
typedef struct {
	/* 0x00 */ int width;
	/* 0x04 */ int height;
	/* 0x08 */ stdPixel *image;
} stdFontImage; /* size = 0xC */

/* Where a character is in the image; 1/16 pixel. */
typedef struct {
	/* 0x00 */ int x;
	/* 0x04 */ int y;
	/* 0x08 */ int width;
	/* 0x0C */ int height;
	/* 0x10 */ int hasImage;
	/* 0x14 */ int leftSpace; /* around the image, to give all the digits the same width */
	/* 0x18 */ int rightSpace;
} stdCharGeometry; /* size = 0x1C */

#define STD_NUM_CHARS 256

extern stdFontImage stNormalFont;
extern stdFontImage stBoldFont;
extern stdCharGeometry aGeometryTable_Normal[STD_NUM_CHARS];
extern stdCharGeometry aGeometryTable_Bold[STD_NUM_CHARS];

void stdFont__Init(void);
void stdFont__Terminate(void);

/* The first byte of a Shift_JIS character of two bytes. */
#define STD_IS_SJIS_LEAD(c) (((c) >= 0x81 && (c) <= 0x9F) || ((c) >= 0xE0 && (c) <= 0xFC))

/* JIS X 0208: the characters are in 94 rows of 94, and their codes start at 0x2121. */
#define STD_JIS_ROW_SIZE 94
#define STD_JIS_FIRST_KANJI_ROW 15
#define STD_JIS_FIRST_LEVEL2_ROW 47

/* The parts of JIS X 0208. */
enum {
	stdJisInvalid, /* the code is not valid */
	stdJisSymbols, /* letters and symbols */
	stdJisLevel1,  /* the kanji used most */
	stdJisLevel2
};

#define STD_INVALID_CHAR (-34) /* in place of the number of a character, for a code that is not valid */

/* The limit of stdDrawChar and of stdDrawJChar, each on its own. */
#define STD_MAX_CHARS_PER_FRAME 1000

/* stdDrawString.c */
void stdDrawString__Init(void);
void stdDrawString__Terminate(void);
void stdDrawString__Flip(void);
void stdDrawString__DrawString(int x16, int y16, char *s);
void stdDrawString__SetColor(void);
void stdDrawString__SetFont(void);

/* stdMouseCursor.c */

/* The types of the mouse cursor, for stdMouseCursor__SetType. */
enum {
	stdCursorArrow,
	stdCursorWatch,
	stdCursorPointUp, /* a hand that points */
	stdCursorPointLeft,
	stdCursorGrab /* a hand that opens and closes */
};

void stdMouseCursor__Init(void);
void stdMouseCursor__Terminate(void);
void stdMouseCursor__Flip(void);

/* stdProfile.c: colored bars with the time that the parts of a frame take. */
void stdProfile__Init(void);
void stdProfile__Terminate(void);
void stdProfile__Begin(void);
void stdProfile__Start(int r, int g, int b, const char *name);
void stdProfile__Stop(void);
void stdProfile__Draw(void);
void stdProfile__SetHeight(int newHeight); /* of the bars from the bottom of the screen, in pixels */
int stdProfile__GetHeight(void);

/* What stdProfile__Draw shows. */
#define STD_PROFILE_USER_LOAD 1
#define STD_PROFILE_SYSTEM_LOAD 2
#define STD_PROFILE_BARS 4

void stdProfile__SetFlags(u_char newFlags); /* STD_PROFILE_* */
u_char stdProfile__GetFlags(void);

/* stdDrawChar.c: strings of the first 256 characters. */
enum {
	stdFontBold,
	stdFontNormal
};

void stdDrawChar__Init(void);
void stdDrawChar__Terminate(void);
void stdDrawChar__Flip(void);

/* Both take effect at the next stdDrawChar__Init, which prepares the packets of the characters. */
void stdDrawChar__SetColor(int r, int g, int b);
void stdDrawChar__SetFont(int newFont);
void stdDrawChar__DrawString(int x16, int y16, const char *s);
void stdDrawChar__GetCharInfo(int c, int *x16, int *y16, int *width16, int *height16, int *descent16);
void stdDrawChar__GetTextRect(int *x16, int *y16, int *width16, int *height16, const char *s);

#ifdef __cplusplus
}
#endif

#endif
