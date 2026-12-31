/*
 * gm_graph: the immediate-mode 3D renderer on top of gm_packet: matrix stacks, lights, material, texture, display
 * lists and vertex arrays. The setters only store the state and mark it dirty; flush_state() sends it before drawing.
 */

#ifndef GM_GRAPH_H
#define GM_GRAPH_H

#include "gm_packet.h"
#include "programs/bn_asap/gfx/gm_vertex.h"
#include "gfx/gm_window.h"
#include "gm_types.h"

/* State that Enable and Disable switch: the bit numbers of gm_graph::fEnable. The VU1 program gets the whole word. */
enum {
	GM_TEXTURE,
	GM_FOG,
	GM_BLEND,
	GM_ANTIALIAS,
	GM_DITHER,
	GM_ALPHA_TEST,
	GM_STENCIL_TEST,  /* the GS destination alpha test */
	GM_DEPTH_TEST,
	GM_LIGHTING,
	GM_CULL_FACE,  /* 9, 11 and 13 matter only to the VU1 program */
	GM_NORMALIZE,  /* normalize the normals: the VU1 program of this version always does it */
	GM_CLIP,  /* clip the triangle strips that cross the view volume, instead of dropping their triangles */
	GM_TEXTURE_FIT,  /* texture coordinates 0..1 span the image, not its GS texture */
	GM_TEXTURE_PERSPECTIVE,
	GM_LIGHT0 = 24  /* GM_LIGHT0 + n: light n */
};

/* Matrix modes (MatrixMode, GetMatrix, LoadMatrix, ...): one matrix stack each. */
enum {
	GM_MATRIX_MODEL,
	GM_MATRIX_VIEW,
	GM_MATRIX_PROJECTION,
	GM_MATRIX_TEXTURE,
	GM_MATRIX_VIEWPORT,  /* Viewport and DepthRange */
	GM_NUM_MATRIX_MODES
};

/* Primitive kinds of DrawArrays: the GS PRIM types. */
enum {
	GM_PRIM_POINT,
	GM_PRIM_LINE,
	GM_PRIM_LINE_STRIP,
	GM_PRIM_TRIANGLE,
	GM_PRIM_TRIANGLE_STRIP,
	GM_PRIM_TRIANGLE_FAN,
	GM_PRIM_SPRITE
};

/* Compare functions of AlphaFunc, DepthFunc and StencilFunc. */
enum {
	GM_NEVER,
	GM_LESS,
	GM_EQUAL,
	GM_LEQUAL,
	GM_GREATER,
	GM_NOTEQUAL,
	GM_GEQUAL,
	GM_ALWAYS
};

/* The display buffer of fDisp as a color buffer (SetColorBuffer, CopyColorBuffer) or as a texture (SetTexture). */
#define GM_DISPLAY_BUFFER (-1)

/* SetVertexShader: the program that Init loads. */
#define GM_DEFAULT_SHADER (-1)

/* FrontFace: the faces that GM_CULL_FACE keeps. */
#define GM_FACE_BACK  0
#define GM_FACE_FRONT 1

/* ShadeModel: GS PRMODE IIP. */
#define GM_SHADE_FLAT   0
#define GM_SHADE_SMOOTH 1

/* StencilOp: what happens to the stencil, the high bit of the destination alpha. This version ignores it. */
#define GM_STENCIL_KEEP 1
#define GM_STENCIL_SET  3

/* TexGen(mode, source): how the VU1 program makes the texture coordinates, and from which component of the vertex. */
#define GM_TEXGEN_COPY      0  /* the component as it is */
#define GM_TEXGEN_MATRIX    1  /* times the texture matrix */
#define GM_TEXGEN_PROJECTED 2  /* the same, divided by its w */
#define GM_TEXGEN_SCREEN    3  /* the same as GM_TEXGEN_MATRIX, plus the position on the screen (0..1) */
#define GM_TEXGEN_DISPLACED 4  /* the position on the screen of the vertex moved by GM_TEXGEN_MATRIX */

#define GM_TEXGEN_TEXCOORD GM_VERTEX_TEXCOORD

/* Types of a light. */
enum {
	GM_LIGHT_DIRECTIONAL,
	GM_LIGHT_POINT,
	GM_LIGHT_SPOT  /* LightCone */
};

#define GM_MAX_LIGHTS 8

/* The farthest depth of the 16-bit Z buffer. */
#define GM_DEPTH_MAX 65535.0f

/* BlendFunc modes (Cs source color, Cd destination color, As source alpha), plus the modifier bits. */
#define GM_BLEND_COPY       0       /* Cs */
#define GM_BLEND_ALPHA      1       /* (Cs - Cd) * As + Cd */
#define GM_BLEND_ADD        2       /* Cs * As + Cd */
#define GM_BLEND_SUB        3       /* Cd - Cs * As */
#define GM_BLEND_KEEP       4       /* Cd: the color buffer is left as it is */
#define GM_BLEND_DEST_ALPHA 0x100   /* destination alpha instead of As */
#define GM_BLEND_FIX_ALPHA  0x200   /* the fixed alpha 1.0 instead of As */
#define GM_BLEND_SWAP       0x1000  /* swap Cs and Cd */

/* TexFunc(function, component): the GS TEX0 TFX and TCC fields. */
enum {
	GM_TEXFUNC_MODULATE,
	GM_TEXFUNC_DECAL,
	GM_TEXFUNC_HIGHLIGHT,
	GM_TEXFUNC_HIGHLIGHT2
};
enum {
	GM_TEXFUNC_RGB,  /* the alpha comes from the vertex color */
	GM_TEXFUNC_RGBA  /* the alpha comes from the texture */
};

/* TexFilter(magnification, minification): the GS TEX1 MMAG and MMIN values. */
enum {
	GM_FILTER_NEAREST,
	GM_FILTER_LINEAR,
	GM_FILTER_NEAREST_MIPMAP_NEAREST,
	GM_FILTER_NEAREST_MIPMAP_LINEAR,
	GM_FILTER_LINEAR_MIPMAP_NEAREST,
	GM_FILTER_LINEAR_MIPMAP_LINEAR
};

/* TexWrap(s, t): the GS CLAMP WMS and WMT values. */
enum {
	GM_WRAP_REPEAT,
	GM_WRAP_CLAMP,
	GM_WRAP_REGION_CLAMP,  /* clamp to TexWrapRegion */
	GM_WRAP_REGION_REPEAT
};

/* A display list; the public functions pass it around as an int handle. */
struct gm_gslist {
	/* 0x00 */ unsigned fKeepMatrix;  /* bits of fDirtyMatrix that were clean at the first flush of the list */
	/* 0x04 */ unsigned fKeepState;  /* the same for fDirtyState */
	/* 0x08 */ int *fHead;  /* DMA chain in the packet heap */
	/* 0x0C */ int fStateSaved;  /* the two masks are set */
}; /* size = 0x10 */

struct gm_rect {
	int x, y, width, height;
};

struct gm_clear {
	/* 0x00 */ vec4 color;
	/* 0x10 */ float depth;
	/* 0x14 */ int stencil;
}; /* size = 0x20 */

struct gm_fog {
	/* 0x00 */ int mode;
	/* 0x10 */ vec4 color;
	/* 0x20 */ float near, far;
}; /* size = 0x30 */

struct gm_material {
	/* 0x00 */ vec4 color;
	/* 0x10 */ vec4 diffuse;
	/* 0x20 */ vec4 specular;
	/* 0x30 */ vec4 emission;
	/* 0x40 */ float exponent;  /* of the specular light */
}; /* size = 0x50 */

/* A light, as the VU1 program wants it: SetLight copies the vectors into matrices with a column for each light. */
struct gm_light {
	/* 0x00 */ int fType;  /* GM_LIGHT_* */
	/* 0x04 */ int pad_04[3];
	/* 0x10 */ vec4 fColor;
	/* 0x20 */ float fRange[2];  /* LightRange */
	/* 0x28 */ float fCone[4];  /* LightCone */
	/* 0x38 */ int pad_38[2];
	/* 0x40 */ vec4 fDirection;  /* normalized */
	/* 0x50 */ vec4 fPosition;
}; /* size = 0x60 */

class gm_graph {
public:
	gm_graph();
	~gm_graph();

	int Init(int dbufSize, int heapSize);
	void Term();
	void SetWindow(int x, int y, int width, int height, float near, float far);
	void SetTextureManager(int manager);
	int GetTextureManager();
	void Start();
	void Finish();
	void Flush();
	void SwapBuffers();
	void SetPixelOffset(float x, float y);

	void Clear();
	void ClearColor(const vec4 &c);
	void ClearDepth(float depth);
	void ClearStencil(int stencil);
	void ClearColor(float r, float g, float b, float a);

	void MatrixMode(int mode);
	void PushMatrix();
	void PopMatrix();
	const mat4 &GetMatrix();
	void LoadIdentity();
	void LoadMatrix(const mat4 &m);
	void MultMatrix(const mat4 &m);
	void Translate(const vec4 &v);
	void Translate(float x, float y, float z);
	void Rotate(float angle, const vec4 &axis);
	void Rotate(float angle, float x, float y, float z);
	void RotateX(float angle);
	void RotateY(float angle);
	void RotateZ(float angle);
	void RotateYXZ(const vec4 &v);
	void RotateYXZ(float x, float y, float z);
	void RotateZYX(const vec4 &v);
	void RotateZYX(float x, float y, float z);
	void Scale(const vec4 &v);
	void Scale(float x, float y, float z);
	void Perspective(float fov, float aspect, float near, float far);
	void Frustum(float left, float right, float bottom, float top, float near, float far);
	void Ortho(float left, float right, float bottom, float top, float near, float far);
	void LookAt(const vec4 &eye, const vec4 &center, const vec4 &up);
	void LookAt(float ex, float ey, float ez, float cx, float cy, float cz, float ux, float uy, float uz);
	void Billboard(const vec4 &eye);
	const mat4 &GetMatrix(int mode);
	void LoadIdentity(int mode);
	void LoadMatrix(int mode, const mat4 &m);
	void Viewport(int x, int y, int width, int height);
	void Viewport(float x, float y, float width, float height);
	void DepthRange(float near, float far);

	void Fog(int mode, const vec4 &color, float near, float far);
	void Ambient(const vec4 &c);
	/* Without a position the light keeps the one it has. */
	void Light(int index, int type, const vec4 &color, const vec4 &direction,
	    const vec4 &position = *(const vec4 *)0);
	void LightRange(int index, float a, float b);
	void LightCone(int index, float a, float b, float c, float d);
	void Ambient(float r, float g, float b, float a);
	void Color(const vec4 &c);
	void Diffuse(const vec4 &c);
	void Specular(const vec4 &c, float exponent);
	void Emission(const vec4 &c);
	void Color(float r, float g, float b, float a);
	void Diffuse(float r, float g, float b, float a);
	void Specular(float r, float g, float b, float a, float exponent);
	void Emission(float r, float g, float b, float a);

	int CreateTexture(const char *name);
	int CreateTexture(void *pixels, int psm, int width, int height, void *clut, int clutPsm, int bank);
	void DeleteTexture(int texture);
	void SetTexture(int texture);
	void TexFunc(int function, int component);
	void TexFilter(int magnification, int minification);
	void TexWrap(int s, int t);
	void TexGen(int mode, int source);
	void TexCrop(float x, float y, float width, float height);
	void TexWrapRegion(int x, int y, int width, int height);
	void TexLodFunc(int lcm, int l, int k);

	int CreateColorBuffer(int width, int height);
	void DeleteColorBuffer(int buffer);
	void SetColorBuffer(int buffer);
	void CopyColorBuffer(int dst, int src, const vec4 &color);

	int CreateVertexShader(const char *path);
	int CreateVertexShader(const void *data, int size);
	void DeleteVertexShader(int shader);
	void SetVertexShader(int shader);

	int CreateList();
	void DeleteList(int list);
	int CallList(int list);
	int BeginList(int list);
	int EndList();

	void Enable(int state, bool on);
	void Disable(int state, bool off);
	void FrontFace(int face);
	void ShadeModel(int smooth);
	void DepthMask(bool write);
	void ColorMask(int r, int g, int b, int a);
	void AlphaFunc(int function, int reference);
	void BlendFunc(int mode);
	void DepthFunc(int function);
	void StencilFunc(int function, int reference);
	void StencilOp(int fail, int depthFail, int depthPass);
	void SetOption(int value);

	void SetArrays(void *vertices, int format, int count, int stride, int flags);
	void DrawArrays(int kind, int start, int count, int number);

	int IsInitialized() const { return fState; }  /* GM_STATE_* */
	gm_packet &GetPacket() { return fPacket; }

private:
	void send_vertices(int start);
	void send_draw(int kind, int offset, int count, int vertices, int done);
	void reset_state();
	void flush_state();
	void flush_textures();
	void flush_vsh_state();
	void flush_gpu_state();
	int load_section(const char *path, const char *name, void **data, int *size);

	int is_enabled(int state) const { return (fEnable >> state) & 1; }

	/* 0x000 */ int fState;  /* GM_STATE_* */
	/* 0x004 */ gm_packet fPacket;
	/* 0x068 */ gm_window fDisp;
	/* 0x0A8 */ int fDefaultVertexShader;
	/* 0x0AC */ char *fArrayPtr;
	/* 0x0B0 */ int fArrayFormat;  /* GM_VERTEX_* */
	/* 0x0B4 */ int fArrayCount;
	/* 0x0B8 */ int fArrayStride;
	/* 0x0BC */ int fCurMatrixMode;
	/* 0x0C0 */ mat4_stack *fCurMatrixPtr;
	/* 0x0D0 */ mat4_stack fMatrixStack[GM_NUM_MATRIX_MODES];
	/* 0x2B0 */ unsigned fDirtyMatrix;  /* 1 << matrix mode, GM_DIRTY_LIGHT0 << light */
	/* 0x2B4 */ unsigned fDirtyState;  /* GM_DIRTY_* */
	/* 0x2B8 */ int fEnable;  /* 1 << GM_TEXTURE, ... */
	/* 0x2BC */ gm_rect fViewport;
	/* 0x2CC */ float fDepthNear, fDepthFar;
	/* 0x2E0 */ gm_clear fClear;
	/* 0x300 */ gm_fog fFog;
	/* 0x330 */ vec4 fAmbient;
	/* 0x340 */ gm_light fLights[GM_MAX_LIGHTS];  /* only the first four are sent */
	/* 0x640 */ gm_material fMaterial;
	/* 0x690 */ int fTexture;  /* handle, 0 none, or GM_DISPLAY_BUFFER */
	/* 0x694 */ int fColorBuffer;  /* handle; 0 is GM_DISPLAY_BUFFER too */
	/* 0x698 */ int fVertexShader;  /* handle or GM_DEFAULT_SHADER */
	/* 0x69C */ gm_gslist *fCurList;
	/* 0x6A0 */ int fTexGenMode, fTexGenSource;
	/* 0x6A8 */ int fTexFuncA, fTexFuncB;
	/* 0x6B0 */ int fTexWrapS, fTexWrapT;
	/* 0x6B8 */ int fTexFilterMag, fTexFilterMin;
	/* 0x6C0 */ vec4 fTexCrop;  /* x, y, width, height */
	/* 0x6D0 */ gm_rect fTexWrapRegion;
	/* 0x6E0 */ int fTexLodLcm, fTexLodL, fTexLodK;
	/* 0x6EC */ int fFrontFace;  /* GM_FACE_* */
	/* 0x6F0 */ int fShadeModel;  /* GM_SHADE_* */
	/* 0x6F4 */ int fDepthMask;
	/* 0x6F8 */ int fColorMask;  /* RGBA, a byte each */
	/* 0x6FC */ int fAlphaFunc, fAlphaRef;
	/* 0x704 */ int fBlendFunc;
	/* 0x708 */ int fDepthFunc;
	/* 0x70C */ int fStencilFunc, fStencilRef;
	/* 0x714 */ int fStencilOpFail, fStencilOpDepthFail, fStencilOpDepthPass;
	/* 0x720 */ int fOption;  /* written by SetOption, never read */
	/* 0x724 */ float fDepthScale;  /* written with the projection, never read */
	/* 0x728 */ int fVertexBlock;  /* first vertex of the block in the VU1 memory */
	/* 0x72C */ int fTex0[2];  /* GS TEX0 */
	/* 0x734 */ int fMipmapLevel;
	/* 0x738 */ char pad_738[0x840 - 0x738];
	/* With GM_TEXTURE_FIT, instead of the crop and of the region: */
	/* 0x840 */ vec4 fFitCrop;
	/* 0x850 */ gm_rect fFitRegion;
}; /* size = 0x860 */

#endif
