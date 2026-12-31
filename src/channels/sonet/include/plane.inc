// The planes of the images of a page: each has the script plane_manager, which loads its image

#if defined _plane_included
	#endinput
#endif
#define _plane_included

#include <bn>

// Plane of an IMG element, scale is its longer side
stock create_plane(parent, id[], Float:scale, width, height)
{
	new url[64];
	new len = get_tag_attr("IMG", id, "src", url, 64); // not read
	new arg[256];
	sprintf(arg, "file=%s; scale=%f; width=%d; height=%d", url, scale, width, height);
	new plane = CreatePlane(parent);
	AttachScript(plane, "plane_manager", _, arg);
	return plane;
}

stock set_plane_texture(plane, texture, width, height, Float:scale)
{
	SetTexture(plane, texture, 0);
	set_plane_size(plane, width, height, scale);
}

// Keeps the shape of the image; without a scale, it is as large as it is
stock set_plane_size(plane, width, height, Float:scale)
{
	new Float:aspect = float(width) / float(height);
	if(0.0 == scale) { scale = float(width); }

	// The scale is the longer side
	if(aspect > 1.0) {
		SetLocalScale(plane, scale, scale / aspect, scale);
	} else {
		SetLocalScale(plane, scale * aspect, scale, scale);
	}
}

stock is_plane_ready(plane)
{
	new status = get_plane_status(plane);
	return status == IMG_DONE;
}

// IMG_*, asked to its script
stock get_plane_status(plane)
{
	new status;
	SendMessage(plane, TAG("STAT"), Self(), 0, 0, 0);
	wait_message(TAG("STAT"), status);
	return status;
}

// Arguments: file, scale, width and height
public plane_manager()
{
	new plane = Self();
	new Float:scale;
	new texture, width, height, sender, decoding;
	{
		new url[64]; // or a number
		new found; // not read
		found = GetArg("width", url, 64);
		width = atoi(url);
		found = GetArg("height", url, 64);
		height = atoi(url);
		found = GetArg("file", url, 64);
		imgDecStart(url, width, height, -1, 100, 0);
		printf("plane_manager[%x] : imgDecStart(%s,%d,%d,_)\n", plane, url, width, height);
		decoding = 1;
	}
	{
		new text[8];
		new found = GetArg("scale", text, 8); // not read
		scale = atof(text);
	}
	new status;
	for(;;) {
		if(decoding) {
			status = imgDecSync();
			if(status == IMG_DONE) {
				texture = imgTexID();
				printf("plane_manager[%x] : IMGDEC_OK <TexID:%d>", plane, texture);

				// 0 without memory for it
				if(texture) {
					if(!width) { width = imgTexWidth(); } // the size of the image
					if(!height) { height = imgTexHeight(); }
					printf(" Tex(%d,%d) Org(%d,%d)\n", imgTexWidth(), imgTexHeight(), imgTexOrgWidth(),
							imgTexOrgHeight());
					set_plane_texture(plane, texture, width, height, scale);
					decoding = 0;
				} else {
					static told;
					if(!told) {
						printf("plane_manager[%x] : IMGDEC_ERROR!!\n", plane);
						told = 1;
					}
				}
			} else if(status == IMG_FAILED) {
				static told;
				if(!told) {
					printf("plane_manager[%x] : IMGDEC_ERROR!!\n", plane);
					told = 1;
				}
			} else if(IMG_BUSY == status) {
				static told;
				if(!told) {
					printf("plane_manager[%x] : IMGDEC_BUSY...\n", plane);
					told = 1;
				}
			} else {
				static told;
				if(!told) {
					printf("plane_manager[%x] : imgDecSync() unknown status(%d)\n", plane, status);
					told = 1;
				}
			}
		}

		// A script asks for the state of the image
		if(FindMessage(TAG("STAT"), sender)) {
			new to = sender;
			SendMessage(to, TAG("STAT"), status, 0, 0, 0);
		}
		sleep;
	}
	return;
}
