/*
 * DNAS2 auth module (11) table dispatcher dnas2_auth_scramble: runs a list of handlers
 * packed in the descriptor of `id`.
 */

#include "scramble.h"
#include "xform_desc.h"
#include "dnas/dnas2scramble.h"

/* The transforms, selected by the 4-bit fields of a descriptor. */
static DnasHandler dnas2_scramble_ops[8] = {
	(DnasHandler)dnas2_auth_scr_xor1,
	(DnasHandler)dnas2_auth_scr_xor2,
	(DnasHandler)dnas2_auth_scr_rotl13,
	(DnasHandler)dnas2_auth_scr_rotl8,
	(DnasHandler)dnas2_auth_scr_perm,
	(DnasHandler)dnas2_auth_scr_rotl13_xor1,
	(DnasHandler)dnas2_auth_scr_rotl8_xor2_perm,
	(DnasHandler)dnas2_auth_scr_perm_rotl13_rotl8_xor1,
};

/* Scrambles [start, end) with the transforms listed in the descriptor of `id`:
 * the handler count in its top 4 bits and one 4-bit table index per handler,
 * from the lowest nibble up. */
int dnas2_auth_scramble(void *start, void *end, void *base, int id, void *nexcl, void *excl)
{
	int desc = dnas2_auth_xform_desc(id);
	int count = (int)((unsigned int)desc >> 28);
	int i = 0;

	if (count != 0) {
		do {
			dnas2_scramble_ops[(desc >> (i * 4)) & 0xF](start, end, base, nexcl, excl);
			i++;
		} while (i < count);
	}
	return 0;
}
