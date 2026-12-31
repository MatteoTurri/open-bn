/*
 * The images of the two fonts of the first 256 characters. The bytes are not in the repository.
 */

#include "std.h"

#define IMAGE_WIDTH 256
#define IMAGE_HEIGHT 128

static stdPixel normalImage[IMAGE_WIDTH * IMAGE_HEIGHT] = {
#include "../../../../assets/programs/bn_asap/normal_font.inc"
};

static stdPixel boldImage[IMAGE_WIDTH * IMAGE_HEIGHT] = {
#include "../../../../assets/programs/bn_asap/bold_font.inc"
};

stdFontImage stNormalFont = { IMAGE_WIDTH, IMAGE_HEIGHT, normalImage };
stdFontImage stBoldFont = { IMAGE_WIDTH, IMAGE_HEIGHT, boldImage };
