/*
 * Texture manager: managers and the GS memory allocator.
 * Handles are ints: a value <= 0 is an error code, anything else points to the
 * object.
 */

#include "programs/bn_asap/gfx/tm_int.h"

TmHandle tmCreateManager(int frontSize, int backSize)
{
	GsAllocCtx *ctx;

	ctx = (GsAllocCtx *)_tmAlloc(sizeof(GsAllocCtx), sizeof(GsAllocCtx));
	if (ctx == 0)
		return -3;

	frontSize = (frontSize + 31) & ~31;
	backSize = backSize & ~31;
	ctx->front_start = frontSize;
	ctx->back_start = backSize;
	ctx->front_next = frontSize;
	ctx->back_next = backSize;

	return tmDuplicate((TmHandle)ctx);
}

/* Width alignment a GS bitblt needs for the given pixel format. */
int _tmGsBitBltWidth(int width, int fmt)
{
	if ((unsigned int)fmt > PS2_GS_PSMT4)
		goto ret0;
	switch (fmt) {
	case PS2_GS_PSMCT32:
		return (width + 1) & ~1;
	case PS2_GS_PSMCT16:
		return (width + 3) & ~3;
	case PS2_GS_PSMCT24:
	case PS2_GS_PSMT8:
	case PS2_GS_PSMT4:
		return (width + 7) & ~7;
	}
ret0:
	return 0;
}

/* Buffer width in units of 64 pixels (128 for PSMT8/PSMT4). */
int _tmGsWidth(int width, int fmt)
{
	if (fmt < 0)
		goto ret0;
	if (fmt <= PS2_GS_PSMCT16)
		return (width + 63) >> 6;
	if (fmt > PS2_GS_PSMT4)
		goto ret0;
	if (fmt < PS2_GS_PSMT8)
		goto ret0;
	return ((width + 127) & ~127) >> 6;
ret0:
	return 0;
}

/* Size of a w x h image in 256-byte blocks, padded to whole GS pages. */
int _tmGsSize(int width, int height, int fmt)
{
	if ((unsigned int)fmt > PS2_GS_PSMT4)
		goto ret0;
	switch (fmt) {
	case PS2_GS_PSMCT32:
	case PS2_GS_PSMCT24:
		width = (width + 63) & ~63;
		width *= (height + 31) & ~31;
		return width >> 6;
	case PS2_GS_PSMCT16:
		return (((width + 63) & ~63) * ((height + 63) & ~63)) >> 7;
	case PS2_GS_PSMT8:
		width = (width + 127) & ~127;
		width *= (height + 63) & ~63;
		return width >> 8;
	case PS2_GS_PSMT4:
		return (((width + 127) & ~127) * ((height + 127) & ~127)) >> 9;
	}
ret0:
	return 0;
}

int _tmGsCheck(GsAllocCtx *ctx, int size)
{
	int asize = (size + 31) & ~31;

	if (ctx->back_start < ctx->front_start + asize)
		return -1;
	return asize;
}

/*
 * Returns -1 when *pUsed already holds the region's generation (the block is
 * still valid); otherwise allocates `size` blocks (rounded up to 32) and stores
 * the generation in *pUsed.
 */
int _tmGsAlloc(GsAllocCtx *ctx, int *pUsed, int size)
{
	int asize = (size + 31) & ~31;
	int ret;
	int gen;

	if (asize >= 129) {
		if (*pUsed == ctx->front_gen)
			return -1;
		if (ctx->back_next < ctx->front_next + asize) {
			ctx->front_gen++;
			ctx->front_next = ctx->front_start;
		}
		ret = ctx->front_next;
		ctx->front_next = ret + asize;
		if (ctx->back_next < ctx->front_next) {
			ctx->back_next = ctx->back_start;
			ctx->back_gen++;
		}
		gen = ctx->front_gen;
	} else {
		if (*pUsed == ctx->back_gen)
			return -1;
		if (ctx->back_next - asize < ctx->front_next) {
			ctx->back_gen++;
			ctx->back_next = ctx->back_start;
		}
		ctx->back_next -= asize;
		if (ctx->back_next < ctx->front_next) {
			ctx->front_next = ctx->front_start;
			ctx->front_gen++;
		}
		gen = ctx->back_gen;
		ret = ctx->back_next;
	}
	*pUsed = gen;
	return ret;
}

/* Empties both regions; a generation is bumped only if its region was in use. */
int _tmGsFlush(GsAllocCtx *ctx)
{
	if (ctx->front_next != ctx->front_start) {
		ctx->front_next = ctx->front_start;
		ctx->front_gen = ctx->front_gen + 1;
	}
	if (ctx->back_next != ctx->back_start) {
		ctx->back_next = ctx->back_start;
		ctx->back_gen = ctx->back_gen + 1;
	}
	return 0;
}
