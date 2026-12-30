// /opt0/bn/script/top_item.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// An icon of the top page, with the image that "DCDE" names, in 256x256

#include <core>
#include <bn>

#pragma dynamic 512

#include "tag.inc"

#include <float>

#include "text.inc"

#include "imgdec.inc"

#include "string.inc"

// How the image is decoded
enum
{
	DECODER_NONE,
	DECODER_TM2, // at its own size
	DECODER_IMAGE
}

new g_tm2_ext[] = "tm2";

// Returns the DECODER_* of url
start_decode(url[], req_width, req_height, image_mode)
{
	if(0 == strlen(url)) {
		return DECODER_NONE;
	}
	new path[256];
	sprintf(path, url);
	new decoder;
	if(has_extension(path, g_tm2_ext)) {
		start_image_decode(path);
		decoder = DECODER_TM2;
	} else {
		imgDecStart(path, req_width, req_height, image_mode, 100, 0);
		decoder = DECODER_IMAGE;
	}
	return decoder;
}

public item_main()
{
	new shown;
	new decoder = DECODER_IMAGE;
	new plane = CreatePlane(Self());

	SetColor(plane, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(plane, TAG("ALPH"), BLEND_ADD);
	sleep;
	for(;;) {
		new msg;
		new Float:alpha;
		new Float:duration;
		new Float:delay;
		new curve;
		new str[128];

		// The messages of top_list and top_camera
		while(RecvMessage(msg, alpha, duration, delay, curve)) {
			if(msg == TAG("FADE")) { // alpha, duration, delay, curve
				if(shown) { // not before it is shown
					if(0 == curve) { // 0 is linear
						AnimColor(plane, 1.0, 1.0, 1.0, alpha, duration, delay, ANIM_FUNC_LINEAR);
					} else {
						AnimColor(plane, 1.0, 1.0, 1.0, alpha, duration, delay, curve);
					}
				}
			}

			if(msg == TAG("LOAD")) { // nothing to do, as for the next two
			}
			if(msg == TAG("BUSY")) {
			}
			if(msg == TAG("SLEP")) {
			}
		}

		while(RecvMessageStr(msg, str, 128)) {
			if(msg == TAG("DCDE")) { // url of the image
				decoder = start_decode(str, 256, 256, 0);
			}
			if(msg == TAG("FLWR")) { // nothing to do
			}
		}

		if(!shown) {
			new status;
			if(decoder == DECODER_TM2) {
				status = poll_image_decode();
			} else if(decoder == DECODER_IMAGE) {
				status = imgDecSync();
			} else if(DECODER_NONE == decoder) {
				status = IMG_FAILED;
			}
			if(status == IMG_DONE) {
				SetTexture(plane, imgTexID(), 0, -1);

				// The longer side is 256
				new Float:aspect = 1.0 * imgTexOrgWidth() / imgTexOrgHeight();
				if(aspect > 1.0) {
					SetLocalScale(plane, 256.0, 256.0 / aspect, 256.0);
				} else {
					SetLocalScale(plane, 256.0 * aspect, 256.0, 256.0);
				}
				AnimColor(plane, 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_FASTER);
				shown = 1;
			}
		}

		sleep;
	}
}
