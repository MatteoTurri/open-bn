/*
 * DNAS2 code transforms run by the table dispatchers. Each one transforms
 * every word in [start, end) except those whose offset from base appears in the exclusion list
 * excl[0..nexcl).
 */

#ifndef DNAS2SCRAMBLE_H
#define DNAS2SCRAMBLE_H

#include "dnas2_names.h"

/* Entry of the handler tables of the scramble and descramble dispatchers. */
typedef int (*DnasHandler)(void *, void *, void *, void *, void *);

/* The auth module */
int dnas2_auth_scr_rotl13_xor1(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_auth_scr_rotl8_xor2_perm(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_auth_scr_perm_rotl13_rotl8_xor1(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_auth_scr_xor1(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_auth_scr_xor2(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_auth_scr_rotl13(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_auth_scr_rotl8(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_auth_scr_perm(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_auth_unscr_xor1_rotr13(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_auth_unscr_perm_xor2_rotr8(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_auth_unscr_xor1_rotr8_rotr13_perm(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_auth_unscr_xor1(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_auth_unscr_xor2(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_auth_unscr_rotr13(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_auth_unscr_rotr8(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_auth_unscr_perm(int start, int end, char *base, int nexcl, const int *excl);

/* The content module */
int dnas2_content_scr_rotl13_xor1(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_content_scr_rotl8_xor2_perm(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_content_scr_perm_rotl13_rotl8_xor1(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_content_scr_xor1(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_content_scr_xor2(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_content_scr_rotl13(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_content_scr_rotl8(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_content_scr_perm(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_content_unscr_xor1_rotr13(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_content_unscr_perm_xor2_rotr8(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_content_unscr_xor1_rotr8_rotr13_perm(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_content_unscr_xor1(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_content_unscr_xor2(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_content_unscr_rotr13(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_content_unscr_rotr8(int start, int end, char *base, int nexcl, const int *excl);
int dnas2_content_unscr_perm(int start, int end, char *base, int nexcl, const int *excl);

#endif
