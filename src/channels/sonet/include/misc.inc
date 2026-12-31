// The size of the screen and the colors of the pages

#if defined _misc_included
	#endinput
#endif
#define _misc_included

#include <bn>

stock get_screen_size(&Float:width, &Float:height)
{
	new w, h;
	if(!w) { w = GetSystemParam(SYS_SCREEN_WIDTH); } // redundant as written, as the next
	if(!h) { h = GetSystemParam(SYS_SCREEN_HEIGHT); }
	width = float(w);
	height = float(h);
}

// A point of the screen, seen from this object
stock get_screen_pos(&Float:x, &Float:y, &Float:z, Float:off_x, Float:off_y, Float:off_z)
{
	GetOffPos(Disp2D(0), x, y, z, off_x, off_y, off_z, Self());
}

stock unpack_color(rgb, &Float:r, &Float:g, &Float:b)
{
	r = float(rgb >> 16 & 255) / 255.0;
	g = float(rgb >> 8 & 255) / 255.0;
	b = float(rgb & 255) / 255.0;
}

// "ffc250": the value of an attribute
stock parse_hex(text[])
{
	if(strlen(text) <= 0) { return 0; }
	new value;
	new packed = is_packed(text);
	{
		new i = strlen(text) - 1; // from the last digit
		new shift;
		for(; i >= 0; i--, shift = shift + 4) {
			new c = packed ? text{i} : text[i];
			if(c >= '0' && c <= '9') {
				c = c - '0';
			} else if(c >= 'a' && c <= 'f') {
				c = c - 'a';
				c = c + 10;
			} else if(c >= 'A' && c <= 'F') {
				c = c - 'A';
				c = c + 10;
			} else {
				c = 0;
			}
			value = value | c << shift;
		}
	}
	return value;
}
