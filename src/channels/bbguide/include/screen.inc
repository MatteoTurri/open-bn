// The size of the screen, and its points

#if defined _screen_included
	#endinput
#endif
#define _screen_included

new Float:g_screen_width;
new Float:g_screen_height;

/* @line 210 */
stock get_screen_size(&Float:screen_w, &Float:screen_h)
{
	static Float:screen_d;



	GetScreen(Camera(0), g_screen_width, g_screen_height, screen_d);



	screen_w = g_screen_width;
	screen_h = g_screen_height;
}

// From the screen to the space of an object
/* @line 227 */
stock map_screen_point(&Float:x, &Float:y, &Float:z, Float:screen_x, Float:screen_y, rel)
{
	if(!rel) { rel = Parent(0); } // without one: the parent, or the object itself
	if(!rel) { rel = Self(); }
	GetOffPos(Disp2D(0), x, y, z, screen_x, screen_y, 0.0, rel);
}
