/*
 * gm_graph methods: the state setters, flush_state() with the writers of the GS registers and of the VU1 state, and
 * the draw calls.
 */

#include <stdio.h>
#include <string.h>
#include <linux/ps2/dev.h>
#include <linux/ps2/ee.h>
#include <linux/ps2/gs.h>
#include "programs/bn_asap/gfx/tm.h"
#include "vec.h"
#include "gm_graph.h"
#include "gm_texture.h"

/* Bits of gm_graph::fState. */
#define GM_STATE_INIT  1
#define GM_STATE_FRAME 2  /* between Start and Finish or SwapBuffers */

/* Bits of gm_graph::fDirtyMatrix after those of the matrix modes. */
#define GM_DIRTY_LIGHT0 0x10000  /* GM_DIRTY_LIGHT0 << light */
#define GM_DIRTY_LIGHTS 0xFFFF0000

/* Bits of gm_graph::fDirtyState: what flush_state() has to send. */
#define GM_DIRTY_FRAME         0x1
#define GM_DIRTY_VSH_OPTIONS   0x2
#define GM_DIRTY_FOG           0x4
#define GM_DIRTY_AMBIENT       0x8
#define GM_DIRTY_COLOR         0x10
#define GM_DIRTY_DIFFUSE       0x20
#define GM_DIRTY_SPECULAR      0x40
#define GM_DIRTY_EMISSION      0x80
#define GM_DIRTY_TEXCROP       0x100
#define GM_DIRTY_TEXTURE       0x1000
#define GM_DIRTY_COLOR_BUFFER  0x2000
#define GM_DIRTY_DEPTH_BUFFER  0x4000
#define GM_DIRTY_VERTEX_SHADER 0x8000
#define GM_DIRTY_SCISSOR       0x10000
#define GM_DIRTY_FOG_COLOR     0x20000
#define GM_DIRTY_PRMODE        0x40000
#define GM_DIRTY_DITHER        0x80000
#define GM_DIRTY_BLEND         0x100000
#define GM_DIRTY_TEST          0x200000
#define GM_DIRTY_TEXFUNC       0x400000
#define GM_DIRTY_TEXFILTER     0x800000
#define GM_DIRTY_TEXWRAP       0x1000000

/* VU1 data addresses of the vertices, relative to the current half of the VIF1 double buffer (in quadwords). */
enum {
	VU_VERTEX_POSITIONS = 2,
	VU_VERTEX_NORMALS = 52,
	VU_VERTEX_COLORS = 102,
	VU_VERTEX_TEXCOORDS = 152
};

/* VU1 data addresses of the state that flush_vsh_state() sends (in quadwords). */
enum {
	VU_OPTIONS = 67,
	VU_COLOR,
	VU_DIFFUSE,
	VU_SPECULAR,
	VU_EMISSION,  /* NOTE: bug: the program reads it at 70 */
	VU_AMBIENT,  /* NOTE: bug: the program reads it at 71 */
	VU_TEXCROP,  /* NOTE: bug: the program reads it at 72, with the scale in x and y */
	VU_EYE,
	VU_MODEL = 80,
	VU_VIEW = 84,
	VU_PROJECTION = 88,
	VU_VIEWPORT = 92,
	VU_LIGHT_DIRECTIONS = 96,
	VU_LIGHT_COLORS = 100,
	VU_TEXTURE_MATRIX = 104
};

/* Entry points of the VU1 microprogram (MSCAL). */
#define VSH_LOAD_VERTICES 4
#define VSH_COMMAND       6

/* First word of a VSH_COMMAND packet. */
#define VSH_COMMAND_STATE 1
#define VSH_COMMAND_DRAW  2

/* The alpha 1.0 of the GS. */
#define GS_ALPHA_ONE 128

#define VERTEX_BLOCK 48  /* vertices in the VU1 memory */

/* VIF UNPACK commands by format, and the flags of their address. */
#define VIF_UNPACK_V2_32 (PS2_VIF_UNPACK | 4)
#define VIF_UNPACK_V3_32 (PS2_VIF_UNPACK | 8)
#define VIF_UNPACK_V4_32 (PS2_VIF_UNPACK | 12)
#define VIF_UNPACK_V4_8  (PS2_VIF_UNPACK | 14)
#define VIF_UNPACK_UNSIGNED 0x4000
#define VIF_UNPACK_TOPS     0x8000  /* relative to the double buffer */

/* The low and the high word of a PACKED GIF tag, the last of its packet. */
#define GIF_TAG_LO(nloop) ((nloop) | 1 << PS2_GIFTAG_EOP_THOFFSET)
#define GIF_TAG_HI(pre, prim, nreg) \
	((int)(PS2_GIFTAG_SET_TOPHALF(0, 0, pre, prim, PS2_GIFTAG_FLG_PACKED, nreg) >> 32))

/* Fields of the GS PRMODE and TEST registers. */
#define GS_PRMODE_IIP         (1 << 3)
#define GS_PRMODE_TME         (1 << 4)
#define GS_PRMODE_FGE         (1 << 5)
#define GS_PRMODE_ABE         (1 << 6)
#define GS_PRMODE_AA1         (1 << 7)
#define GS_TEST_AREF_SHIFT    4
#define GS_TEST_AFAIL_FB_ONLY (PS2_GS_TEST_AFAIL_FB_ONLY << 12)  /* write only the color */
#define GS_TEST_DATE          (1 << 14)
#define GS_TEST_DATM          (1 << 15)
#define GS_TEST_ZTE_SHIFT     16

/* The VU1 microprogram of the default vertex shader, as a VIF packet: gm_vu1_prog.dsm. */
static unsigned char s_vu1Program[] __attribute__((aligned(16))) = {
#include "../../../../build/vu/bn_asap_vu1_prog.inc"
};

/* GS ALPHA register (A, B, C, D) by blend mode: the low byte of BlendFunc(). */
static signed char s_blendTable[] = { 10, 68, 72, 66, 74, -119, 70, 73, -127, 65 };

/* GS TEST register by compare function: ATE and ATST, ZTE and ZTST. */
static signed char s_alphaTestTable[8] = { 0x01, 0x05, 0x09, 0x07, 0x0d, 0x0f, 0x0b, 0x03 };
static signed char s_depthTestTable[8] = { 0x01, 0x07, 0x05, 0x05, 0x07, 0x07, 0x05, 0x03 };

/* Vertices that two consecutive blocks share, by primitive kind. */
static unsigned char s_primOverlap[8] = { 0, 0, 1, 2, 2, 2, 0, 0 };

gm_graph::gm_graph()
{
	fState = 0;
	fDefaultVertexShader = 0;
}

gm_graph::~gm_graph()
{
	Term();
}

int gm_graph::Init(int dbufSize, int heapSize)
{
	if (fState)
		Term();
	fState |= GM_STATE_INIT;
	fPacket.init(dbufSize, heapSize);
	fDisp.init(0);
	fDefaultVertexShader = CreateVertexShader(s_vu1Program, sizeof(s_vu1Program));
	reset_state();
	return 1;
}

void gm_graph::Term()
{
	if (!fState)
		return;
	fState = 0;
	DeleteVertexShader(fDefaultVertexShader);
	fDefaultVertexShader = 0;
	fDisp.term();
	fPacket.term();
}

void gm_graph::SetWindow(int x, int y, int width, int height, float near, float far)
{}

void gm_graph::SetTextureManager(int manager)
{
	gm_texture::g_texture_manager = manager;
}

int gm_graph::GetTextureManager()
{
	return gm_texture::g_texture_manager;
}

void gm_graph::Start()
{
	if (fState & GM_STATE_FRAME)
		return;
	fState |= GM_STATE_FRAME;
	fDisp.update();
	fDirtyState |= GM_DIRTY_FRAME | GM_DIRTY_COLOR_BUFFER | GM_DIRTY_DEPTH_BUFFER | GM_DIRTY_PRMODE | GM_DIRTY_TEST;
	fDirtyState |= GM_DIRTY_TEXTURE | GM_DIRTY_TEXFILTER | GM_DIRTY_TEXWRAP;
	fDirtyState |= GM_DIRTY_BLEND;
	flush_state();
}

void gm_graph::Finish()
{
	if (fState & GM_STATE_FRAME) {
		fState &= ~GM_STATE_FRAME;
		fDirtyState |= GM_DIRTY_FRAME;
		flush_state();
		fPacket.send();
	}
}

void gm_graph::Flush()
{
	flush_state();
}

void gm_graph::SwapBuffers()
{
	if (fState & GM_STATE_FRAME) {
		fState &= ~GM_STATE_FRAME;
		fDirtyState |= GM_DIRTY_FRAME;
		flush_state();
		fPacket.send();
	}
	fPacket.flip();
}

void gm_graph::SetPixelOffset(float x, float y)
{}

/* Fills the viewport of the color and depth buffers with a sprite. */
void gm_graph::Clear()
{
	flush_state();

	int *start = fPacket.begin_packet();
	int *p = start;
	p[0] = 0;
	p[1] = 0;
	p[2] = PS2_VIF_SET_CODE(0, 0, PS2_VIF_FLUSH, 0);
	p[3] = PS2_VIF_SET_CODE(6, 0, PS2_VIF_DIRECT, 0);
	p += 4;
	p[0] = GIF_TAG_LO(1);
	p[1] = GIF_TAG_HI(1, PS2_GS_PRIM_PRIM_SPRITE, 5);
	p[2] = PS2_GIFTAG_REGS_AD | PS2_GIFTAG_REGS_AD << 4 | PS2_GIFTAG_REGS_RGBAQ << 8 | PS2_GIFTAG_REGS_XYZF2 << 12
	    | PS2_GIFTAG_REGS_XYZF2 << 16;
	p[3] = 0;
	p += 4;
	((__u64 *)p)[0] = 0;
	((__u64 *)p)[1] = PS2_GS_PRMODE;
	((__u64 *)p)[2] = PS2_GS_SETREG_TEST(0, 0, 0, 0, 0, 0, PS2_GS_TEST_ZTE_ON, PS2_GS_TEST_ZTST_ALWAYS);
	((__u64 *)p)[3] = PS2_GS_TEST_1;
	p += 8;
	p[0] = (int)(fClear.color.x * 255.0f);
	p[1] = (int)(fClear.color.y * 255.0f);
	p[2] = (int)(fClear.color.z * 255.0f);
	p[3] = (int)(fClear.color.w * 128.0f);
	p += 4;
	const gm_window *disp = &fDisp;
	int x = disp->m_offsetX1;
	int y = disp->m_offsetY1;
	int depth = (int)(((1 << disp->m_zbufAlign) - 1) * (1.0f - fClear.depth) * 16.0f);
	p[0] = (x + fViewport.x) << 4;
	p[1] = (y + fViewport.y) << 4;
	p[2] = depth;
	p[3] = 0;
	p += 4;
	p[0] = (x + fViewport.x + fViewport.width) << 4;
	p[1] = (y + fViewport.y + fViewport.height) << 4;
	p[2] = depth;
	p[3] = 0;
	p += 4;
	fPacket.put_packet(start, fPacket.end_packet(p));

	fDirtyState = GM_DIRTY_PRMODE | GM_DIRTY_TEST;
}

void gm_graph::ClearColor(const vec4 &c)
{
	fClear.color = c;
}

void gm_graph::ClearDepth(float depth)
{
	fClear.depth = depth;
}

void gm_graph::ClearStencil(int stencil)
{
	fClear.stencil = stencil;
}

void gm_graph::ClearColor(float r, float g, float b, float a)
{
	ClearColor(vec4(r, g, b, a));
}

void gm_graph::MatrixMode(int mode)
{
	if ((unsigned)mode < GM_NUM_MATRIX_MODES) {
		fCurMatrixMode = mode;
		fCurMatrixPtr = &fMatrixStack[mode];
	}
}

void gm_graph::PushMatrix()
{
	mat4_stack *stack = fCurMatrixPtr;
	int n = 0; /* redundant as written */
	do {
		int depth = stack->fDepth + 1;
		if (depth > stack->fMaxDepth)
			break;
		stack->fBase[depth] = stack->fBase[stack->fDepth];
		stack->fScales[depth] = stack->fScales[stack->fDepth];
		stack->fDepth = depth;
	} while (--n >= 0);
}

void gm_graph::PopMatrix()
{
	mat4_stack *stack = fCurMatrixPtr;
	int depth = stack->fDepth - 1;
	stack->fDerivedValid = 0;
	if (depth < 0)
		stack->fDepth = 0;
	else
		stack->fDepth = depth;
	fDirtyMatrix |= 1 << fCurMatrixMode;
}

const mat4 &gm_graph::GetMatrix()
{
	return fCurMatrixPtr->top();
}

void gm_graph::LoadIdentity()
{
	fCurMatrixPtr->load_identity();
	fDirtyMatrix |= 1 << fCurMatrixMode;
}

void gm_graph::LoadMatrix(const mat4 &m)
{
	*fCurMatrixPtr = m;
	fDirtyMatrix |= 1 << fCurMatrixMode;
}

void gm_graph::MultMatrix(const mat4 &m)
{
	*fCurMatrixPtr *= m;
	fDirtyMatrix |= 1 << fCurMatrixMode;
}

void gm_graph::Translate(const vec4 &v)
{
	MultMatrix(mat4_translate(v));
}

void gm_graph::Translate(float x, float y, float z)
{
	MultMatrix(mat4_translate(x, y, z));
}

void gm_graph::Rotate(float angle, const vec4 &axis)
{
	MultMatrix(mat4_rotate(angle, axis));
}

void gm_graph::Rotate(float angle, float x, float y, float z)
{
	MultMatrix(mat4_rotate(angle, x, y, z));
}

void gm_graph::RotateX(float angle)
{
	MultMatrix(mat4_rotate_x(angle));
}

void gm_graph::RotateY(float angle)
{
	MultMatrix(mat4_rotate_y(angle));
}

void gm_graph::RotateZ(float angle)
{
	MultMatrix(mat4_rotate_z(angle));
}

void gm_graph::RotateYXZ(const vec4 &v)
{
	MultMatrix(mat4_rotate_yxz(v));
}

void gm_graph::RotateYXZ(float x, float y, float z)
{
	MultMatrix(mat4_rotate_yxz(x, y, z));
}

void gm_graph::RotateZYX(const vec4 &v)
{
	MultMatrix(mat4_rotate_zyx(v));
}

void gm_graph::RotateZYX(float x, float y, float z)
{
	MultMatrix(mat4_rotate_zyx(x, y, z));
}

void gm_graph::Scale(const vec4 &v)
{
	MultMatrix(mat4_scale(v));
}

void gm_graph::Scale(float x, float y, float z)
{
	MultMatrix(mat4_scale(x, y, z));
}

void gm_graph::Perspective(float fov, float aspect, float near, float far)
{
	MultMatrix(mat4_perspective(fov, aspect, near, far));
	fDepthScale = near * GM_DEPTH_MAX / (near - far) * 16.0f;
}

void gm_graph::Frustum(float left, float right, float bottom, float top, float near, float far)
{
	MultMatrix(mat4_frustum(left, right, bottom, top, near, far));
	fDepthScale = near * GM_DEPTH_MAX / (near - far) * 16.0f;
}

void gm_graph::Ortho(float left, float right, float bottom, float top, float near, float far)
{
	MultMatrix(mat4_ortho(left, right, bottom, top, near, far));
}

void gm_graph::LookAt(const vec4 &eye, const vec4 &center, const vec4 &up)
{
	MultMatrix(mat4_look_at(eye, center, up));
}

void gm_graph::LookAt(float ex, float ey, float ez, float cx, float cy, float cz, float ux, float uy, float uz)
{
	MultMatrix(mat4_look_at(ex, ey, ez, cx, cy, cz, ux, uy, uz));
}

/* Turns the current matrix about its Y axis, so that its Z axis points to `eye`; the scale stays. */
void gm_graph::Billboard(const vec4 &eye)
{
	const mat4 &m = *fCurMatrixPtr;
	float sz = length(m.m2);
	float sx = length(m.m0);
	float sy = length(m.m1);
	vec4 z = normalize(eye - m.m3);
	vec4 x = normalize(cross(m.m1, z));
	LoadMatrix(mat4(x, cross(z, x), z, m.m3) * mat4_scale(sx, sy, sz));
}

const mat4 &gm_graph::GetMatrix(int mode)
{
	if ((unsigned)mode >= GM_NUM_MATRIX_MODES)
		return mat4_identity();
	return fMatrixStack[mode].top();
}

void gm_graph::LoadIdentity(int mode)
{
	if ((unsigned)mode < GM_NUM_MATRIX_MODES) {
		fCurMatrixMode = mode;
		fCurMatrixPtr = &fMatrixStack[mode];
		fCurMatrixPtr->load_identity();
		fDirtyMatrix |= 1 << mode;
	}
}

void gm_graph::LoadMatrix(int mode, const mat4 &m)
{
	if ((unsigned)mode < GM_NUM_MATRIX_MODES) {
		MatrixMode(mode);
		*fCurMatrixPtr = m;
		fDirtyMatrix |= 1 << mode;
	}
}

void gm_graph::Viewport(int x, int y, int width, int height)
{
	Viewport((float)x, (float)y, (float)width, (float)height);
}

void gm_graph::Viewport(float x, float y, float width, float height)
{
	fViewport.x = (int)x;
	fViewport.y = (int)y;
	fViewport.width = (int)width;
	fViewport.height = (int)height;
	fDirtyMatrix |= 1 << GM_MATRIX_VIEWPORT;
	fDirtyState |= GM_DIRTY_SCISSOR;
	LoadMatrix(GM_MATRIX_VIEWPORT, mat4_viewport(x, y, width, height, fDepthNear, fDepthFar));
}

void gm_graph::DepthRange(float near, float far)
{
	fDepthNear = near;
	fDepthFar = far;
	fDirtyMatrix |= 1 << GM_MATRIX_VIEWPORT;
	LoadMatrix(GM_MATRIX_VIEWPORT,
	    mat4_viewport(fViewport.x, fViewport.y, fViewport.width, fViewport.height, near, far));
}

void gm_graph::Fog(int mode, const vec4 &color, float near, float far)
{
	fFog.mode = mode;
	fFog.color = color;
	fFog.near = near;
	fFog.far = far;
	fDirtyState |= GM_DIRTY_FOG | GM_DIRTY_FOG_COLOR;
}

/* The w of the ambient color is left alone. */
void gm_graph::Ambient(const vec4 &c)
{
	fAmbient.x = c.x;
	fAmbient.y = c.y;
	fAmbient.z = c.z;
	fDirtyState |= GM_DIRTY_AMBIENT;
}

/* `position` can be a null reference. */
void gm_graph::Light(int index, int type, const vec4 &color, const vec4 &direction, const vec4 &position)
{
	gm_light *light = &fLights[index];
	light->fType = type;
	light->fColor = color;
	light->fDirection = normalize(direction);
	if (&position != 0)
		light->fPosition = position;
	fDirtyMatrix |= GM_DIRTY_LIGHT0 << index;
	light->fColor.w = 0.0f;
}

void gm_graph::LightRange(int index, float a, float b)
{
	gm_light *light = &fLights[index];
	light->fRange[0] = a;
	light->fRange[1] = b;
	fDirtyMatrix |= GM_DIRTY_LIGHT0 << index;
}

void gm_graph::LightCone(int index, float a, float b, float c, float d)
{
	gm_light *light = &fLights[index];
	light->fCone[0] = a;
	light->fCone[1] = b;
	light->fCone[2] = c;
	light->fCone[3] = d;
	fDirtyMatrix |= GM_DIRTY_LIGHT0 << index;
}

void gm_graph::Ambient(float r, float g, float b, float a)
{
	Ambient(vec4(r, g, b, a));
}

void gm_graph::Color(const vec4 &c)
{
	fMaterial.color = c;
	fDirtyState |= GM_DIRTY_COLOR;
}

void gm_graph::Diffuse(const vec4 &c)
{
	fMaterial.diffuse = c;
	fDirtyState |= GM_DIRTY_DIFFUSE;
}

void gm_graph::Specular(const vec4 &c, float exponent)
{
	fMaterial.specular = c;
	fMaterial.exponent = exponent;
	fDirtyState |= GM_DIRTY_SPECULAR;
}

void gm_graph::Emission(const vec4 &c)
{
	fMaterial.emission = c;
	fDirtyState |= GM_DIRTY_EMISSION;
}

void gm_graph::Color(float r, float g, float b, float a)
{
	Color(vec4(r, g, b, a));
}

void gm_graph::Diffuse(float r, float g, float b, float a)
{
	Diffuse(vec4(r, g, b, a));
}

void gm_graph::Specular(float r, float g, float b, float a, float exponent)
{
	Specular(vec4(r, g, b, a), exponent);
}

void gm_graph::Emission(float r, float g, float b, float a)
{
	Emission(vec4(r, g, b, a));
}

/* Not supported. */
int gm_graph::CreateTexture(const char *name)
{
	return 0;
}

int gm_graph::CreateTexture(void *pixels, int psm, int width, int height, void *clut, int clutPsm, int bank)
{
	return gm_texture::new_texture(pixels, psm, width, height, clut, clutPsm, bank);
}

void gm_graph::DeleteTexture(int texture)
{
	delete (gm_texture *)texture;
}

void gm_graph::SetTexture(int texture)
{
	if (texture != fTexture) {
		fTexture = texture;
		fDirtyState |= GM_DIRTY_TEXTURE;
	}
}

void gm_graph::TexFunc(int function, int component)
{
	fTexFuncA = function;
	fTexFuncB = component;
	fDirtyState |= GM_DIRTY_TEXFUNC;
}

void gm_graph::TexFilter(int magnification, int minification)
{
	fTexFilterMag = magnification;
	fTexFilterMin = minification;
	fDirtyState |= GM_DIRTY_TEXFILTER;
}

void gm_graph::TexWrap(int s, int t)
{
	if (s != fTexWrapS || t != fTexWrapT) {
		fTexWrapS = s;
		fTexWrapT = t;
		fDirtyState |= GM_DIRTY_TEXWRAP;
	}
}

void gm_graph::TexGen(int mode, int source)
{
	if (mode != fTexGenMode || source != fTexGenSource) {
		fTexGenMode = mode;
		fTexGenSource = source;
		fDirtyState |= GM_DIRTY_VSH_OPTIONS;
	}
}

void gm_graph::TexCrop(float x, float y, float width, float height)
{
	fTexCrop.x = x;
	fTexCrop.y = y;
	fTexCrop.z = width;
	fTexCrop.w = height;
	fDirtyState |= GM_DIRTY_TEXCROP;
}

void gm_graph::TexWrapRegion(int x, int y, int width, int height)
{
	fTexWrapRegion.x = x;
	fTexWrapRegion.y = y;
	fTexWrapRegion.width = width;
	fTexWrapRegion.height = height;
	fDirtyState |= GM_DIRTY_TEXWRAP;
}

void gm_graph::TexLodFunc(int lcm, int l, int k)
{
	fTexLodLcm = lcm;
	fTexLodL = l;
	fTexLodK = k;
	fDirtyState |= GM_DIRTY_TEXFILTER;
}

int gm_graph::CreateColorBuffer(int width, int height)
{
	return gm_texture::new_color_buffer(width, height);
}

void gm_graph::DeleteColorBuffer(int buffer)
{
	delete (gm_texture *)buffer;
}

void gm_graph::SetColorBuffer(int buffer)
{
	fColorBuffer = buffer;
	fDirtyState |= GM_DIRTY_COLOR_BUFFER;
}

/* Add a GS register to an A+D packet. */
static inline void put_reg(int *p, int reg, int low)
{
	p[0] = low;
	p[2] = reg;
}

static inline void put_reg(int *p, int reg, int low, int high)
{
	p[0] = low;
	p[1] = high;
	p[2] = reg;
}

static inline void put_reg64(int *p, int reg, __u64 value)
{
	((__u64 *)p)[0] = value;
	((__u64 *)p)[1] = reg;
}

/* Draws the color buffer `src` over the whole of `dst`, multiplied by `color` (0..2 for the RGB). */
void gm_graph::CopyColorBuffer(int dst, int src, const vec4 &color)
{
	int colorBuffer = fColorBuffer;
	int texture = fTexture;
	int blendFunc = fBlendFunc;
	int texFuncA = fTexFuncA;
	int texFuncB = fTexFuncB;
	int texWrapS = fTexWrapS;
	int texWrapT = fTexWrapT;
	int regionX = fTexWrapRegion.x;
	int regionY = fTexWrapRegion.y;
	int regionWidth = fTexWrapRegion.width;
	int regionHeight = fTexWrapRegion.height;

	int dstWidth, dstHeight;
	if (dst == GM_DISPLAY_BUFFER) {
		dstWidth = fDisp.get_width();
		dstHeight = fDisp.get_height();
	} else {
		dstWidth = tmGetWidth(dst);
		dstHeight = tmGetHeight(dst);
	}
	int srcWidth, srcHeight;
	if (src == GM_DISPLAY_BUFFER) {
		srcWidth = fDisp.get_width();
		srcHeight = fDisp.get_height();
	} else {
		srcWidth = tmGetWidth(src);
		srcHeight = tmGetHeight(src);
	}

	SetColorBuffer(dst);
	SetTexture(src);
	BlendFunc(GM_BLEND_ALPHA);
	TexFunc(GM_TEXFUNC_MODULATE, GM_TEXFUNC_RGB);
	TexWrap(GM_WRAP_REGION_CLAMP, GM_WRAP_REGION_CLAMP);
	TexWrapRegion(0, 0, srcWidth, srcHeight);
	flush_state();

	int *start = fPacket.begin_packet();
	int *p = start;
	p[0] = 0;
	p[1] = 0;
	p[2] = PS2_VIF_SET_CODE(0, 0, PS2_VIF_FLUSH, 0);
	p[3] = PS2_VIF_SET_CODE(9, 0, PS2_VIF_DIRECT, 0);
	p += 4;
	p[0] = GIF_TAG_LO(1);
	p[1] = GIF_TAG_HI(1, PS2_GS_PRIM_PRIM_SPRITE, 8);
	p[2] = PS2_GIFTAG_REGS_AD | PS2_GIFTAG_REGS_AD << 4 | PS2_GIFTAG_REGS_AD << 8 | PS2_GIFTAG_REGS_RGBAQ << 12
	    | PS2_GIFTAG_REGS_UV << 16 | PS2_GIFTAG_REGS_XYZF2 << 20 | PS2_GIFTAG_REGS_UV << 24
	    | PS2_GIFTAG_REGS_XYZF2 << 28;
	p[3] = 0;
	p += 4;
	/* Textured and blended, with UV coordinates */
	((__u64 *)p)[0] = PS2_GS_SETREG_PRMODE(0, 1, 0, 1, 0, 1, 0, 0);
	((__u64 *)p)[1] = PS2_GS_PRMODE;
	((__u64 *)p)[2] = PS2_GS_SETREG_TEST(0, 0, 0, 0, 0, 0, 0, 0);
	((__u64 *)p)[3] = PS2_GS_TEST_1;
	((__u64 *)p)[4] = PS2_GS_SETREG_SCISSOR(0, dstWidth - 1, 0, dstHeight - 1);
	((__u64 *)p)[5] = PS2_GS_SCISSOR_1;
	p += 12;
	float max = 2.0f;
	p[0] = (int)((color.x > max ? max : color.x) * 128.0f);
	p[1] = (int)((color.y > max ? max : color.y) * 128.0f);
	p[2] = (int)((color.z > max ? max : color.z) * 128.0f);
	p[3] = (int)((color.w > 1.0f ? 1.0f : color.w) * 128.0f);
	p += 4;
	int x = fDisp.get_offset_x();
	int y = fDisp.get_offset_y();
	/* The corners of the sprite: UV, half a pixel of dst inside the texel, and XYZF2; both in 1/16 of pixel. */
	p[0] = srcWidth * 16 / dstWidth / 2;
	p[1] = srcHeight * 16 / dstHeight / 2;
	p[2] = 0;
	p[3] = 0;
	p += 4;
	p[0] = x << 4;
	p[1] = y << 4;
	p[2] = 0;
	p[3] = 0;
	p += 4;
	p[0] = srcWidth * 16 + srcWidth * 16 / dstWidth / 2;
	p[1] = srcHeight * 16 + srcHeight * 16 / dstHeight / 2;
	p[2] = 0;
	p[3] = 0;
	p += 4;
	p[0] = (x + dstWidth) << 4;
	p[1] = (y + dstHeight) << 4;
	p[2] = 0;
	p[3] = 0;
	p += 4;
	fPacket.put_packet(start, fPacket.end_packet(p));

	fDirtyState = GM_DIRTY_SCISSOR | GM_DIRTY_PRMODE | GM_DIRTY_BLEND | GM_DIRTY_TEST;
	SetColorBuffer(colorBuffer);
	SetTexture(texture);
	BlendFunc(blendFunc);
	TexFunc(texFuncA, texFuncB);
	TexWrap(texWrapS, texWrapT);
	TexWrapRegion(regionX, regionY, regionWidth, regionHeight);
}

int gm_graph::CreateVertexShader(const char *path)
{
	void *data;
	int size;
	if (!load_section(path, ".vutext", &data, &size))
		return 0;
	int shader = CreateVertexShader(data, size);
	if (data)
		delete[] (char *)data;
	return shader;
}

/* Puts the microprogram, a VIF packet, into a display list. */
int gm_graph::CreateVertexShader(const void *data, int size)
{
	int pad = -size & 0xF;
	fPacket.begin_list();
	char *p = (char *)fPacket.alloc_packet(size + pad);
	fPacket.put_packet((int *)p, size + pad);
	memcpy(p, data, size);
	memset(p + size, 0, pad);
	return (int)fPacket.end_list();
}

void gm_graph::DeleteVertexShader(int shader)
{
	if (shader)
		fPacket.free_heap2((void *)shader);
}

void gm_graph::SetVertexShader(int shader)
{
	fVertexShader = shader;
	fDirtyState |= GM_DIRTY_VERTEX_SHADER;
}

int gm_graph::CreateList()
{
	gm_gslist *list = new gm_gslist;
	list->fKeepMatrix = ~0;
	list->fKeepState = ~0;
	list->fHead = 0;
	list->fStateSaved = 0;
	return (int)list;
}

void gm_graph::DeleteList(int handle)
{
	gm_gslist *list = (gm_gslist *)handle;
	if (list) {
		fPacket.free_heap2(list->fHead);
		delete list;
	}
}

/* The state that the list starts from is not sent before it. */
int gm_graph::CallList(int handle)
{
	gm_gslist *list = (gm_gslist *)handle;
	if (!list)
		return 0;
	fDirtyMatrix &= list->fKeepMatrix;
	fDirtyState &= list->fKeepState;
	flush_state();
	if (!list->fHead)
		return 0;
	fPacket.put_list(list->fHead);
	return 1;
}

int gm_graph::BeginList(int handle)
{
	gm_gslist *list = (gm_gslist *)handle;
	flush_state();
	if (!list)
		return 0;
	fCurList = list;
	list->fKeepMatrix = ~0;
	list->fKeepState = ~0;
	list->fStateSaved = 0;
	fPacket.begin_list();
	return 1;
}

int gm_graph::EndList()
{
	gm_gslist *list = fCurList;
	if (!list)
		return 0;
	fCurList = 0;
	int *head = fPacket.end_list();
	fPacket.free_heap2(list->fHead);
	list->fHead = head;
	return head != 0;
}

void gm_graph::Enable(int state, bool on)
{
	int bit = 1 << state;
	if (on) {
		if (bit & fEnable)
			return;
		fEnable |= bit;
	} else {
		if (!(bit & fEnable))
			return;
		fEnable &= ~bit;
	}
	switch (state) {
	case GM_TEXTURE:
		fDirtyState |= GM_DIRTY_PRMODE | GM_DIRTY_VSH_OPTIONS;
		break;
	case GM_FOG:
	case GM_BLEND:
	case GM_ANTIALIAS:
		fDirtyState |= GM_DIRTY_PRMODE;
		break;
	case GM_DITHER:
		fDirtyState |= GM_DIRTY_DITHER;
		break;
	case GM_ALPHA_TEST:
	case GM_STENCIL_TEST:
	case GM_DEPTH_TEST:
		fDirtyState |= GM_DIRTY_TEST;
		break;
	case GM_LIGHTING:
	case GM_CULL_FACE:
	case GM_NORMALIZE:
	case GM_CLIP:
	case GM_TEXTURE_PERSPECTIVE:
		fDirtyState |= GM_DIRTY_VSH_OPTIONS;
		break;
	case GM_TEXTURE_FIT:
		fDirtyState |= GM_DIRTY_TEXWRAP | GM_DIRTY_TEXCROP;
		break;
	case GM_LIGHT0:
	case GM_LIGHT0 + 1:
	case GM_LIGHT0 + 2:
	case GM_LIGHT0 + 3:
	case GM_LIGHT0 + 4:
	case GM_LIGHT0 + 5:
	case GM_LIGHT0 + 6:
	case GM_LIGHT0 + 7:
		fDirtyMatrix |= GM_DIRTY_LIGHT0 << (state - GM_LIGHT0);
		break;
	}
}

void gm_graph::Disable(int state, bool off)
{
	Enable(state, !off);
}

void gm_graph::FrontFace(int face)
{
	fFrontFace = face;
	fDirtyState |= GM_DIRTY_VSH_OPTIONS;
}

void gm_graph::ShadeModel(int smooth)
{
	fShadeModel = smooth;
	fDirtyState |= GM_DIRTY_PRMODE;
}

void gm_graph::DepthMask(bool write)
{
	fDepthMask = write;
	fDirtyState |= GM_DIRTY_DEPTH_BUFFER;
}

void gm_graph::ColorMask(int r, int g, int b, int a)
{
	fColorMask = r | (g << 8) | (b << 16) | (a << 24);
	fDirtyState |= GM_DIRTY_COLOR_BUFFER;
}

void gm_graph::AlphaFunc(int function, int reference)
{
	fAlphaFunc = function;
	fAlphaRef = reference;
	fDirtyState |= GM_DIRTY_TEST;
}

void gm_graph::BlendFunc(int mode)
{
	fBlendFunc = mode;
	fDirtyState |= GM_DIRTY_BLEND;
}

void gm_graph::DepthFunc(int function)
{
	fDepthFunc = function;
	fDirtyState |= GM_DIRTY_TEST;
}

void gm_graph::StencilFunc(int function, int reference)
{
	fStencilFunc = function;
	fStencilRef = reference;
	fDirtyState |= GM_DIRTY_TEST;
}

void gm_graph::StencilOp(int fail, int depthFail, int depthPass)
{
	fStencilOpFail = fail;
	fStencilOpDepthFail = depthFail;
	fStencilOpDepthPass = depthPass;
	fDirtyState |= GM_DIRTY_TEST;
}

void gm_graph::SetOption(int value)
{
	fOption = value;
}

void gm_graph::SetArrays(void *vertices, int format, int count, int stride, int flags)
{
	fArrayPtr = (char *)vertices;
	fArrayFormat = format;
	fArrayCount = count;
	fArrayStride = 0;
	if (format & GM_VERTEX_POSITION)
		fArrayStride += 12;
	if (format & GM_VERTEX_NORMAL)
		fArrayStride += 12;
	if (format & GM_VERTEX_COLOR)
		fArrayStride += 4;
	if (format & GM_VERTEX_TEXCOORD)
		fArrayStride += 8;
	fVertexBlock = -1;
}

/* Draws `number` primitives of `count` vertices each. The vertices go to the VU1 in blocks of VERTEX_BLOCK. */
void gm_graph::DrawArrays(int kind, int start, int count, int number)
{
	if (kind == GM_PRIM_TRIANGLE_FAN && number > 1) {
		for (int i = 0; i < number; i++) {
			DrawArrays(kind, start, count, 1);
			start += count;
		}
		return;
	}

	flush_state();
	int block = start / VERTEX_BLOCK * VERTEX_BLOCK;
	start -= block;
	send_vertices(block);
	block += VERTEX_BLOCK;
	int left = count * number;
	int done = 0;
	while (left > 0) {
		int n = VERTEX_BLOCK - start;
		if (n >= left) {
			send_draw(kind, start, count, left, done);
			return;
		}
		send_draw(kind, start, count, n, done);
		send_vertices(block);
		block += VERTEX_BLOCK;
		done = (done + n) % count;
		left -= n;
		start = 0;
		if (done != 0) {
			int overlap = s_primOverlap[kind];
			start = -overlap;
			left += overlap;
			done -= overlap;
			if (done < 0) {
				start -= done;
				left += done;
				done = 0;
			}
		}
	}
}

/* Loads the block of vertices from `start` into the VU1 memory, if it is not there. */
void gm_graph::send_vertices(int start)
{
	if (fVertexBlock == start)
		return;
	fVertexBlock = start;

	int n = fArrayCount - start;
	if (n > VERTEX_BLOCK)
		n = VERTEX_BLOCK;

	int *begin = fPacket.begin_packet();
	int *p = begin;
	const int *src = (const int *)(fArrayPtr + fArrayStride * start);
	*p++ = PS2_VIF_SET_CODE(0, 0, PS2_VIF_FLUSH, 0);
	if (fArrayFormat & GM_VERTEX_POSITION) {
		*p++ = PS2_VIF_SET_CODE(VIF_UNPACK_TOPS | VU_VERTEX_POSITIONS, n, VIF_UNPACK_V3_32, 0);
		const int *v = src;
		for (int i = 0; i < n; i++) {
			p[0] = v[0];
			p[1] = v[1];
			p[2] = v[2];
			p += 3;
			v = (const int *)((const char *)v + fArrayStride);
		}
		src += 3;
	}
	if (fArrayFormat & GM_VERTEX_NORMAL) {
		*p++ = PS2_VIF_SET_CODE(VIF_UNPACK_TOPS | VU_VERTEX_NORMALS, n, VIF_UNPACK_V3_32, 0);
		const int *v = src;
		for (int i = 0; i < n; i++) {
			p[0] = v[0];
			p[1] = v[1];
			p[2] = v[2];
			p += 3;
			v = (const int *)((const char *)v + fArrayStride);
		}
		src += 3;
	}
	if (fArrayFormat & GM_VERTEX_COLOR) {
		*p++ =
		    PS2_VIF_SET_CODE(VIF_UNPACK_TOPS | VIF_UNPACK_UNSIGNED | VU_VERTEX_COLORS, n, VIF_UNPACK_V4_8, 0);
		const int *v = src;
		for (int i = 0; i < n; i++) {
			*p++ = *v;
			v = (const int *)((const char *)v + fArrayStride);
		}
		src += 1;
	}
	if (fArrayFormat & GM_VERTEX_TEXCOORD) {
		*p++ = PS2_VIF_SET_CODE(VIF_UNPACK_TOPS | VU_VERTEX_TEXCOORDS, n, VIF_UNPACK_V2_32, 0);
		const int *v = src;
		for (int i = 0; i < n; i++) {
			p[0] = v[0];
			p[1] = v[1];
			p += 2;
			v = (const int *)((const char *)v + fArrayStride);
		}
	}
	p[0] = PS2_VIF_SET_CODE(0, 0, PS2_VIF_NOP, 0);
	p[1] = PS2_VIF_SET_CODE(VSH_LOAD_VERTICES, 0, PS2_VIF_MSCAL, 0);
	p += 2;
	fPacket.put_packet(begin, fPacket.end_packet(p));
}

/* Draws `vertices` vertices of the loaded block from `offset`; `done` vertices of the first primitive are already
   drawn. */
void gm_graph::send_draw(int kind, int offset, int count, int vertices, int done)
{
	int *start = fPacket.begin_packet();
	int *p = start;
	int first = count - done;
	first = vertices < first ? vertices : first;
	int next = vertices - first;
	next = next < count ? next : count;
	p[0] = PS2_VIF_SET_CODE(0, 0, PS2_VIF_FLUSH, 0);
	p[1] = PS2_VIF_SET_CODE(0, 3, VIF_UNPACK_V4_32, 0);
	p += 2;
	p[0] = VSH_COMMAND_DRAW;
	p[1] = 1;
	p[2] = fArrayFormat;
	p[3] = first;
	p[4] = kind;
	p[5] = offset;
	p[6] = next;
	p[7] = vertices;
	p += 8;
	p[0] = 0;
	p += 4;
	p[0] = PS2_VIF_SET_CODE(0, 0, PS2_VIF_MSCAL, 0);
	p[1] = PS2_VIF_SET_CODE(VSH_COMMAND, 0, PS2_VIF_MSCAL, 0);
	p += 2;
	fPacket.put_packet(start, fPacket.end_packet(p));
}

void gm_graph::reset_state()
{
	fArrayPtr = 0;
	fCurMatrixMode = GM_MATRIX_MODEL;
	int i;
	for (i = 0; i < GM_MATRIX_VIEWPORT; i++)
		fMatrixStack[i].clear();

	fDirtyMatrix = ~0;
	fDirtyState = ~0;
	fEnable = 0;
	fAmbient.w = 1.0f;
	Viewport(0, 0, fDisp.get_width(), fDisp.get_height());
	DepthRange(0.0f, 1.0f);
	ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	ClearDepth(1.0f);
	ClearStencil(0);
	Ambient(0.0f, 0.0f, 0.0f, 1.0f);
	vec4 direction(0.0f, -1.0f, 0.0f, 1.0f);
	for (i = 0; i < GM_MAX_LIGHTS; i++)
		Light(i, GM_LIGHT_DIRECTIONAL, vec4(0.0f, 0.0f, 0.0f, 0.0f), direction, *(const vec4 *)0);
	Color(1.0f, 1.0f, 1.0f, 1.0f);
	Diffuse(0.0f, 0.0f, 0.0f, 1.0f);
	Specular(0.0f, 0.0f, 0.0f, 1.0f, 0.0f);
	Emission(0.0f, 0.0f, 0.0f, 1.0f);

	SetTexture(0);
	SetColorBuffer(GM_DISPLAY_BUFFER);
	SetVertexShader(GM_DEFAULT_SHADER);
	TexGen(GM_TEXGEN_COPY, GM_TEXGEN_TEXCOORD);
	TexFunc(GM_TEXFUNC_MODULATE, GM_TEXFUNC_RGBA);
	TexWrap(GM_WRAP_REPEAT, GM_WRAP_REPEAT);
	TexFilter(GM_FILTER_NEAREST, GM_FILTER_NEAREST);
	TexCrop(0.0f, 0.0f, 1.0f, 1.0f);
	TexWrapRegion(0, 0, 0, 0);
	TexLodFunc(0, 0, 0);

	Enable(GM_LIGHTING, true);
	Enable(GM_DEPTH_TEST, true);
	Enable(GM_TEXTURE_PERSPECTIVE, true);
	FrontFace(GM_FACE_FRONT);
	ShadeModel(GM_SHADE_SMOOTH);
	DepthMask(true);
	fColorMask = ~0;
	fDirtyState |= GM_DIRTY_COLOR_BUFFER;
	AlphaFunc(GM_ALWAYS, 0);
	BlendFunc(GM_BLEND_COPY);
	DepthFunc(GM_LEQUAL);
	StencilFunc(GM_ALWAYS, 0);
	StencilOp(GM_STENCIL_KEEP, GM_STENCIL_KEEP, GM_STENCIL_KEEP);

	fFitCrop.x = 0.0f;
	fFitCrop.y = 0.0f;
	fFitRegion.x = 0;
	fFitRegion.y = 0;
}

void gm_graph::flush_state()
{
	if ((fDirtyMatrix | fDirtyState) == 0)
		return;
	gm_gslist *list = fCurList;
	if (list && !list->fStateSaved) {
		list->fKeepMatrix = ~fDirtyMatrix;
		list->fKeepState = ~fDirtyState;
		list->fStateSaved = 1;
	}
	if (fDirtyState & GM_DIRTY_TEXTURE)
		flush_textures();
	if (fDirtyState & GM_DIRTY_VERTEX_SHADER) {
		int shader = fVertexShader;
		if (shader == GM_DEFAULT_SHADER)
			shader = fDefaultVertexShader;
		fPacket.put_list((int *)shader);
	}
	flush_vsh_state();
	if (fDirtyState)
		flush_gpu_state();
	fDirtyMatrix = 0;
	fDirtyState = 0;
}

void gm_graph::flush_textures()
{
	if (fTexture == 0)
		return;
	if (fTexture == GM_DISPLAY_BUFFER) {
		fDisp.get_gs_tex0(fTex0);
		if (fMipmapLevel != 0) {
			fMipmapLevel = 0;
			fDirtyState |= GM_DIRTY_TEXFILTER;
		}
		if (is_enabled(GM_TEXTURE_FIT)) {
			fDisp.get_nonpow2(&fFitCrop.z);
			fFitRegion.width = fDisp.get_width();
			fFitRegion.height = fDisp.get_height();
			fDirtyState |= GM_DIRTY_TEXWRAP | GM_DIRTY_TEXCROP;
		}
	} else {
		fPacket.send();
		int texture = fTexture;
		((gm_texture *)texture)->send();
		tmGetGsTEX0(texture, (unsigned int *)fTex0);
		int level = tmGetMipmapLevel(texture);
		if (level != fMipmapLevel) {
			fMipmapLevel = level;
			fDirtyState |= GM_DIRTY_TEXFILTER;
		}
		if (is_enabled(GM_TEXTURE_FIT)) {
			tmGetGsST(texture, &fFitCrop.z);
			fFitRegion.width = tmGetWidth(texture);
			fFitRegion.height = tmGetHeight(texture);
			fDirtyState |= GM_DIRTY_TEXWRAP | GM_DIRTY_TEXCROP;
		}
	}
}

/* Writes a VSH_COMMAND_STATE record: `count` vectors for the VU1 address `addr`. */
static inline void put_vectors(int *p, int addr, int count, const vec4 *v)
{
	p[0] = VSH_COMMAND_STATE;
	p[1] = count;
	p[2] = addr;
	vec4 *dst = (vec4 *)(p + 4);
	while (--count >= 0)
		*dst++ = *v++;
}

static inline vec4 &mat4_row(mat4 &m, int i)
{
	return (&m.m0)[i];
}

/* Sends the matrices, the lights and the material to the VU1. */
void gm_graph::flush_vsh_state()
{
	int *start = fPacket.begin_packet();
	int *p = start + 4;

	unsigned dirty = fDirtyMatrix;
	if (dirty) {
		if (dirty & (1 << GM_MATRIX_MODEL)) {
			put_vectors(p, VU_MODEL, 4, &fMatrixStack[GM_MATRIX_MODEL].top().m0);
			p += 20;
		}
		if (dirty & (1 << GM_MATRIX_TEXTURE)) {
			put_vectors(p, VU_TEXTURE_MATRIX, 4, &fMatrixStack[GM_MATRIX_TEXTURE].top().m0);
			p += 20;
		}
		if (dirty & (1 << GM_MATRIX_VIEW)) {
			const mat4 &m = fMatrixStack[GM_MATRIX_VIEW].top();
			put_vectors(p, VU_VIEW, 4, &m.m0);
			p += 20;
			float x = -m.m3.x;
			float y = -m.m3.y;
			float z = -m.m3.z;
			vec4 eye(m.m0.x * x + m.m0.y * y + m.m0.z * z, m.m1.x * x + m.m1.y * y + m.m1.z * z,
			    m.m2.x * x + m.m2.y * y + m.m2.z * z, 1.0f);
			put_vectors(p, VU_EYE, 1, &eye);
			p += 8;
		}
		if (dirty & (1 << GM_MATRIX_PROJECTION)) {
			put_vectors(p, VU_PROJECTION, 4, &fMatrixStack[GM_MATRIX_PROJECTION].top().m0);
			p += 20;
		}
		if (dirty & (1 << GM_MATRIX_VIEWPORT)) {
			static mat4 scale = mat4_scale(4.0f, 4.0f, 1.0f);
			mat4 m(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -GM_DEPTH_MAX, 0.0f,
			    (float)fDisp.get_offset_x(), (float)fDisp.get_offset_y(), GM_DEPTH_MAX, 1.0f);
			m = m * fMatrixStack[GM_MATRIX_VIEWPORT].top();
			m = m * scale;
			put_vectors(p, VU_VIEWPORT, 4, &m.m0);
			p += 20;
		}
		if (dirty & GM_DIRTY_LIGHTS) {
			mat4 directions(-fLights[0].fDirection.x, -fLights[1].fDirection.x, -fLights[2].fDirection.x,
			    -fLights[3].fDirection.x, -fLights[0].fDirection.y, -fLights[1].fDirection.y,
			    -fLights[2].fDirection.y, -fLights[3].fDirection.y, -fLights[0].fDirection.z,
			    -fLights[1].fDirection.z, -fLights[2].fDirection.z, -fLights[3].fDirection.z,
			    -fLights[0].fDirection.w, -fLights[1].fDirection.w, -fLights[2].fDirection.w,
			    -fLights[3].fDirection.w);
			mat4 colors(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
			    0.0f, 0.0f);
			if (is_enabled(GM_LIGHT0))
				mat4_row(colors, 0) = fLights[0].fColor;
			if (is_enabled(GM_LIGHT0 + 1))
				mat4_row(colors, 1) = fLights[1].fColor;
			if (is_enabled(GM_LIGHT0 + 2))
				mat4_row(colors, 2) = fLights[2].fColor;
			if (is_enabled(GM_LIGHT0 + 3))
				mat4_row(colors, 3) = fLights[3].fColor;
			put_vectors(p, VU_LIGHT_DIRECTIONS, 4, &directions.m0);
			put_vectors(p + 20, VU_LIGHT_COLORS, 4, &colors.m0);
			p += 40;
		}
	}

	dirty = fDirtyState;
	if (dirty) {
		if (dirty & GM_DIRTY_VSH_OPTIONS) {
			int options[4];
			options[0] = fEnable;
			options[1] = fFrontFace;
			options[2] = fTexGenMode;
			options[3] = fTexGenSource;
			put_vectors(p, VU_OPTIONS, 1, (vec4 *)options);
			p += 8;
		}
		if (dirty & GM_DIRTY_AMBIENT) {
			put_vectors(p, VU_AMBIENT, 1, &fAmbient);
			p += 8;
		}
		if (dirty & GM_DIRTY_COLOR) {
			put_vectors(p, VU_COLOR, 1, &fMaterial.color);
			p += 8;
		}
		if (dirty & GM_DIRTY_DIFFUSE) {
			put_vectors(p, VU_DIFFUSE, 1, &fMaterial.diffuse);
			p += 8;
		}
		if (dirty & GM_DIRTY_SPECULAR) {
			put_vectors(p, VU_SPECULAR, 1, &fMaterial.specular);
			p += 8;
		}
		if (dirty & GM_DIRTY_EMISSION) {
			put_vectors(p, VU_EMISSION, 1, &fMaterial.emission);
			p += 8;
		}
		if (dirty & GM_DIRTY_TEXCROP) {
			if (is_enabled(GM_TEXTURE_FIT))
				put_vectors(p, VU_TEXCROP, 1, &fFitCrop);
			else
				put_vectors(p, VU_TEXCROP, 1, &fTexCrop);
			p += 8;
		}
	}

	int words = p - start;
	if (words <= 4) {
		fPacket.end_packet(start);
		return;
	}
	words += 4;
	p[0] = 0;
	start[0] = 0;
	start[1] = 0;
	start[2] = PS2_VIF_SET_CODE(0, 0, PS2_VIF_FLUSH, 0);
	start[3] = PS2_VIF_SET_CODE(0, words / 4 - 1, VIF_UNPACK_V4_32, 0);
	p[4] = 0;
	p[5] = 0;
	p[6] = PS2_VIF_SET_CODE(0, 0, PS2_VIF_MSCAL, 0);
	p[7] = PS2_VIF_SET_CODE(VSH_COMMAND, 0, PS2_VIF_MSCAL, 0);
	p += 8;
	words = fPacket.end_packet(p);
	fPacket.put_packet(start, words);
}

/* The low word of the GS ALPHA register for a BlendFunc() mode. */
static inline int gs_alpha(int mode)
{
	int alpha = s_blendTable[(unsigned char)mode];
	alpha |= (mode >> 4) & 0x30;
	if (mode & GM_BLEND_SWAP)
		alpha ^= ~(alpha >> 1) & 0x45;
	return alpha;
}

/* Sends the GS registers. */
void gm_graph::flush_gpu_state()
{
	int *start = fPacket.begin_packet();
	int *p = start + 8;
	int target[4];
	unsigned dirty = fDirtyState;

	if (dirty & GM_DIRTY_FRAME) {
		if (fState & GM_STATE_FRAME) {
			put_reg(p, PS2_GS_PRMODECONT, PS2_GS_PRMODECONT_REFPRMODE);
			put_reg(p + 4, PS2_GS_TEXA, GS_ALPHA_ONE, GS_ALPHA_ONE);
			p += 8;
		} else {
			put_reg(p, PS2_GS_PRMODECONT, PS2_GS_PRMODECONT_REFPRIM);
			p += 4;
		}
	}
	if (dirty & GM_DIRTY_COLOR_BUFFER) {
		int buffer = fColorBuffer;
		if (buffer == 0 || buffer == GM_DISPLAY_BUFFER) {
			fDisp.get_gs_frame(target);
		} else {
			((gm_texture *)buffer)->send();
			tmGetGsFRAME(buffer, (unsigned int *)target);
		}
		put_reg(p, PS2_GS_FRAME_1, target[0], ~fColorMask);
		p += 4;
	}
	if (dirty & GM_DIRTY_DEPTH_BUFFER) {
		fDisp.get_gs_zbuf(target);
		put_reg(p, PS2_GS_ZBUF_1, target[0], ~fDepthMask);
		p += 4;
	}
	if (dirty & GM_DIRTY_SCISSOR) {
		int x0 = fViewport.x;
		int y0 = fViewport.y;
		int x1 = x0 + fViewport.width;
		int y1 = y0 + fViewport.height;
		int width, height;
		int buffer = fColorBuffer;
		if (buffer == 0 || buffer == GM_DISPLAY_BUFFER) {
			width = fDisp.get_width();
			height = fDisp.get_height();
		} else {
			width = tmGetWidth(buffer);
			height = tmGetHeight(buffer);
		}
		if (x0 < 0)
			x0 = 0;
		if (y0 < 0)
			y0 = 0;
		x1 = x1 < width ? x1 : width;
		y1 = y1 < height ? y1 : height;
		put_reg64(p, PS2_GS_SCISSOR_1, PS2_GS_SETREG_SCISSOR(x0, x1 - 1, y0, y1 - 1));
		p += 4;
	}
	if (dirty & GM_DIRTY_FOG_COLOR) {
		const vec4 &color = fFog.color;
		unsigned rgb = (int)(color.x * 255.0f);
		rgb |= (int)(color.y * 255.0f) << 8;
		rgb |= (int)(color.z * 255.0f) << 16;
		put_reg64(p, PS2_GS_FOGCOL, rgb);
		p += 4;
	}
	if (dirty & GM_DIRTY_PRMODE) {
		int mode = 0;
		if (fShadeModel)
			mode = GS_PRMODE_IIP;
		if (is_enabled(GM_TEXTURE))
			mode |= GS_PRMODE_TME;
		if (is_enabled(GM_FOG))
			mode |= GS_PRMODE_FGE;
		if (is_enabled(GM_BLEND))
			mode |= GS_PRMODE_ABE;
		if (is_enabled(GM_ANTIALIAS))
			mode |= GS_PRMODE_AA1;
		put_reg64(p, PS2_GS_PRMODE, mode);
		p += 4;
	}
	if (dirty & GM_DIRTY_DITHER) {
		int dither = PS2_GS_DTHE_OFF;
		if (is_enabled(GM_DITHER))
			dither = PS2_GS_DTHE_ON;
		put_reg64(p, PS2_GS_DTHE, dither);
		p += 4;
	}
	if (dirty & GM_DIRTY_BLEND) {
		put_reg(p, PS2_GS_ALPHA_1, gs_alpha(fBlendFunc), GS_ALPHA_ONE);
		p += 4;
	}
	if (dirty & GM_DIRTY_TEST) {
		int test = 0;
		if (is_enabled(GM_ALPHA_TEST)) {
			test = s_alphaTestTable[fAlphaFunc];
			test |= fAlphaRef << GS_TEST_AREF_SHIFT;
			test |= GS_TEST_AFAIL_FB_ONLY;
		}
		if (is_enabled(GM_STENCIL_TEST)) {
			test |= GS_TEST_DATE;
			if (fStencilRef)
				test |= GS_TEST_DATM;
		}
		if (is_enabled(GM_DEPTH_TEST))
			test |= s_depthTestTable[fDepthFunc] << GS_TEST_ZTE_SHIFT;
		else
			test |= s_depthTestTable[GM_ALWAYS] << GS_TEST_ZTE_SHIFT;
		put_reg64(p, PS2_GS_TEST_1, test);
		p += 4;
	}
	if (dirty & (GM_DIRTY_TEXTURE | GM_DIRTY_TEXFUNC)) {
		int low = fTex0[0];
		int high = fTex0[1] | (fTexFuncB << 2) | (fTexFuncA << 3);
		put_reg(p, PS2_GS_TEXFLUSH, 0);
		put_reg(p + 4, PS2_GS_TEX0_1, low, high);
		p += 8;
	}
	if (dirty & GM_DIRTY_TEXFILTER) {
		put_reg64(p, PS2_GS_TEX1_1,
		    PS2_GS_SETREG_TEX1(fTexLodLcm, fMipmapLevel, fTexFilterMag, fTexFilterMin, 1, fTexLodL, fTexLodK));
		p += 4;
	}
	if (dirty & GM_DIRTY_TEXWRAP) {
		int wrapS = fTexWrapS;
		int wrapT = fTexWrapT;
		int minU, minV, maxU, maxV;
		if (is_enabled(GM_TEXTURE_FIT)) {
			if (wrapS == GM_WRAP_CLAMP)
				wrapS = GM_WRAP_REGION_CLAMP;
			if (wrapT == GM_WRAP_CLAMP)
				wrapT = GM_WRAP_REGION_CLAMP;
			minU = fFitRegion.x;
			minV = fFitRegion.y;
			maxU = fFitRegion.width - 1;
			maxV = fFitRegion.height - 1;
		} else {
			minU = fTexWrapRegion.x;
			minV = fTexWrapRegion.y;
			maxU = fTexWrapRegion.width - 1;
			maxV = fTexWrapRegion.height - 1;
		}
		if (wrapS == GM_WRAP_REGION_CLAMP)
			maxU += minU;
		if (wrapT == GM_WRAP_REGION_CLAMP)
			maxV += minV;
		put_reg64(p, PS2_GS_CLAMP_1, PS2_GS_SETREG_CLAMP(wrapS, wrapT, minU, maxU, minV, maxV));
		p += 4;
	}

	int words = p - start;
	if (words <= 8) {
		fPacket.end_packet(start);
		return;
	}
	int qwc = words / 4;
	start[0] = 0;
	start[1] = 0;
	start[2] = PS2_VIF_SET_CODE(0, 0, PS2_VIF_FLUSH, 0);
	start[3] = PS2_VIF_SET_CODE(0, 0, PS2_VIF_DIRECT, 0) | (qwc - 1);
	start[4] = GIF_TAG_LO(qwc - 2);
	start[5] = GIF_TAG_HI(0, 0, 1);
	start[6] = PS2_GIFTAG_REGS_AD;
	start[7] = 0;
	words = fPacket.end_packet(p);
	fPacket.put_packet(start, words);
}

/* Headers of an ELF file, only the fields used here. */
struct elf_header {
	/* 0x00 */ char pad_00[32];
	/* 0x20 */ int shoff;
	/* 0x24 */ char pad_24[10];
	/* 0x2E */ short shentsize;
	/* 0x30 */ short shnum;
	/* 0x32 */ short shstrndx;
}; /* size = 0x34 */

struct elf_section {
	/* 0x00 */ int name;
	/* 0x04 */ char pad_04[12];
	/* 0x10 */ int offset;
	/* 0x14 */ int size;
	/* 0x18 */ char pad_18[16];
}; /* size = 0x28 */

/* Loads the section `name` of an ELF file into a new buffer. */
int gm_graph::load_section(const char *path, const char *name, void **data, int *size)
{
	*data = 0;
	*size = 0;
	FILE *fp = fopen(path, "rb");
	if (fp == 0)
		return 0;

	elf_header header;
	elf_section section;
	fread(&header, sizeof(header), 1, fp);
	fseek(fp, header.shentsize * header.shstrndx + header.shoff, SEEK_SET);
	fread(&section, sizeof(section), 1, fp);
	char *names = new char[section.size];
	fseek(fp, section.offset, SEEK_SET);
	fread(names, section.size, 1, fp);
	for (int i = 0; i < header.shnum; i++) {
		fseek(fp, header.shentsize * i + header.shoff, SEEK_SET);
		fread(&section, sizeof(section), 1, fp);
		if (strcmp(names + section.name, name) == 0) {
			*size = section.size;
			*data = new char[section.size];
			fseek(fp, section.offset, SEEK_SET);
			fread(*data, *size, 1, fp);
		}
	}
	delete[] names;
	fclose(fp);
	return *data != 0;
}
