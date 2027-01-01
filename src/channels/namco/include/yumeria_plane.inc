// Planes placed by a corner

#if defined _yumeria_plane_included
	#endinput
#endif
#define _yumeria_plane_included

/* @files 1 */

// x and y are of the corner
/* @line 30 */
stock create_plane(parent, Float:x, Float:y, Float:z, Float:w, Float:h, Float:depth, Float:r, Float:g, Float:b, Float:a)
{
	new plane = CreatePlane(parent);
	SetScale(plane, w, h, depth);
	SetPos(plane, x + w / 2, y + h / 2, z + depth / 2, 0);
	SetColor(plane, r, g, b, a);
	return plane;
}

// y is of the lower side here; gives the milliseconds to its end
/* @line 43 */
stock Float:move_plane(plane, Float:x, Float:y, Float:z, Float:time, Float:delay, curve)
{
	new Float:w;
	new Float:h;
	new Float:depth;
	GetScale(plane, w, h, depth);
	x = x + w / 2;
	y = y - h / 2;
	z = z + depth / 2;
	AnimMoveLine(plane, x, y, z, time, delay, curve);
	return time + delay;
}

// y is of the lower side here too
/* @line 60 */
stock set_plane_pos(plane, Float:x, Float:y, Float:z)
{
	new Float:w;
	new Float:h;
	new Float:depth;
	GetScale(plane, w, h, depth);
	x = x + w / 2;
	y = y - h / 2;
	z = z + depth / 2;
	SetPos(plane, x, y, z, 0);
}
