/*
 * mat4_stack, the matrix stack of a matrix mode of gm_graph (each level is a matrix and a scale), and the default
 * size of the screen.
 */

#ifndef GM_TYPES_H
#define GM_TYPES_H

#include "vec.h"

#define MAT4_STACK_LEVELS 32

/* The screen of a gm_window and the viewport of a camera until they are set. */
#define GM_DEFAULT_WIDTH  640
#define GM_DEFAULT_HEIGHT 448

inline void mat4_set_identity(mat4 &m)
{
	m.m0.Set(1.0f, 0.0f, 0.0f, 0.0f);
	m.m1.Set(0.0f, 1.0f, 0.0f, 0.0f);
	m.m2.Set(0.0f, 0.0f, 1.0f, 0.0f);
	m.m3.Set(0.0f, 0.0f, 0.0f, 1.0f);
}

struct mat4_stack {
	/* 0x00 */ int fMaxDepth;
	/* 0x04 */ int fDepth;
	/* 0x08 */ mat4 *fBase; /* MAT4_STACK_LEVELS matrices, aligned to 16 bytes; the current one is fBase[fDepth] */
	/* 0x0C */ vec4 *fScales; /* as many scales after the matrices; w is 0 when there is no scale */
	/* 0x10 */ mutable mat4 fDerived; /* current matrix with its scale, for get_current() */
	/* 0x50 */ mutable int fDerivedValid;
	/* 0x54 */ void *fRawAlloc; /* the allocation that fBase and fScales point into */

	mat4_stack()
	{
		fMaxDepth = MAT4_STACK_LEVELS - 1;
		fDepth = 0;
		void *raw = new char[MAT4_STACK_LEVELS * (sizeof(mat4) + sizeof(vec4)) + 16];
		int aligned = ((int)raw + 15) / 16 * 16;
		fBase = (mat4 *)aligned;
		fRawAlloc = raw;
		fScales = (vec4 *)(aligned + MAT4_STACK_LEVELS * sizeof(mat4));
		clear();
	}
	~mat4_stack()
	{
		if (fRawAlloc)
			delete[] (char *)fRawAlloc;
	}

	void clear();
	void load_identity();
	void load_matrix(const mat4 &m);
	void mult_matrix(const mat4 &m);
	const mat4 &get_current() const;
	const mat4 &top() const { return fBase[fDepth]; }

	/* The current matrix as a value. */
	mat4_stack &operator=(const mat4 &m)
	{
		load_matrix(m);
		return *this;
	}
	mat4_stack &operator*=(const mat4 &m)
	{
		mult_matrix(m);
		return *this;
	}
	operator const mat4 &() const { return get_current(); }
}; /* size = 0x60 */

inline void mat4_stack::clear()
{
	fDepth = 0;
	load_identity();
}

inline void mat4_stack::load_identity()
{
	mat4_set_identity(fBase[fDepth]);
	fScales[fDepth].Set(1.0f, 1.0f, 1.0f, 1.0f);
	fScales[fDepth].w = 0.0f;
}

inline void mat4_stack::load_matrix(const mat4 &m)
{
	fBase[fDepth] = m;
	fDerivedValid = 0;
}

inline void mat4_stack::mult_matrix(const mat4 &m)
{
	fBase[fDepth] = fBase[fDepth] * m;
	fDerivedValid = 0;
}

inline const mat4 &mat4_stack::get_current() const
{
	int depth = fDepth;
	if (fScales[depth].w == 0.0f)
		return fBase[depth];
	if (!fDerivedValid) {
		fDerived = fBase[depth] * mat4_scale(fScales[depth]);
		fDerivedValid = 1;
	}
	return fDerived;
}

#endif
