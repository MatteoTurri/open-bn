/*
 * gm_texture is never instantiated: a gm_texture* is an opaque handle of the texture manager (tm.h). The factories
 * are static.
 */

#ifndef GM_TEXTURE_H
#define GM_TEXTURE_H

#include "programs/bn_asap/gfx/tm.h"

class gm_texture {
public:
	static int new_texture(void *pixels, int psm, int width, int height, void *clut, int clutPsm, int bank);
	static int new_color_buffer(int width, int height);

	void operator delete(void *p);
	void send();

	static TmHandle g_texture_manager;
};

#endif
