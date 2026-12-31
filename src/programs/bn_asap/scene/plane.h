/*
 * Plane: scene object drawing one textured quad: flat, edge-faded or with margins (9-slice).
 */

#ifndef ASAP_PLANE_H
#define ASAP_PLANE_H

#include "programs/bn_asap/scene/object.h"

/* Plane::flags. */
#define PLANE_DIRTY         0x00000001  /* set by every change of the shape; nothing reads it */
#define PLANE_TEX_NONPOW2   0x00000100  /* the texture is not a power of two */
#define PLANE_EDGE_FADE     0x00000200  /* edge-faded quad, option "FDEG" */
#define PLANE_MARGINS       0x00000400  /* 9-slice quad, options "MGN"/"MGNT" */
#define PLANE_DEBUG_TEXTURE 0x80000000  /* option "DBG": show the packet buffers as a texture */

#define PLANE_FADE_RINGS    3  /* rings of the faded edge */
#define PLANE_FADE_SEGMENTS 8  /* points of the arc of a faded corner, the two ends aside */
#define PLANE_FADE_WIDTH    0.1f

/* Vertices of the faded quad: the middle band, the top and the bottom edge, and the four corners. */
#define PLANE_BAND_VERTICES   ((PLANE_FADE_RINGS + 1) * 4)
#define PLANE_EDGE_VERTICES   ((PLANE_FADE_RINGS + 1) * 2)
#define PLANE_ARC_VERTICES    ((PLANE_FADE_SEGMENTS + 2) * 2)
#define PLANE_CORNER_VERTICES (PLANE_FADE_RINGS * PLANE_ARC_VERTICES)
#define PLANE_FADED_VERTICES  (PLANE_BAND_VERTICES + 2 * PLANE_EDGE_VERTICES + 4 * PLANE_CORNER_VERTICES)

class Plane : public Object {
public:
	/* 0x210 */ int flags;  /* PLANE_* */
	/* 0x214 */ int unk_214;  /* only set to 10000 */
	/* 0x218 */ int display_list;  /* always 0: the plane is drawn directly */
	/* 0x21C */ int texture;  /* tm handle, option "TEX" */
	/* 0x220 */ float margins[4];  /* 9-slice margins (left, right, top, bottom), option "MGN" */
	/* 0x230 */ float margins_uv[4];  /* 9-slice margins in uv, option "MGNT" */
	/* 0x240 */ int color_set;  /* always 1; nothing reads it */
	/* 0x244 */ float quad_color[4];  /* vertex color of the flat quad */

	static float aR[PLANE_FADE_RINGS + 1];  /* radius of each ring of the faded edge */

	Plane(Object *parent);
	virtual ~Plane();

	virtual int SetOption(int option, int value);
	virtual int SetOption(int option, float value);
	virtual int SetOption(int option, const string &value);
	virtual int SetOption(int option, const void *data);
	virtual int GetOption(int option, int &value) const;
	virtual int GetOption(int option, float &value) const;
	virtual int GetOption(int option, string &value) const;
	virtual int GetOption(int option, void *data, unsigned int size) const;
	virtual void DrawThis(gm_graph &g);
	virtual void SetColor(float r, float g, float b, float a);

	void DrawShape(gm_graph &g);
}; /* size = 0x260 */

#endif
