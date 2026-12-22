/*
 * DNAS2 module 70 code scrambling: the transforms that dnas2m70_scramble.c and dnas2m70_descramble.c run. Each one
 * transforms the words of [start, end), except those whose offset from base is in the list excl, and returns 0.
 */

#ifndef DNAS2M70_TRANSFORMS_H
#define DNAS2M70_TRANSFORMS_H

#include "dnas/dnas2scramble.h"

#define DNAS2_XOR1 0x09F8ED17
#define DNAS2_XOR2 0xA95128C3

/* Rotations of a word. */
#define DNAS2_ROTL(w, n) \
	((((w) << (n)) & (0xFFFFFFFF << (n))) | (((w) >> (32 - (n))) & (0xFFFFFFFF >> (32 - (n)))))
#define DNAS2_ROTR(w, n) \
	((((w) >> (n)) & (0xFFFFFFFF >> (n))) | (((w) << (32 - (n))) & (0xFFFFFFFF << (32 - (n)))))

/* Moves the bytes 0, 1, 2 and 3 of a word to 2, 0, 3 and 1; the second macro moves them back. */
#define DNAS2_PERMUTE(w) \
	((((w) << 16) & 0x00FF0000) | (((w) >> 8) & 0xFF) | (((w) << 8) & 0xFF000000) | (((w) >> 16) & 0xFF00))
#define DNAS2_UNPERMUTE(w) \
	((((w) << 8) & 0xFF00) | (((w) << 16) & 0xFF000000) | (((w) >> 16) & 0xFF) | (((w) >> 8) & 0x00FF0000))

/* Scrambling */
int __sce_dnas2_symbol70023(int start, int end, char *base, int nexcl, const int *excl);
int __sce_dnas2_symbol70025(int start, int end, char *base, int nexcl, const int *excl);
int __sce_dnas2_symbol70049(int start, int end, char *base, int nexcl, const int *excl);
int __sce_dnas2_symbol70050(int start, int end, char *base, int nexcl, const int *excl);
int __sce_dnas2_symbol70051(int start, int end, char *base, int nexcl, const int *excl);
int __sce_dnas2_symbol70017(int start, int end, char *base, int nexcl, const int *excl);
int __sce_dnas2_symbol70019(int start, int end, char *base, int nexcl, const int *excl);
int __sce_dnas2_symbol70021(int start, int end, char *base, int nexcl, const int *excl);

/* Descrambling: the inverses, in the same order */
int __sce_dnas2_symbol70006(int start, int end, char *base, int nexcl, const int *excl);
int __sce_dnas2_symbol70008(int start, int end, char *base, int nexcl, const int *excl);
int __sce_dnas2_symbol70010(int start, int end, char *base, int nexcl, const int *excl);
int __sce_dnas2_symbol70012(int start, int end, char *base, int nexcl, const int *excl);
int __sce_dnas2_symbol70014(int start, int end, char *base, int nexcl, const int *excl);
int __sce_dnas2_symbol70000(int start, int end, char *base, int nexcl, const int *excl);
int __sce_dnas2_symbol70002(int start, int end, char *base, int nexcl, const int *excl);
int __sce_dnas2_symbol70004(int start, int end, char *base, int nexcl, const int *excl);

#endif
