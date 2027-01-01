// The images

#if defined _yumeria_image_included
	#endinput
#endif
#define _yumeria_image_included

/* @files 1 */

const PART_MAX = 4; // of a picture as wide as the screen

/* @line 9 */
stock load_texture(url[])
{
	imgDecStart(url, 0, 0, -1, 100, 0);
	wait_image_decode();
	return imgTexID();
}

// For cut_texture
/* @line 21 */
stock load_image(url[])
{
	imgDecStart(url, 0, 0, -1, 100, 1);
	wait_image_decode();
}

// A part of the last image
/* @line 31 */
stock cut_texture(x, y, w, h)
{
	new texture;
	imgTrimStart(x, y, w, h);
	if(wait_image_trim() == IMG_DONE) {
		texture = imgTexID();
	}
	return texture;
}
