// /opt0/bn/script/feegaguide/common/labelsize.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// Squeezes a text label horizontally to max_width, once its text is laid out

#include <core>
#include <bn>

#pragma dynamic 1280

#include "tag.inc"

#include <float>

public Float:max_width = 200.0;

main()
{
	new rect[5];

	// Wait for the layout of the text
	for(;;) {
		GetOptionP(Self(), TAG("RECT"), rect, 5); // flag, x, y, width, height
		if(rect[0]) {
			break;
		}
		sleep;
		continue;
	}

	if(rect[3] / 64.0 > max_width) {
		SetLocalScale(Self(), max_width / (rect[3] / 64.0), 1.0, 1.0);
		rect[3] = floatround(64.0 * max_width, 0); // redundant as written
	}
	Abort(Self());
}
