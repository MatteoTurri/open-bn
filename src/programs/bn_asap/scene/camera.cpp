/*
 * Camera methods: options, viewport and ViewSetup, which loads the projection and view matrices.
 */

#include "programs/bn_asap/scene/camera.h"
#include "programs/bn_asap/gfx/gm_graph.h"
#include "programs/bn_asap/scene/scene.h"
#include "scene/optid.h"

#define CAMERA_NEAR 0.5f
#define CAMERA_FAR  32768.0f

Camera::Camera(Object *parent) : Object(parent)
{
	view.Set(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	view_inv.Set(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
	bg_color.Set(0.0f, 0.0f, 0.0f, 0.0f);
	screen_x = 0;
	screen_y = 0;
	screen_w = GM_DEFAULT_WIDTH;
	screen_h = GM_DEFAULT_HEIGHT;
	flag_back = 1;
	vscreen_z = 500.0f;

	((Scene *)scene)->RefCamera(this);

	tan_half_fov_y = screen_h * 0.5f / vscreen_z;
	ref_half_height = 100.0f;
	ref_distance = ref_half_height / tan_half_fov_y;
	tex_lod_offset = 10;
	tex_lod_bias = 0;
}

Camera::~Camera()
{}

int Camera::SetOption(int option, int value)
{
	switch (option) {
	case OPT_BACK:
		flag_back = value != 0;
		return 1;
	}
	return Object::SetOption(option, value);
}

int Camera::SetOption(int option, float value)
{
	return Object::SetOption(option, value);
}

int Camera::SetOption(int option, const string &value)
{
	return Object::SetOption(option, value);
}

void Camera::SetBGColor(const vec4 &c)
{
	bg_color = c;
}

void Camera::SetViewport(int x, int y, int w, int h)
{
	screen_x = x;
	screen_y = y;
	screen_w = w;
	screen_h = h;
}

void Camera::GetViewport(int &x, int &y, int &w, int &h)
{
	x = screen_x;
	y = screen_y;
	w = screen_w;
	h = screen_h;
}

/* The depth at which a unit is `value` pixels of the screen; -1 for 0. */
float Camera::GetPixelAdjustDepth(float value)
{
	if (value == 0.0f)
		return -1.0f;
	return vscreen_z / value;
}

float Camera::GetPixelAdjustScale(float value)
{
	return value / vscreen_z;
}

void Camera::ViewSetup(gm_graph &g)
{
	view = mat4(-world_mat.m0, world_mat.m1, -world_mat.m2, world_mat.m3);
	view_inv = inverse(view);

	g.MatrixMode(GM_MATRIX_PROJECTION);
	g.LoadIdentity();
	tan_half_fov_y = screen_h * 0.5f / vscreen_z;
	g.LoadMatrix(mat4_perspective_tan(tan_half_fov_y, (float)screen_w / screen_h, CAMERA_NEAR, CAMERA_FAR));
	g.Enable(GM_CLIP, true);

	tex_lod_offset = (int)(-logf(screen_w * 128.0f / (tan_half_fov_y * 128.0f * 2.0f)) / logf(2.0f) * 16.0f);
	g.TexLodFunc(0, 0, tex_lod_offset + tex_lod_bias);

	g.MatrixMode(GM_MATRIX_VIEW);
	g.LoadIdentity();
	g.MultMatrix(view_inv);

	g.Viewport(screen_x, screen_y, screen_w, screen_h);

	if (flag_back)
		g.ClearColor(bg_color);
	g.ClearDepth(1.0f);
	g.ClearStencil(0);
}
