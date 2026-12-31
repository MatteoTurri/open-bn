/*
 * The image of the mouse cursors. The bytes are not in the repository.
 */

#include "stdMouseCursor.h"

#define IMAGE_WIDTH 256
#define IMAGE_HEIGHT 64

static stdPixel image[IMAGE_WIDTH * IMAGE_HEIGHT] = {
#include "../../../../assets/programs/bn_asap/mouse_cursors.inc"
};

stdFontImage stMouseCursorImage = { IMAGE_WIDTH, IMAGE_HEIGHT, image };
