/*
 * Texture manager: image creation, accessors and DMA chaining.
 * Allocation and lifetime management live in tm.c.
 */

#include "programs/bn_asap/fw/fw_pk.h"
#include "programs/bn_asap/gfx/tm_int.h"

/* Bits per pixel of a GS pixel format, -1 if it is not a texture format. */
int _get_bpp_from_fmt(int fmt)
{
	switch (fmt) {
	case PS2_GS_PSMT4:
		return 4;
	case PS2_GS_PSMT8:
		return 8;
	case PS2_GS_PSMCT16:
		return 16;
	case PS2_GS_PSMCT24:
		return 24;
	case PS2_GS_PSMCT32:
		return 32;
	default:
		return -1;
	}
}

int tmGetWidth(TmHandle h)
{
	return ((struct TmImage *)h)->width;
}

int tmGetHeight(TmHandle h)
{
	return ((struct TmImage *)h)->height;
}

int tmGetPixelFormat(TmHandle h)
{
	return ((struct TmImage *)h)->pixel_format;
}

int tmGetMipmapLevel(TmHandle h)
{
	return ((struct TmImage *)h)->mip.b.level & 7;
}

int tmGetBase(TmHandle h)
{
	return ((struct TmImage *)h)->base;
}

int tmGetBaseWidth(TmHandle h)
{
	return ((struct TmImage *)h)->base_width;
}

/* Sum of `size` over the mipmap levels; it quarters at every level. */
int _tmCalcMipmap(int size, int level)
{
	int total = 0;

	if (level != 0) {
		do {
			total += size;
			size = (size + 3) >> 2;
			level--;
		} while (level != 0);
	}
	return total;
}

/* Queues the upload of every mipmap level to the GS address `base`; an image without data only gets the address. */
int _tmChainImage(struct TmImage *img, int base)
{
	int levels;
	int width, size;
	unsigned int *tags;

	img->base = base;
	if (base < 0)
		return -1;
	if (img->mip.word < 0)
		return 0;
	levels = TM_LEVELS(img->mip.word);
	tags = img->tag_list;
	width = img->base_width;
	size = img->alloc_size_request;
	while (levels != 0) {
		_tmAddTag_LoadImage_head((short)base, (short)width, (short)img->pixel_format);
		fwPkAddDmaChain_withCall_physAddr(*tags++);
		base += size;
		if ((img->pixel_format & 0x30) != 0)
			width = ((width + 2) >> 1) & ~1;
		else
			width = (width + 1) >> 1;
		size = (size + 3) >> 2;
		levels--;
	}
	return 0;
}

/* Sum of the GS size of `levels` mip levels: (header + size + 12272) >> 12
   blocks per level, padded with one extra block every 255, times 16; the
   size quarters at every level. */
static int _tmCalcMipmapPad(int header, int size, int levels)
{
	int total = 0;

	while (levels) {
		int blocks = (header + size + 12272) >> 12;

		size = (size + 3) >> 2;
		levels--;
		total += (blocks + (blocks + 253) / 255) << 4;
	}
	return total;
}

/* Allocates an image: the struct (structSize bytes), the tag table, the DMA chains of the levels and, unless the
   caller keeps them (TM_USER_IMAGE), the pixels, each level after its GIF packet. 0 on failure. */
void *_tmCreateImage(int mgr, int width, int height, int flags, int structSize)
{
	int mode = flags & TM_MODE_MASK;
	int bbWidth;
	int bytes;
	int levels;
	int imageSize;
	int chainSize;
	struct TmImage *img;

	flags &= TM_FORMAT_MASK;
	levels = TM_LEVELS(mode);
	bbWidth = _tmGsBitBltWidth(width, flags);
	bytes = _get_bpp_from_fmt(flags);
	if (bytes < 0)
		return 0;

	if (mode < 0) {
		imageSize = 0;
		chainSize = 0;
		bytes = 0;
	} else {
		bytes = ((((bbWidth * height * bytes) + 7) >> 3) + 15) & ~15;
		imageSize = ((structSize + levels * 4) + 15) & ~15;
		imageSize = levels * TM_LOAD_HEADER_SIZE + imageSize;
		if ((mode & TM_USER_IMAGE) != 0) {
			chainSize = (levels + 1) * 16;
			chainSize += _tmCalcMipmapPad(0, bytes, levels);
		} else {
			imageSize += _tmCalcMipmap(bytes, levels);
			chainSize = _tmCalcMipmapPad(64, bytes, levels);
		}
	}

	img = (struct TmImage *)_tmAlloc(structSize + imageSize + chainSize, structSize);
	if (img == 0)
		return 0;

	img->width = width;
	img->height = height;
	img->mip.word = mode;
	img->pixel_format = flags;
	img->base_width = _tmGsWidth(width, flags);
	img->alloc_size_request = _tmGsSize(width, height, flags);
	img->alloc_used = -1;
	img->manager = tmDuplicate(mgr);

	if (mode >= 0) {
		int qwords = bytes >> 4;
		int data;

		img->tag_list = (unsigned int *)((unsigned char *)img + structSize);
		data = ((int)((unsigned char *)img->tag_list + levels * 4) + 15) & ~15;
		img->qwords = qwords;
		img->data_area = data + chainSize;
		if (!(mode & TM_USER_IMAGE))
			_tmSetTag_Image(img->tag_list, (void *)data, img->data_area, 0, qwords, levels);

		width = bbWidth;
		data = img->data_area;
		bytes = img->qwords;
		while (levels != 0) {
			_tmSetTag_LoadImage_tail((void *)data, width, height, bytes);
			data += TM_LOAD_HEADER_SIZE;
			if (!(mode & TM_USER_IMAGE))
				data += bytes * 16;
			levels--;
			width >>= 1;
			height >>= 1;
			bytes >>= 2;
		}
	}
	return (void *)tmDuplicate((TmHandle)img);
}

/* Pixels of the first level. */
void *_tmGetImage(TmHandle h)
{
	struct TmImage *img = (struct TmImage *)h;

	return (char *)img->data_area + TM_LOAD_HEADER_SIZE;
}
