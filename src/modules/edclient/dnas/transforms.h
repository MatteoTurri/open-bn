/*
 * DNAS2 kakin module (70) code scrambling: the transforms that scramble.c and descramble.c run. Each one
 * transforms the words of [start, end), except those whose offset from base is in the list excl, and returns 0.
 */

#ifndef DNAS2_KAKIN_TRANSFORMS_H
#define DNAS2_KAKIN_TRANSFORMS_H

#include "dnas/dnas2scramble.h"
#include "dnas/dnas2_names.h"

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
int dnas2_kakin_scr_xor1(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_kakin_scr_xor2(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_kakin_scr_rotl13(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_kakin_scr_rotl8(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_kakin_scr_perm(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_kakin_scr_rotl13_xor1(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_kakin_scr_rotl8_xor2_perm(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_kakin_scr_perm_rotl13_rotl8_xor1(int start, int end, char *base, int nexcl, const int *excl);

/* Descrambling: the inverses, in the same order */
int dnas2_kakin_unscr_xor1(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_kakin_unscr_xor2(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_kakin_unscr_rotr13(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_kakin_unscr_rotr8(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_kakin_unscr_perm(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_kakin_unscr_xor1_rotr13(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_kakin_unscr_perm_xor2_rotr8(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_kakin_unscr_xor1_rotr8_rotr13_perm(int start, int end, char *base, int nexcl, const int *excl);

#endif
