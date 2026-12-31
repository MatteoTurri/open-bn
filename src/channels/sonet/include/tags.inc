// Attributes of the elements of a page

#if defined _tags_included
	#endinput
#endif
#define _tags_included

#include <bn>

stock has_tag_attr(tag[], id[], attr[])
{
	new len;
	new value[64];
	len = get_tag_attr(tag, id, attr, value, 64);
	return len;
}

// Attributes x, y and z; those that are not there do not change
stock get_tag_point(tag[], id[], &Float:x, &Float:y, &Float:z)
{
	new len;
	new value[64];
	len = get_tag_attr(tag, id, "x", value, 64);
	if(len) { x = atof(value); }
	len = get_tag_attr(tag, id, "y", value, 64);
	if(len) { y = atof(value); }
	len = get_tag_attr(tag, id, "z", value, 64);
	if(len) { z = atof(value); }
	printf("xmlGetPoint -> (%f,%f,%f)\n", x, y, z);
}
