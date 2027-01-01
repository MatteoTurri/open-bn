// common/labelsize_dec2002.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=1
// The first version of labelsize

#include <bn>

public Float:max_width = 200.0; // in pixels

/* @line 7 */
main()
{
	new rect[5];
	for(;;)
	{
		GetOptionP(Self(), TAG("RECT"), rect, 5); // "RECT": valid, x, y, width, height in 1/64 pixel
		if(rect[0]) { break; }
		sleep;
		continue;
	}


	if(rect[3] / 64.0 > max_width)
	{
		SetLocalScale(Self(), max_width / (rect[3] / 64.0), 1.0, 1.0);
		rect[3] = floatround(64.0 * max_width, 0); // redundant as written
	}

	Abort(Self());
}
