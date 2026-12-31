/* The values of the GS registers, the GIF tags and the VIF codes. */

#ifndef SCE_EESTRUCT_H
#define SCE_EESTRUCT_H

#include <eetypes.h>

/* GS general purpose register addresses, as used in A+D packets */
#define SCE_GS_BITBLTBUF    0x50
#define SCE_GS_TRXPOS       0x51
#define SCE_GS_TRXREG       0x52
#define SCE_GS_TRXDIR       0x53
#define SCE_GS_FINISH       0x61

/* pixel formats */
#define SCE_GS_PSMCT32      0x00
#define SCE_GS_PSMCT24      0x01
#define SCE_GS_PSMCT16      0x02
#define SCE_GS_PSMCT16S     0x0a
#define SCE_GS_PSMT8        0x13
#define SCE_GS_PSMT4        0x14
#define SCE_GS_PSMT8H       0x1b
#define SCE_GS_PSMT4HL      0x24
#define SCE_GS_PSMT4HH      0x2c
#define SCE_GS_PSMZ32       0x30
#define SCE_GS_PSMZ24       0x31
#define SCE_GS_PSMZ16       0x32
#define SCE_GS_PSMZ16S      0x3a

#define SCE_GS_SET_BITBLTBUF(sbp, sbw, spsm, dbp, dbw, dpsm) \
    ((u_long)(sbp) | ((u_long)(sbw) << 16) | ((u_long)(spsm) << 24) | \
     ((u_long)(dbp) << 32) | ((u_long)(dbw) << 48) | ((u_long)(dpsm) << 56))
#define SCE_GS_SET_TRXPOS(ssax, ssay, dsax, dsay, dir) \
    ((u_long)(ssax) | ((u_long)(ssay) << 16) | ((u_long)(dsax) << 32) | \
     ((u_long)(dsay) << 48) | ((u_long)(dir) << 59))
#define SCE_GS_SET_TRXREG(rrw, rrh) \
    ((u_long)(rrw) | ((u_long)(rrh) << 32))
#define SCE_GS_SET_TRXDIR(xdr) ((u_long)(xdr))      /* 0: to the GS, 1: from it */

/* GIF tag */
#define SCE_GIF_PACKED_AD   0x0e
#define SCE_GIF_PACKED      0
#define SCE_GIF_IMAGE       2
#define SCE_GIF_SET_TAG(nloop, eop, pre, prim, flg, nreg) \
    ((u_long)(nloop) | ((u_long)(eop) << 15) | ((u_long)(pre) << 46) | \
     ((u_long)(prim) << 47) | ((u_long)(flg) << 58) | ((u_long)(nreg) << 60))

/* VIF1 codes */
#define SCE_VIF1_SET_STCYCL(wl, cl, irq) \
    ((u_int)(cl) | ((u_int)(wl) << 8) | ((u_int)0x01 << 24) | ((u_int)(irq) << 31))
#define SCE_VIF1_SET_OFFSET(offset, irq) \
    ((u_int)(offset) | ((u_int)0x02 << 24) | ((u_int)(irq) << 31))
#define SCE_VIF1_SET_BASE(base, irq) \
    ((u_int)(base) | ((u_int)0x03 << 24) | ((u_int)(irq) << 31))
#define SCE_VIF1_SET_ITOP(itop, irq) \
    ((u_int)(itop) | ((u_int)0x04 << 24) | ((u_int)(irq) << 31))
#define SCE_VIF1_SET_STMOD(stmod, irq) \
    ((u_int)(stmod) | ((u_int)0x05 << 24) | ((u_int)(irq) << 31))
#define SCE_VIF1_SET_MSKPATH3(msk, irq) \
    ((u_int)(msk) | ((u_int)0x06 << 24) | ((u_int)(irq) << 31))
#define SCE_VIF1_SET_STMASK(irq) (((u_int)0x20 << 24) | ((u_int)(irq) << 31))   /* the mask is the next word */

#endif /* SCE_EESTRUCT_H */
