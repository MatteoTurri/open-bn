/*
 * gm_texture: GS textures, CLUTs and render buffers of the gm_* graphics layer, as handles of the texture manager
 * (tm.h).
 */

#include "gm_texture.h"
#include "vec.h"

TmHandle gm_texture::g_texture_manager = 0;

/* Creates the texture (and its CLUT, if the pixels are indexed), uploads pixels and palette and returns the handle;
   `bank` goes in the top byte of the format. 0 on failure. */
int gm_texture::new_texture(void *pixels, int psm, int width, int height, void *clut, int clutPsm, int bank)
{
	if (!g_texture_manager)
		return 0;
	int format = psm | (bank << 24);
	int handle = tmCreateTexture(g_texture_manager, width, height, format);
	if (handle <= 0)
		return 0;
	tmUpdateTexture(handle, width, height, format, pixels);
	if (psm == PS2_GS_PSMT8 || psm == PS2_GS_PSMT4) {
		int clutHandle = tmCreateClut(g_texture_manager, psm, clutPsm);
		if (clutHandle == -3) { /* out of memory */
			tmRelease(handle);
			return 0;
		}
		if (!clut) {
			tmRelease(handle);
			return 0;
		}
		/* NOTE: bug: the reference of the creation is never released */
		tmSetClut(handle, clutHandle);
		tmUpdateClut(clutHandle, 1, clut);
	}
	return handle;
}

int gm_texture::new_color_buffer(int width, int height)
{
	if (!g_texture_manager)
		return 0;
	int handle = tmCreateTexture(g_texture_manager, width, height, TM_NO_IMAGE | TM_FLUSH);
	if (handle <= 0)
		return 0;
	return handle;
}

void gm_texture::operator delete(void *p)
{
	if ((unsigned)((char *)p + 1) >= 2) {
		TmHandle clutHandle = tmGetClut((TmHandle)p);
		if (clutHandle)
			tmRelease(clutHandle);
		tmRelease((TmHandle)p);
	}
}

void gm_texture::send()
{
	if (this)
		tmChainTexture((TmHandle)this);
}
