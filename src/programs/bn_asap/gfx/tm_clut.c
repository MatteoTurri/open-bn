/*
 * Texture manager: CLUT creation and update.
 */

#include <string.h>

#include "programs/bn_asap/gfx/tm_int.h"

/* sync_free_cb of CLUT images: releases the manager. */
static void _tmClutSyncFreeCb(struct TmImage *img)
{
	tmRelease((TmHandle)img->manager);
}

/* CLUT entries needed by a GS pixel format: 0 for direct color, -1 if unknown. */
static int _tmClutEntries(int fmt)
{
	switch (fmt) {
	case PS2_GS_PSMT4:
		return 16;

	case PS2_GS_PSMT8:
		return 256;

	default:
		return -1;

	case PS2_GS_PSMCT32:
	case PS2_GS_PSMCT24:
	case PS2_GS_PSMCT16:
		return 0;
	}
}

/*
 * Creates a CLUT image: 8x2 for PSMT4, 16x16 otherwise; direct-color formats
 * have no CLUT and return -1.
 */
TmHandle tmCreateClut(TmHandle mgr, int fmt, int flags)
{
	int entries;
	struct TmImage *result;

	entries = _tmClutEntries(fmt);
	if (entries != 0) {
		if (entries == 16)
			result = (struct TmImage *)_tmCreateImage(mgr, 8, 2, flags, TM_CLUT_SIZE);
		else
			result = (struct TmImage *)_tmCreateImage(mgr, 16, 16, flags, TM_CLUT_SIZE);

		if (result == 0)
			return -3;
		result->obj.sync_free_cb = _tmClutSyncFreeCb;
	} else {
		return -1;
	}
	return (TmHandle)result;
}

/*
 * Reloads a CLUT: 1024 bytes for a 16x16 CLUT (optionally swizzled into the GS
 * CSM1 layout: the two middle 32-byte groups of each 128-byte block swapped),
 * 64 bytes otherwise.
 */
int tmUpdateClut(TmHandle h, int swizzle, void *data)
{
	struct TmImage *img = (struct TmImage *)h;
	unsigned char *dst;

	if (h != 0) {
		dst = (unsigned char *)_tmGetImage(h);
		if (img->mip.word & TM_USER_IMAGE) {
			_tmSetTag_Image(img->tag_list, (void *)((((int)img->tag_list + 4) + 15) & -16), img->data_area,
			    (int)data, img->qwords, 1);
		} else if (img->width == 16) {
			if (swizzle) {
				unsigned char *end = dst + 1024;

				while (dst < end) {
					memcpy(dst, data, 32);
					memcpy(dst + 32, (char *)data + 64, 32);
					memcpy(dst + 64, (char *)data + 32, 32);
					memcpy(dst + 96, (char *)data + 96, 32);
					dst += 128;
					data = (char *)data + 128;
				}
			} else {
				memcpy(dst, data, 1024);
			}
		} else {
			memcpy(dst, data, 64);
		}
	}
	return 0;
}
