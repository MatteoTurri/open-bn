/*
 * Vertex records and the format flags of gm_graph::SetArrays.
 */

#ifndef ASAP_GM_VERTEX_H
#define ASAP_GM_VERTEX_H

/* Vertex format flags of SetArrays, in the order of the components in a vertex. */
#define GM_VERTEX_POSITION 1  /* three floats */
#define GM_VERTEX_NORMAL   2  /* three floats */
#define GM_VERTEX_COLOR    4  /* four bytes, RGBA */
#define GM_VERTEX_TEXCOORD 8  /* two floats */

#define GM_VERTEX_PC   (GM_VERTEX_POSITION | GM_VERTEX_COLOR)
#define GM_VERTEX_PCT  (GM_VERTEX_POSITION | GM_VERTEX_COLOR | GM_VERTEX_TEXCOORD)
#define GM_VERTEX_PNCT (GM_VERTEX_POSITION | GM_VERTEX_NORMAL | GM_VERTEX_COLOR | GM_VERTEX_TEXCOORD)

/* Packed vertex color, written as one word or byte by byte (c[0] red ... c[3] alpha). */
union gmVertexColor {
	unsigned int rgba;
	unsigned char c[4];
};

/* GM_VERTEX_PC: position, color. */
struct gmVertexPC {
	/* 0x00 */ float x, y, z;
	/* 0x0C */ union gmVertexColor color;
}; /* size = 0x10 */

/* GM_VERTEX_PCT: position, color, texture coordinates. */
struct gmVertexPCT {
	/* 0x00 */ float x, y, z;
	/* 0x0C */ union gmVertexColor color;
	/* 0x10 */ float u, v;
}; /* size = 0x18 */

/* GM_VERTEX_PNCT: position, normal, color, texture coordinates. */
struct gmVertexPNCT {
	/* 0x00 */ float x, y, z;
	/* 0x0C */ float nx, ny, nz;
	/* 0x18 */ union gmVertexColor color;
	/* 0x1C */ float u, v;
}; /* size = 0x24 */

#endif
