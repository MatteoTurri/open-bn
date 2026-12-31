/*
 * The two fonts of the first 256 characters: their images, and where each character is.
 */

#include "std.h"

#define FIRST_IMAGE 33 /* '!' */
#define LAST_IMAGE 126 /* '~' */
#define LINE_HEIGHT 17
#define DEFAULT_WIDTH16 (10 << 4) /* of the characters without an image, and of the digits */

stdCharGeometry aGeometryTable_Normal[STD_NUM_CHARS];
stdCharGeometry aGeometryTable_Bold[STD_NUM_CHARS];

static void MakeGeometry(stdFontImage *font, stdCharGeometry *geometry, int lineHeight, int defaultWidth16);

void stdFont__Init(void)
{
	MakeGeometry(&stBoldFont, aGeometryTable_Bold, LINE_HEIGHT, DEFAULT_WIDTH16);
	MakeGeometry(&stNormalFont, aGeometryTable_Normal, LINE_HEIGHT, DEFAULT_WIDTH16);
}

void stdFont__Terminate(void)
{}

/* The characters are in order in the image, in lines of lineHeight pixels, with empty columns between them. */
static void MakeGeometry(stdFontImage *font, stdCharGeometry *geometry, int lineHeight, int defaultWidth16)
{
	int width = font->width;
	int stride = width;
	int cell = lineHeight;
	stdPixel *image;
	stdPixel *p;
	int top;
	int c, x, y;

	for (c = 0; c < FIRST_IMAGE; c++) {
		geometry->hasImage = 0;
		geometry->height = 0;
		geometry->width = defaultWidth16;
		geometry->leftSpace = 0;
		geometry->rightSpace = 0;
		geometry++;
	}

	top = 0;
	image = font->image;
	for (y = 0; c <= LAST_IMAGE && y * lineHeight < width; y++) {
		p = image;
		x = 0;
		for (;;) {
			int half = 0;
			int left, w;
			int i;

			for (left = 0; x + left < width; left++) {
				int n = 0;

				for (i = 0; i < lineHeight; i++) {
					n += (p + i * stride)[left].level != 0;
				}
				if (n != 0)
					break;
			}
			if (x + left >= width)
				break;
			for (w = 0; x + left + w < width; w++) {
				int n = 0;

				for (i = 0; i < lineHeight; i++) {
					n += (p + i * stride + left)[w].level != 0;
				}
				if (n == 0)
					break;
			}

			if (c >= '0' && c <= '9') {
				geometry->leftSpace = geometry->rightSpace = (defaultWidth16 - w * 16) >> 1;
				if (geometry->leftSpace & 0xF) {
					geometry->leftSpace -= 8;
					half = 1;
				}
			} else {
				geometry->leftSpace = 0;
				geometry->rightSpace = 0;
			}
			geometry->hasImage = 1;
			geometry->x = (x + left) * 16;
			geometry->y = top * 16;
			geometry->width = w * 16;
			if (half)
				geometry->width += 8;
			geometry->height = lineHeight * 16;
			x += left + w;
			p += left + w;
			geometry++;
			c++;
		}
		image += cell * stride;
		top += lineHeight;
	}
}
