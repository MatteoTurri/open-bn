// The script of a plane that loads the images it is told by "DCDE" and keeps their shape

#if defined _image_manager_included
	#endinput
#endif
#define _image_manager_included

#include <bn>

public decoded; // the image is there
public Float:prev_scale = 256.0; // the longer side
public image_width = 256; // 0: the size of the image
public image_height = 256;
public Float:image_rate = 1.0; // of both
public priority = 100; // of the decoding

public image_manager()
{
	new plane = Self();
	for(;;) {
		new msg;
		new url[256];
		while(RecvMessageStr(msg, url, 256)) {
			if(msg == TAG("DCDE")) {
				image_width = floatround(float(image_width) * image_rate, 0);
				image_height = floatround(float(image_height) * image_rate, 0);
				imgDecStart(url, image_width, image_height, -1, priority, 0);
				printf("image_manager[%x] : imgDecStart(%s,%d,%d,_,%d)\n", plane, url, image_width, image_height,
						priority);
				decoded = 0;
			} else {
				// An argument less than the format, but no other message comes
				printf("image_manager[%x] : unknown message (id=%d,param=%s)\n", msg, url);
			}
		}

		// Once, or at every frame until then
		if(!decoded) {
			new status = imgDecSync();
			if(status == IMG_DONE) {
				new texture = imgTexID();
				printf("image_manager[%x] : IMGDEC_OK <TexID:%d>", plane, texture);
				if(texture) {
					SetTexture(plane, texture, 0);
					new Float:aspect = 1.0 * imgTexOrgWidth() / imgTexOrgHeight();
					printf(" Tex(%d,%d) Org(%d,%d)\n", imgTexWidth(), imgTexHeight(), imgTexOrgWidth(),
							imgTexOrgHeight());

					// The scale is the longer side
					if(aspect > 1.0) {
						SetLocalScale(plane, prev_scale, prev_scale / aspect, prev_scale);
					} else {
						SetLocalScale(plane, prev_scale * aspect, prev_scale, prev_scale);
					}
					decoded = 1;
				} else {
					static told;
					if(!told) {
						printf("...texID zero!!\n", plane);
						told = 1;
					}
				}
			} else if(status == IMG_FAILED) { // NOTE: bug: decoded stays 0, the page waits forever
				static told;
				if(!told) {
					printf("image_manager[%x] : IMGDEC_ERROR!!\n", plane);
					told = 1;
				}
			} else if(IMG_BUSY == status) {
				static told;
				if(!told) {
					printf("image_manager[%x] : IMGDEC_BUSY...\n", plane);
					told = 1;
				}
			} else {
				static told;
				if(!told) {
					printf("image_manager[%x] : imgDecSync() unknown status(%d)\n", plane, status);
					told = 1;
				}
			}
		}
		sleep;
	}
	return;
}
