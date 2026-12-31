/*
 * Texture manager API (tm*): managers, textures and CLUTs.
 * Objects are handled through int handles: a value <= 0 is an error code
 * (-3 allocation failed, ...), anything else points to the internal struct;
 * the functions do not check them. Every object is reference counted (tmDuplicate/tmRelease).
 */

#ifndef GUARD_TM_H
#define GUARD_TM_H

/* The pixel formats PS2_GS_PSM* of the texture flags. */
#include <linux/ps2/gs.h>

/* Texture flags (tmCreateTexture, tmUpdateTexture; also the image mode word, TmImage::mip): the pixel
   format in the low byte, the mipmap levels - 1 in bits 24..26, and: */
#define TM_FLUSH 0x20000000  /* flush the GS allocator before chaining */
#define TM_USER_IMAGE 0x40000000  /* the image data is sent from the caller's buffer */
#define TM_NO_IMAGE 0x80000000  /* no image data */

#ifdef __cplusplus
extern "C" {
#endif

typedef int TmHandle;

/* Object memory allocator, set by tmInitialize. */
struct TmInitInfo {
	void *(*allocFn)(unsigned int size);
	void (*freeFn)(void *ptr);
};

TmHandle tmCreateClut(TmHandle mgr, int fmt, int flags);
int tmUpdateClut(TmHandle clut, int swizzle, void *data);

int tmInitialize(struct TmInitInfo *info);
void tmShutdown(void);
TmHandle tmDuplicate(TmHandle h);
int tmRelease(TmHandle h);
void tmSync(void);

int tmGetWidth(TmHandle h);
int tmGetHeight(TmHandle h);
int tmGetPixelFormat(TmHandle h);
int tmGetMipmapLevel(TmHandle h);
int tmGetBase(TmHandle h);
int tmGetBaseWidth(TmHandle h);

TmHandle tmCreateManager(int frontSize, int backSize);

TmHandle tmCreateTexture(TmHandle mgr, int width, int height, unsigned int flags);
int tmUpdateTexture(TmHandle h, int width, int height, unsigned int flags, void *data);
int tmChainTexture(TmHandle h);
void tmSetClut(TmHandle h, TmHandle clut);
TmHandle tmGetClut(TmHandle h);
int tmGetClutBase(TmHandle h);
void tmGetGsFRAME(TmHandle h, unsigned int *out);
void tmGetGsTEX0(TmHandle h, unsigned int *out);
void tmGetGsUV(TmHandle h, unsigned int *out);
void tmGetGsST(TmHandle h, float *out);
int tmIsNonPow2(TmHandle h);

#ifdef __cplusplus
}
#endif

#endif /* GUARD_TM_H */
