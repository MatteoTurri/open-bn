// The camera of the pages of text

#if defined _camera_included
	#endinput
#endif
#define _camera_included

// In front of the origin
/* @line 23 */
stock init_camera()
{
	SetPos(Camera(0), 0.0, 0.0, 500.0, 0);
	LookAt(Camera(0), Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);
}
