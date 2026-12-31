// Angles and fades

#if defined _anim_included
	#endinput
#endif
#define _anim_included

#include <bn>

stock Float:to_radians(Float:degrees)
{
	new Float:radians;
	radians = degrees * g_pi / 180.0;
	return radians;
}

// Keeps the color
stock fade_to(obj, Float:alpha, Float:duration, Float:delay, curve)
{
	new Float:r, Float:g, Float:b;
	GetColor(obj, r, g, b);
	AnimColor(obj, r, g, b, alpha, duration, delay, curve);
}
