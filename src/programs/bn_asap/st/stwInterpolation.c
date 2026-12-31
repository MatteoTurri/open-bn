/*
 * A counter that goes from 0 to its end, slower and slower, and the values between two extremes it stands for.
 */

#include "stwInterpolation.h"

/* The value between from and to; ratio is 16.16 fixed point. */
#define INTERPOLATE(ip, from, to) ((from) + (((to) - (from)) * (ip)->ratio >> 16))

void stwInterpolation__Init(stwInterpolation *ip)
{
	ip->count = 0;
	ip->ratio = 0;
	ip->countEnd = 1000;
	ip->step = 8;
}

void stwInterpolation__Reset(stwInterpolation *ip)
{
	ip->count = 0;
	ip->ratio = 0;
}

void stwInterpolation__SetCountEnd(stwInterpolation *ip, int countEnd)
{
	ip->countEnd = countEnd;
}

void stwInterpolation__SetStep(stwInterpolation *ip, int step)
{
	ip->step = step;
}

int stwInterpolation__Next(stwInterpolation *ip)
{
	long long rest;

	if (ip->count == ip->countEnd)
		return 1;

	rest = ip->countEnd - ip->count - 1;
	ip->count += (rest + ip->step) / ip->step;
	if (ip->count > ip->countEnd)
		ip->count = ip->countEnd;
	ip->ratio = (ip->count << 16) / ip->countEnd;

	return 0;
}

int stwInterpolation__GetValue(stwInterpolation *ip, int from, int to)
{
	return INTERPOLATE(ip, from, to);
}

void stwInterpolation__GetValue_stTcolor1(stwInterpolation *ip, stTcolor1 *out, stTcolor1 *from, stTcolor1 *to)
{
	out->r = INTERPOLATE(ip, from->r, to->r);
	out->g = INTERPOLATE(ip, from->g, to->g);
	out->b = INTERPOLATE(ip, from->b, to->b);
	out->a = INTERPOLATE(ip, from->a, to->a);
}

void stwInterpolation__GetValue_stTcolor4(stwInterpolation *ip, stTcolor4 *out, stTcolor4 *from, stTcolor4 *to)
{
	u_int i;

	for (i = 0; i < 4; i++) {
		out->c[i].r = INTERPOLATE(ip, from->c[i].r, to->c[i].r);
		out->c[i].g = INTERPOLATE(ip, from->c[i].g, to->c[i].g);
		out->c[i].b = INTERPOLATE(ip, from->c[i].b, to->c[i].b);
		out->c[i].a = INTERPOLATE(ip, from->c[i].a, to->c[i].a);
	}
}
