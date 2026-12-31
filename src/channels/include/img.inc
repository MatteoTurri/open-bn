/*
 * The images: decoding, trimming, and the textures they end in.
 */

// Results of imgDecSync and imgTrimSync, given once: then IMG_FAILED
const IMG_BUSY = 0;    // decoding
const IMG_DONE = 1;    // the texture is ready
const IMG_FAILED = -1;

// Textures of imgGetResource (/opt0/bn/data/tex); 3, 4 and 15 are empty
const RES_HTTPS = 0;
const RES_DOT = 1;
const RES_GRID = 2;
const RES_SPIN = 5;
const RES_BTN_R = 6; // circle
const RES_BTN_D = 7; // cross
const RES_BTN_U = 8; // triangle
const RES_BTN_L = 9; // square
const RES_FOCUS = 10;
const RES_BAR1 = 11;
const RES_BAR2 = 12;
const RES_BAR3 = 13;
const RES_RADIO = 14;
const RES_EDITBOX = 16;
const RES_BUSY = 17;
const RES_BIFF = 18;
const RES_SCRBAR1 = 19;
const RES_SCRBAR2 = 20;
const RES_SCRBAR3 = 21;
const RES_WINDOW1 = 22;
const RES_CHECK0 = 23;
const RES_CHECK1 = 24;
const RES_BTN_L1 = 25;
const RES_BTN_R1 = 26;
const RES_PSBBLOGO = 27;
const RES_BUTTON0 = 28;
const RES_BUTTON1 = 29;

// image_mode of imgDecStart, -1 for the one of the file
const PSMCT32 = 0;
const PSMCT24 = 1;
const PSMT8 = 19; // 8 bits, with a palette

// Starts decoding a file or URL for the calling script; flags 1 keeps pixels, for imgTrimStart
native imgDecStart(const url[], req_width, req_height, image_mode, priority, flags);
// Draws a text into a texture
native imgDecStringStart(const str[], char_size, half_width, full_width, width_limit);
native imgDecSync();
// Cuts a rectangle out of the decoded image
native imgTrimStart(x, y, w, h);
native imgTrimSync();
#if KIT < 2
native imgLoadTim2Start(const url[]);
native imgLoadTim2Sync();
#endif
native imgWidth();
native imgHeight();
native imgOrgWidth();
native imgOrgHeight();
native imgTexID();
native imgTexWidth();
native imgTexHeight();
native imgTexOrgWidth();
native imgTexOrgHeight();
native imgKeepTex(texture);
native imgReleaseTex(texture);
native imgGetResource(id);

// IMG_DONE or IMG_FAILED
/* @line 1:125 2:107 6:113 8:118 9:112 */
stock wait_image_decode()
{
	for(;;) {
		new status = imgDecSync();
		if(IMG_BUSY != status) { return status; }
		sleep;
	}
	return 0;
}

// Does not wait: imgTrimSync never answers IMG_BUSY
/* @line 1:136 2:118 6:124 8:129 */
stock wait_image_trim()
{
	for(;;) {
		new status = imgTrimSync();
		if(IMG_BUSY != status) { return status; }
		sleep;
	}
	return 0;
}

#if KIT < 2
// The same for the TM2 images, later decoded like the others
/* @line 1:147 */
stock wait_tm2_load()
{
	for(;;) {
		new status = imgLoadTim2Sync();
		if(IMG_BUSY != status) { return status; }
		sleep;
	}
	return 0;
}
#endif
