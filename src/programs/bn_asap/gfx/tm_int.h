/*
 * Texture manager internals: the objects behind the TmHandle values of tm.h.
 * Every object starts with the same 12-byte header (list link, reference count
 * and release callback), managed by tm.c.
 */

#ifndef GUARD_TM_INT_H
#define GUARD_TM_INT_H

#include "programs/bn_asap/gfx/tm.h"

/* The two halves of a texture's flags: the mode of TmImage::mip and the pixel format.
   NOTE: bug: bit 27 stays in the format, which then matches none of the known ones */
#define TM_MODE_MASK 0xF7000000
#define TM_FORMAT_MASK 0x08FFFFFF

/* The mipmap levels of a flags or mode word (bits 24-26 hold their number - 1). */
#define TM_LEVELS(flags) (((unsigned int)(flags) >> 24 & 7) + 1)

/* GIF packet before the image data of each mipmap level (_tmSetTag_LoadImage_tail). */
#define TM_LOAD_HEADER_SIZE 80

struct TmImage;

/* Header of every object of the texture manager (images and managers, whose
   address is the handle): allocated by _tmAlloc, reference counted and freed
   through the lists of tm.c. */
struct TmObject {
	/* 0x00 */ struct TmObject *list_next; /* link in the active/pending/processing list */
	/* 0x04 */ int ref_count;
	/* 0x08 */ void (*sync_free_cb)(struct TmImage *); /* images only: run by tmRelease when ref_count drops to 0 */
}; /* size = 0xC */

/* An image: a texture (all 0x58 bytes) or a CLUT (the first 0x3C bytes); the
   DMA tag list follows the struct. */
struct TmImage {
	/* 0x00 */ struct TmObject obj;
	/* 0x0C */ unsigned int *tag_list; /* physical address of the DMA tags of each mipmap level */
	/* 0x10 */ int width;
	/* 0x14 */ int height;
	/* 0x18 */ int pixel_format;
	/* 0x1C: the TM_* flags and, in bits 24-26, the mipmap level (the top byte
	   alone is read as `b.level`). */
	/* 0x1C */ union {
		int word;
		struct {
			char pad[3];
			unsigned char level;
		} b;
	} mip;
	/* 0x20 */ int qwords; /* image data size of the first level, in qwords */
	/* 0x24 */ int data_area; /* GS headers and image data, 80 bytes per level before the data */
	/* 0x28 */ int manager; /* manager handle, held with tmDuplicate */
	/* 0x2C */ int base; /* GS local memory address */
	/* 0x30 */ int base_width;
	/* 0x34 */ int alloc_size_request; /* GS block size, for CLUT images */
	/* 0x38 */ int alloc_used; /* allocator generation of the GS block */
	/* 0x3C */ struct TmImage *clut;
	/* 0x40 */ int gs_uv_u;
	/* 0x44 */ int tex0_a; /* TEX0, low word */
	/* 0x48 */ int tex0_b; /* TEX0, high word */
	/* 0x4C */ float st_s;
	/* 0x50 */ float st_t;
	/* 0x54 */ int cache_size; /* GS block size, for textures */
}; /* size = 0x58 */

#define TM_CLUT_SIZE 0x3C /* the part of TmImage a CLUT has */

/*
 * Manager, also the GS memory allocator (in blocks of 256 bytes): images of
 * more than 128 blocks go upward from front_start, the others downward from
 * back_start. Every wrap-around bumps the region's generation, which
 * invalidates the textures cached in it.
 */
typedef struct {
	/* 0x00 */ struct TmObject obj;
	/* 0x0C */ int front_start;
	/* 0x10 */ int back_start;
	/* 0x14 */ int front_next; /* next free address of the front region */
	/* 0x18 */ int back_next; /* lowest used address of the back region */
	/* 0x1C */ int front_gen;
	/* 0x20 */ int back_gen;
} GsAllocCtx; /* size = 0x24 */

/* tm.c */
void *_tmAlloc(int allocSize, int clearSize);

/* tm_image.c */
void *_tmCreateImage(int mgr, int width, int height, int flags, int structSize);
int _tmCalcMipmap(int size, int level);
void *_tmGetImage(TmHandle h);
int _tmChainImage(struct TmImage *img, int base);
int _get_bpp_from_fmt(int fmt);

/* tm_mgr.c */
int _tmGsBitBltWidth(int width, int fmt);
int _tmGsWidth(int width, int fmt);
int _tmGsSize(int width, int height, int fmt);
int _tmGsCheck(GsAllocCtx *ctx, int size);
int _tmGsAlloc(GsAllocCtx *ctx, int *pUsed, int size);
int _tmGsFlush(GsAllocCtx *ctx);

/* tmsettag.c */
void *_tmSetTag_Image(unsigned int *tags, void *dst, int addr, int len, int count, int levels);
void _tmAddTag_TexFlush(void);
void _tmAddTag_LoadImage_head(short dbp, short dbw, short dpsm);
void _tmSetTag_LoadImage_tail(void *dst, int w, int h, int nqw);
void *_tmSetTag_DmaRet(void *tag);
void *_tmSetTag_DmaRef(void *dst, int addr, int len);

#endif /* GUARD_TM_INT_H */
