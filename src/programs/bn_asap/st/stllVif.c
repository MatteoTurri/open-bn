/*
 * The codes of the VIF commands.
 */

#include <linux/ps2/ee.h>
#include "stll.h"

/* UNPACK of vectors of one and of four 32-bit elements. */
#define VIF_UNPACK_S_32 (PS2_VIF_UNPACK | 0x0)
#define VIF_UNPACK_V4_32 (PS2_VIF_UNPACK | 0xC)
#define VIF_UNPACK_FLG 0x8000 /* adds TOPS to the address */

/* Returns 0 for a command that is not in the list; flg is VIF_UNPACK_FLG or 0. */
u_int stllVif__MakeVifCode(int cmd, int num, int immediate, int flg)
{
	num &= 0xFF;
	immediate &= 0xFFFF;

	switch (cmd) {
	case VIF_UNPACK_S_32:
	case VIF_UNPACK_V4_32:
		return (cmd << 24) | (num << 16) | immediate | (flg & VIF_UNPACK_FLG);
	case PS2_VIF_STCYCL:
	case PS2_VIF_OFFSET:
	case PS2_VIF_BASE:
	case PS2_VIF_ITOP:
	case PS2_VIF_FLUSHE:
	case PS2_VIF_FLUSH:
	case PS2_VIF_FLUSHA:
	case PS2_VIF_MSCAL:
	case PS2_VIF_MSCALF:
	case PS2_VIF_MSCNT:
	case PS2_VIF_DIRECT:
	case PS2_VIF_DIRECTHL:
		return (cmd << 24) | immediate;
	default:
		return 0;
	}
}
