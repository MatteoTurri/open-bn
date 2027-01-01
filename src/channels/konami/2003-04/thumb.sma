// 2003-04/thumb.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=4
// The picture of an item, in the frame of the texts; the argument path is its address

#include <bn>
#include "image.inc"
#include "konami.inc"

/* @line 11 */
main()
{
	new width, height;

	new path[64];
	GetArg("path", path, 64);


	if(load_image(path, width, height) == -1) { return -1; }

	// In the middle of the frame
	SetPos(Self(), FRAME_X + FRAME_WIDTH / 2.0, FRAME_Y + FRAME_HEIGHT / 2.0, 0.0, 0);
	SetScale(Self(), float(width), float(height), 1.0);
	SetTexture(Self(), imgTexID(), 0);
	SetOptionF(Self(), TAG("ZOFS"), 21.0);
	AnimColor(Self(), 1.0, 1.0, 1.0, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);


	Abort(Self());
	return 0;
}
