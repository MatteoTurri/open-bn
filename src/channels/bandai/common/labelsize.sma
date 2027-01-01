// common/labelsize.bnx: Small 1.8.4, sc -d0 -t0 -\ -C+ -P+ -;+ KIT=3
// Makes a label narrower, when it is wider than max_width

#include <bn>
#pragma dynamic 1280

public Float:max_width = 200.0; // in pixels

main()
{
	new rect[5];
	for(;;) {
		// "RECT": valid, x, y, width, height in 1/64 pixel
		GetOptionP(Self(), TAG("RECT"), rect, 5);
		if(rect[0]) { break; }
		sleep;
		continue;
	}

	if(rect[3] / 64.0 > max_width) {
		SetLocalScale(Self(), max_width / (rect[3] / 64.0), 1.0, 1.0);
		rect[3] = floatround(64.0 * max_width, 0); // redundant as written
	}

	Abort(Self());
}
