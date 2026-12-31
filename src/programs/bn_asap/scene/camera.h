/*
 * Camera: scene object holding the view, the projection and the viewport.
 */

#ifndef ASAP_CAMERA_H
#define ASAP_CAMERA_H

#include "programs/bn_asap/scene/object.h"

/* Sets up the view, projection and viewport of the scene. */
class Camera : public Object {
public:
	/* 0x210 */ mat4 view;  /* view basis: world_mat with m0 and m2 negated */
	/* 0x250 */ mat4 view_inv;  /* its inverse, the view matrix */
	/* 0x290 */ vec4 bg_color;  /* background color */
	/* 0x2A0 */ int screen_x;  /* viewport */
	/* 0x2A4 */ int screen_y;
	/* 0x2A8 */ int screen_w;
	/* 0x2AC */ int screen_h;
	/* 0x2B0 */ int flag_back;  /* clear to bg_color (option "BACK") */
	/* 0x2B4 */ float vscreen_z;  /* distance at which a unit is a pixel */
	/* 0x2B8 */ float tan_half_fov_y;  /* tangent of half the vertical field of view */
	/* 0x2BC */ float ref_distance;  /* distance at which ref_half_height fills half the view; nothing reads it */
	/* 0x2C0 */ float ref_half_height;
	/* 0x2C4 */ int tex_lod_offset;  /* texture LOD offset, from the field of view */
	/* 0x2C8 */ int tex_lod_bias;  /* texture LOD bias */

	Camera(Object *parent);
	virtual ~Camera();

	virtual int SetOption(int option, int value);
	virtual int SetOption(int option, float value);
	virtual int SetOption(int option, const string &value);

	void SetBGColor(const vec4 &c);
	void SetViewport(int x, int y, int w, int h);
	void GetViewport(int &x, int &y, int &w, int &h);
	float GetPixelAdjustDepth(float value);
	float GetPixelAdjustScale(float value);
	void ViewSetup(gm_graph &g);
}; /* size = 0x2D0 */

#endif
