/*
 * A counter that goes from 0 to its end, slower and slower, and the values between two extremes it stands for.
 */

#ifndef STWINTERPOLATION_H
#define STWINTERPOLATION_H

#include "stColor.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
	/* 0x00 */ long long count;
	/* 0x08 */ long long countEnd;
	/* 0x10 */ long long step; /* each call of Next covers 1/step of what is left */
	/* 0x18 */ long long ratio; /* count / countEnd, 16.16 fixed point */
} stwInterpolation; /* size = 0x20 */

void stwInterpolation__Init(stwInterpolation *ip);
void stwInterpolation__Reset(stwInterpolation *ip);
void stwInterpolation__SetCountEnd(stwInterpolation *ip, int countEnd);
void stwInterpolation__SetStep(stwInterpolation *ip, int step);

/* Moves the counter; returns 1 when it was already at the end. */
int stwInterpolation__Next(stwInterpolation *ip);

int stwInterpolation__GetValue(stwInterpolation *ip, int from, int to);
void stwInterpolation__GetValue_stTcolor1(stwInterpolation *ip, stTcolor1 *out, stTcolor1 *from, stTcolor1 *to);
void stwInterpolation__GetValue_stTcolor4(stwInterpolation *ip, stTcolor4 *out, stTcolor4 *from, stTcolor4 *to);

#ifdef __cplusplus
}
#endif

#endif
