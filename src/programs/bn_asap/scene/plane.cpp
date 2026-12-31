/*
 * Plane methods: the vertices of the three quad styles (flat, edge-faded, 9-slice), drawing and options.
 */

#include "programs/bn_asap/gfx/gm_graph.h"
#include "programs/bn_asap/gfx/tm.h"
#include "programs/bn_asap/scene/plane.h"
#include "programs/bn_asap/scene/optid_asap.h"

static gmVertexPNCT s_flatQuad[4] = {
	{ -0.5f, 0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 0.0f },
	{ -0.5f, -0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 1.0f },
	{ 0.5f, 0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 1.0f, 0.0f },
	{ 0.5f, -0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 1.0f, 1.0f },
};

/* Three strips of 8 vertices: the left, middle and right columns of the 9-slice. */
static gmVertexPNCT s_marginedQuad[24] = {
	{ -0.5f, 0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 0.0f },
	{ -0.5f, 0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 0.0f },
	{ -0.5f, 0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 0.0f },
	{ -0.5f, 0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 0.0f },
	{ -0.5f, -0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 1.0f },
	{ -0.5f, -0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 1.0f },
	{ -0.5f, -0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 1.0f },
	{ -0.5f, -0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 1.0f },
	{ -0.5f, 0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 0.0f },
	{ 0.5f, 0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 1.0f, 0.0f },
	{ -0.5f, 0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 0.0f },
	{ 0.5f, 0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 1.0f, 0.0f },
	{ -0.5f, -0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 1.0f },
	{ 0.5f, -0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 1.0f, 1.0f },
	{ -0.5f, -0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 1.0f },
	{ 0.5f, -0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 1.0f, 1.0f },
	{ 0.5f, 0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 1.0f, 0.0f },
	{ 0.5f, 0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 1.0f, 0.0f },
	{ 0.5f, 0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 1.0f, 0.0f },
	{ 0.5f, 0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 1.0f, 0.0f },
	{ 0.5f, -0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 1.0f, 1.0f },
	{ 0.5f, -0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 1.0f, 1.0f },
	{ 0.5f, -0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 1.0f, 1.0f },
	{ 0.5f, -0.5f, 0.0f, 0.0f, 0.0f, 1.0f, 0xFFFFFFFFu, 1.0f, 1.0f },
};

/* Builds the shared vertices of the faded quad at startup. */
class PlaneInit {
public:
	PlaneInit();
};

static PlaneInit s_planeInit;

static gmVertexPNCT s_edgeFadedQuad[PLANE_FADED_VERTICES];

float Plane::aR[PLANE_FADE_RINGS + 1];

#define PLANE_FADED_VERTEX(p, px, py, pa)		\
	{						\
		(p)->x = (px);				\
		(p)->y = (py);				\
		(p)->color.c[3] = (pa);		\
		(p)->u = (px) + 0.5f;			\
		(p)->v = 0.5f - (py);			\
	}

static void BuildArcTable(const float *src, int n, int m, float *dc, float *ds);

PlaneInit::PlaneInit()
{
	/* Alpha of each ring of the faded edge: a quarter of a sine. */
	static const unsigned char alpha[PLANE_FADE_RINGS + 1] = { 0, 127, 220, 255 };
	const float fade = PLANE_FADE_WIDTH;
	float dc[PLANE_CORNER_VERTICES];
	float ds[PLANE_CORNER_VERTICES];

	for (int i = 0; i < PLANE_FADED_VERTICES; i++) {
		s_edgeFadedQuad[i].z = 0.0f;
		s_edgeFadedQuad[i].color.c[0] = s_edgeFadedQuad[i].color.c[1] = s_edgeFadedQuad[i].color.c[2] = 255;
		s_edgeFadedQuad[i].nx = 0.0f;
		s_edgeFadedQuad[i].ny = 0.0f;
		s_edgeFadedQuad[i].nz = 1.0f;
	}

	for (int i = 0; i < PLANE_FADE_RINGS + 1; i++)
		Plane::aR[i] = fade - i * fade / PLANE_FADE_RINGS;

	gmVertexPNCT *s = s_edgeFadedQuad;

	/* The middle band, with the left and right edges. */
	{
		gmVertexPNCT *p = s;
		gmVertexPNCT *q = s + PLANE_BAND_VERTICES;
		for (int i = 0; i < PLANE_FADE_RINGS + 1; i++) {
			float t = i * fade / PLANE_FADE_RINGS;
			PLANE_FADED_VERTEX(p, -0.5f + t, 0.5f - fade, alpha[i])
			p++;
			q--;
			PLANE_FADED_VERTEX(q, 0.5f - t, -0.5f + fade, alpha[i])
			PLANE_FADED_VERTEX(p, -0.5f + t, -0.5f + fade, alpha[i])
			p++;
			q--;
			PLANE_FADED_VERTEX(q, 0.5f - t, 0.5f - fade, alpha[i])
		}
	}
	s += PLANE_BAND_VERTICES;

	/* The top and the bottom edge. */
	{
		gmVertexPNCT *p = s;
		gmVertexPNCT *q = s + PLANE_EDGE_VERTICES;
		for (int i = 0; i < PLANE_FADE_RINGS + 1; i++) {
			float t = i * fade / PLANE_FADE_RINGS;
			PLANE_FADED_VERTEX(p, 0.5f - fade, 0.5f - t, alpha[i])
			p++;
			PLANE_FADED_VERTEX(q, -0.5f + fade, -0.5f + t, alpha[i])
			q++;
			PLANE_FADED_VERTEX(p, -0.5f + fade, 0.5f - t, alpha[i])
			p++;
			PLANE_FADED_VERTEX(q, 0.5f - fade, -0.5f + t, alpha[i])
			q++;
		}
	}
	s += 2 * PLANE_EDGE_VERTICES;

	/* The four corners: quarter rings around the inner square */
	gmInitSinTable();
	BuildArcTable(Plane::aR, PLANE_FADE_RINGS - 1, PLANE_FADE_SEGMENTS, dc, ds);
	gmVertexPNCT *p = s;
	gmVertexPNCT *q = s + 2 * PLANE_CORNER_VERTICES;
	gmVertexPNCT *r = s + 3 * PLANE_CORNER_VERTICES;
	gmVertexPNCT *w = s + 3 * PLANE_CORNER_VERTICES;
	const float *pc = dc;
	const float *ps = ds;
	for (int i = 0; i < PLANE_FADE_RINGS; i++) {
		for (int j = 0; j < PLANE_FADE_SEGMENTS + 2; j++) {
			float c0 = *pc++;
			float s0 = *ps++;
			float c1 = *pc++;
			float s1 = *ps++;
			PLANE_FADED_VERTEX(p, -0.5f + fade - c0, 0.5f - fade + s0, alpha[i])
			p++;
			PLANE_FADED_VERTEX(p, -0.5f + fade - c1, 0.5f - fade + s1, alpha[i + 1])
			p++;
			PLANE_FADED_VERTEX(w, 0.5f - fade + c0, -0.5f + fade - s0, alpha[i])
			w++;
			PLANE_FADED_VERTEX(w, 0.5f - fade + c1, -0.5f + fade - s1, alpha[i + 1])
			w++;
			q--;
			PLANE_FADED_VERTEX(q, -0.5f + fade - c1, -0.5f + fade - s1, alpha[i + 1])
			q--;
			PLANE_FADED_VERTEX(q, -0.5f + fade - c0, -0.5f + fade - s0, alpha[i])
			r--;
			PLANE_FADED_VERTEX(r, 0.5f - fade + c1, 0.5f - fade + s1, alpha[i + 1])
			r--;
			PLANE_FADED_VERTEX(r, 0.5f - fade + c0, 0.5f - fade + s0, alpha[i])
		}
	}
}

Plane::Plane(Object *parent) : Object(parent)
{
	color_set = 1;
	quad_color[0] = 0.0f;
	quad_color[1] = 0.0f;
	quad_color[2] = 0.0f;
	quad_color[3] = 0.0f;
	flags = PLANE_DIRTY;
	unk_214 = 10000;
	display_list = 0;
	texture = 0;
	margins[0] = margins[1] = 0.0f;
	margins[2] = margins[3] = 0.0f;
	margins_uv[0] = margins_uv[1] = 0.0f;
	margins_uv[2] = margins_uv[3] = 0.0f;
}

Plane::~Plane()
{
	if (texture)
		tmRelease(texture);
}

/* Shows the display and heap buffers of the graph's packet as a texture of 512 indexed pixels. */
static inline void UpdateDebugTexture(gm_graph &g, int &texture)
{
	int tex = texture;
	if (!tex) {
		unsigned int colors[256];
		colors[0] = 0x800000FF;
		colors[255] = 0x8000FFFF;
		int mgr = g.GetTextureManager();
		tex = tmCreateTexture(mgr, 512, 1, TM_FLUSH | PS2_GS_PSMT8);
		/* NOTE: bug: the reference of the creation is never released */
		int clut = tmCreateClut(mgr, PS2_GS_PSMT8, 0);
		tmSetClut(tex, clut);
		tmUpdateClut(clut, 1, colors);
		texture = tex;
		if (!tex)
			return;
	}
	{
		char pixels[2][256];
		g.GetPacket().render_dbuf(pixels[0], 256);
		g.GetPacket().render_heap(pixels[1], 256);
		int width = tmGetWidth(tex);
		int height = tmGetHeight(tex);
		tmUpdateTexture(tex, width, height, tmGetPixelFormat(tex), pixels);
	}
}

void Plane::DrawThis(gm_graph &g)
{
	if (!visible)
		return;

	if (flags & PLANE_TEX_NONPOW2) {
		g.Enable(GM_TEXTURE_FIT, true);
		g.TexWrap(GM_WRAP_REGION_CLAMP, GM_WRAP_REGION_CLAMP);
	} else {
		g.Enable(GM_TEXTURE_FIT, false);
		g.TexWrap(GM_WRAP_CLAMP, GM_WRAP_CLAMP);
	}
	g.Enable(GM_TEXTURE, texture != 0);
	g.SetTexture(texture);
	g.Diffuse(color);

	for (int i = 0; i < 4; i++) {
		s_flatQuad[i].color.c[0] = (unsigned int)(quad_color[0] * 255.0f);
		s_flatQuad[i].color.c[1] = (unsigned int)(quad_color[1] * 255.0f);
		s_flatQuad[i].color.c[2] = (unsigned int)(quad_color[2] * 255.0f);
		s_flatQuad[i].color.c[3] = (unsigned int)(quad_color[3] * 255.0f);
	}
	DrawShape(g);

	if (flags & PLANE_DEBUG_TEXTURE)
		UpdateDebugTexture(g, texture);
}

void Plane::DrawShape(gm_graph &g)
{
	g.BlendFunc(blend_mode);

	if (!(flags & PLANE_MARGINS)) {
		if (!(flags & PLANE_EDGE_FADE)) {
			g.SetArrays(s_flatQuad, GM_VERTEX_PNCT, 4, 1, 0);
			g.DrawArrays(GM_PRIM_TRIANGLE_STRIP, 0, 4, 1);
		} else {
			g.SetArrays(s_edgeFadedQuad, GM_VERTEX_PNCT, PLANE_FADED_VERTICES, 1, 0);
			/* The middle band, the top and the bottom edge, then the four corners. */
			g.DrawArrays(GM_PRIM_TRIANGLE_STRIP, 0, PLANE_BAND_VERTICES, 1);
			int start = PLANE_BAND_VERTICES;
			int count = PLANE_EDGE_VERTICES;
			int number = 2;
			g.DrawArrays(GM_PRIM_TRIANGLE_STRIP, start, count, number);
			start += count * number;
			count = PLANE_ARC_VERTICES;
			number = PLANE_FADE_RINGS * 4;
			g.DrawArrays(GM_PRIM_TRIANGLE_STRIP, start, count, number);
		}
	} else {
		float colX[4] = { -0.5f, margins[0] + -0.5f, 0.5f - margins[1], 0.5f };
		float rowY[4] = { 0.5f, 0.5f - margins[2], margins[3] + -0.5f, -0.5f };
		float colU[4] = { 0.0f, margins_uv[0] + 0.0f, 1.0f - margins_uv[1], 1.0f };
		float rowV[4] = { 0.0f, margins_uv[2] + 0.0f, 1.0f - margins_uv[3], 1.0f };

		int n = 0;
		for (int strip = 0; strip < 3; strip++) {
			for (int i = 0; i < 8; i++) {
				gmVertexPNCT *out = &s_marginedQuad[n];
				int cx = strip + (i & 1);
				int cy = i / 2;
				out->x = colX[cx];
				out->y = rowY[cy];
				out->u = colU[cx];
				out->v = rowV[cy];
				n++;
			}
		}
		g.SetArrays(s_marginedQuad, GM_VERTEX_PNCT, 24, 1, 0);
		g.DrawArrays(GM_PRIM_TRIANGLE_STRIP, 0, 8, 3);
	}
}

void Plane::SetColor(float r, float g, float b, float a)
{
	quad_color[0] = r;
	quad_color[1] = g;
	quad_color[2] = b;
	quad_color[3] = a;
	Object::SetColor(r, g, b, a);
	color_set = 1;
}

int Plane::SetOption(int option, int value)
{
	switch (option) {
	case OPT_ALPH:
		if (value == blend_mode)
			return 1;
		flags |= PLANE_DIRTY;
		break;
	case OPT_TEX:
		if (value == texture)
			return 1;
		flags &= ~PLANE_TEX_NONPOW2;
		if (texture)
			tmRelease(texture);
		if (value) {
			tmDuplicate(value);
			if (tmIsNonPow2(value))
				flags |= PLANE_TEX_NONPOW2;
		}
		texture = value;
		flags |= PLANE_DIRTY;
		return 1;
	case OPT_FDEG: {
		int newFlags = value ? (flags | PLANE_EDGE_FADE) : (flags & ~PLANE_EDGE_FADE);
		if (newFlags == flags)
			return 1;
		flags = newFlags | PLANE_DIRTY;
		return 1;
	}
	case OPT_DBG:
		if (texture)
			tmRelease(texture);
		texture = 0;
		flags |= PLANE_DEBUG_TEXTURE;
		return 1;
	}
	return Object::SetOption(option, value);
}

int Plane::SetOption(int option, float value)
{
	return Object::SetOption(option, value);
}

int Plane::SetOption(int option, const string &value)
{
	return Object::SetOption(option, value);
}

int Plane::SetOption(int option, const void *data)
{
	const float *values = (const float *)data;

	switch (option) {
	case OPT_MGN:
		margins[0] = values[0];
		margins[1] = values[1];
		margins[2] = values[2];
		margins[3] = values[3];
		flags |= PLANE_MARGINS | PLANE_DIRTY;
		return 1;
	case OPT_MGNT:
		margins_uv[0] = values[0];
		margins_uv[1] = values[1];
		margins_uv[2] = values[2];
		margins_uv[3] = values[3];
		flags |= PLANE_MARGINS | PLANE_DIRTY;
		return 1;
	}
	return Object::SetOption(option, data);
}

int Plane::GetOption(int option, int &value) const
{
	switch (option) {
	case OPT_TEX:
		value = texture;
		return 1;
	case OPT_FDEG:
		value = (flags & PLANE_EDGE_FADE) != 0;
		return 1;
	}
	return Object::GetOption(option, value);
}

int Plane::GetOption(int option, float &value) const
{
	return Object::GetOption(option, value);
}

int Plane::GetOption(int option, string &value) const
{
	return Object::GetOption(option, value);
}

int Plane::GetOption(int option, void *data, unsigned int size) const
{
	float *values = (float *)data;

	switch (option) {
	case OPT_MGN:
		if (size < sizeof(margins))
			return 0;
		values[0] = margins[0];
		values[1] = margins[1];
		values[2] = margins[2];
		values[3] = margins[3];
		return 1;
	case OPT_MGNT:
		if (size < sizeof(margins_uv))
			return 0;
		values[0] = margins_uv[0];
		values[1] = margins_uv[1];
		values[2] = margins_uv[2];
		values[3] = margins_uv[3];
		return 1;
	}
	return Object::GetOption(option, data, size);
}

/* Cosines and sines of n + 1 pairs of rings over a quarter turn of m + 1 steps, times the radii src. */
static void BuildArcTable(const float *src, int n, int m, float *dc, float *ds)
{
	float *pc;
	float *ps;
	int i, j;

	pc = dc;
	ps = ds;
	for (i = 0; i < n + 1; i++) {
		pc[0] = src[i];
		pc[1] = src[i + 1];
		pc += (m + 2) * 2;
		ps[0] = 0.0f;
		ps[1] = 0.0f;
		ps += (m + 2) * 2;
	}

	dc += 2;
	ds += 2;
	for (j = 1; j < m + 1; j++) {
		pc = dc;
		ps = ds;
		for (i = 0; i < n + 1; i++) {
			int a = (j << 14) / (m + 1); /* 1 << 14: a quarter turn */

			pc[0] = src[i] * gmGetTableCos(a);
			pc[1] = src[i + 1] * gmGetTableCos(a);
			ps[0] = src[i] * gmGetTableSin(a);
			ps[1] = src[i + 1] * gmGetTableSin(a);
			pc += (m + 2) * 2;
			ps += (m + 2) * 2;
		}
		dc += 2;
		ds += 2;
	}

	pc = dc;
	ps = ds;
	for (i = 0; i < n + 1; i++) {
		pc[0] = 0.0f;
		pc[1] = 0.0f;
		pc += (m + 2) * 2;
		ps[0] = src[i];
		ps[1] = src[i + 1];
		ps += (m + 2) * 2;
	}
}
