/*
 * Defocus methods: the blur passes and the options.
 */

#include "programs/bn_asap/gfx/gm_graph.h"
#include "programs/bn_asap/scene/defocus.h"
#include "programs/bn_asap/scene/scenefacade.h"
#include "scene/optid.h"

/* Blur weights (rgb, alpha) of the first passes; the later passes repeat the last. */
#define KERNEL_PASSES 5
static float s_defocusKernel[KERNEL_PASSES][4] = {
	{ 1.07f, 1.07f, 1.07f, 0.4f },
	{ 1.05f, 1.05f, 1.05f, 0.55f },
	{ 1.03f, 1.03f, 1.03f, 0.7f },
	{ 1.01f, 1.01f, 1.01f, 0.85f },
	{ 1.005f, 1.005f, 1.005f, 1.0f },
};

Defocus::Defocus(Object *parent) : Object(parent), render_target(0), level(1)
{
	render_target = SceneGetAccumlationBuffer();
	for (int i = 0; i < DEFOCUS_MAX_LEVEL; i++) {
		kernel[i].Set(s_defocusKernel[i < KERNEL_PASSES ? i : KERNEL_PASSES - 1][0],
		    s_defocusKernel[i < KERNEL_PASSES ? i : KERNEL_PASSES - 1][1],
		    s_defocusKernel[i < KERNEL_PASSES ? i : KERNEL_PASSES - 1][2],
		    s_defocusKernel[i < KERNEL_PASSES ? i : KERNEL_PASSES - 1][3]);
	}
}

Defocus::~Defocus()
{}

/* Blurs the screen: `level` times, copies the screen into the color buffer and draws it back tinted by the
   color times kernel[i]. */
void Defocus::DrawThis(gm_graph &g)
{
	if (!visible)
		return;

	for (int i = 0; i < level; i++) {
		g.CopyColorBuffer(render_target[0], GM_DISPLAY_BUFFER, vec4(1.0f, 1.0f, 1.0f, 1.0f));
		g.CopyColorBuffer(GM_DISPLAY_BUFFER, render_target[0], color * kernel[i]);
	}
}

int Defocus::SetOption(int option, int value)
{
	switch (option) {
	case OPT_LEVL:
		level = value;
		if (level > DEFOCUS_MAX_LEVEL)
			level = DEFOCUS_MAX_LEVEL;
		break;
	}
	return Object::SetOption(option, value);
}

int Defocus::SetOption(int option, float value)
{
	return Object::SetOption(option, value);
}

int Defocus::SetOption(int option, const string &value)
{
	return Object::SetOption(option, value);
}

int Defocus::GetOption(int option, int &value) const
{
	return Object::GetOption(option, value);
}

int Defocus::GetOption(int option, float &value) const
{
	return Object::GetOption(option, value);
}

int Defocus::GetOption(int option, string &value) const
{
	return Object::GetOption(option, value);
}
