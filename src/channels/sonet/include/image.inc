// The image of an element for a plane with the script image_manager

#if defined _image_included
	#endinput
#endif
#define _image_included

#include <bn>

// Its size for image_manager, and its address in url; 0 without an image
stock set_image_vars(plane, tag[], id[], url[], maxlen)
{
	new len;
	new value[64];
	new width, height;
	new Float:rate = 1.0;
	new Float:scale;
	len = get_tag_attr(tag, id, "width", value, 64);
	if(len) { width = atoi(value); }
	len = get_tag_attr(tag, id, "height", value, 64);
	if(len) { height = atoi(value); }
	len = get_tag_attr(tag, id, "rate", value, 64); // of the size of the image
	if(len) { rate = atof(value); }

	// The longer side
	len = get_tag_attr(tag, id, "scale", value, 64);
	if(len) {
		scale = atof(value);
	} else {
		scale = float(max(width, height));
	}
	len = get_tag_attr(tag, id, "src", url, maxlen);
	if(!len) { return 0; }
	SetPubVar(plane, "image_width", width);
	SetPubVar(plane, "image_height", height);
	SetPubVar(plane, "image_rate", rate);
	SetPubVar(plane, "prev_scale", scale);
	return 1;
}
