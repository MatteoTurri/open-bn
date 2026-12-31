/* EE hardware registers. */

#ifndef SCE_EEREGS_H
#define SCE_EEREGS_H

#include <eetypes.h>
#include <cp0.h>

/* timer 3 */
#define T3_COUNT    ((volatile u_int *)0x10001800)
#define T3_MODE     ((volatile u_int *)0x10001810)
#define T3_COMP     ((volatile u_int *)0x10001820)

/* Tn_MODE */
#define T_MODE_CLKS_M       (0x03 << 0)     /* clock */
#define T_MODE_CUE_M        (0x01 << 7)     /* count up enable */
#define T_MODE_CMPE_M       (0x01 << 8)     /* compare interrupt enable */
#define T_MODE_EQUF_M       (0x01 << 10)    /* equal flag; written 1 clears */

/* GIF */
#define GIF_CTRL    ((volatile u_int *)0x10003000)
#define GIF_STAT    ((volatile u_int *)0x10003020)
#define GIF_FIFO    ((volatile u_long128 *)0x10006000)

#define GIF_CTRL_RST_M      (0x01 << 0)
#define GIF_STAT_M3P_M      (0x01 << 1)     /* path 3 is masked by VIF1 */
#define GIF_STAT_APATH_M    (0x03 << 10)    /* the path in use */
#define GIF_STAT_FQC_M      (0x1f << 24)    /* quadwords in the FIFO */

/* VIF1 */
#define VIF1_STAT   ((volatile u_int *)0x10003c00)
#define VIF1_FBRST  ((volatile u_int *)0x10003c10)
#define VIF1_ERR    ((volatile u_int *)0x10003c20)
#define VIF1_FIFO   ((volatile u_long128 *)0x10005000)

#define VIF1_STAT_VPS_M     (0x03 << 0)     /* VIF1 is busy */
#define VIF1_STAT_FDR_M     (0x01 << 23)    /* the FIFO goes from the GS to memory */
#define VIF1_STAT_FQC_M     (0x1f << 24)    /* quadwords in the FIFO */
#define VIF1_FBRST_RST_M    (0x01 << 0)
#define VIF1_ERR_ME0_M      (0x01 << 1)     /* DMAtag error masked */

/* VU1 */
#define VU1_MEM         0x1100c000          /* the data memory */
#define VU1_MEM_SIZE    0x4000

/* the VU0 control registers that rule VU1 */
#define VPU_STAT_VBS1_M     (0x01 << 8)     /* VPU_STAT: VU1 is running */
#define FBRST_RS1_M         (0x01 << 9)     /* FBRST: resets VU1 */

/* DMA channels 1 (VIF1), 2 (GIF) and 5 (SIF0, from the IOP) */
#define D1_CHCR     ((volatile u_int *)0x10009000)
#define D1_MADR     ((volatile u_int *)0x10009010)
#define D1_QWC      ((volatile u_int *)0x10009020)
#define D2_CHCR     ((volatile u_int *)0x1000a000)
#define D2_MADR     ((volatile u_int *)0x1000a010)
#define D2_QWC      ((volatile u_int *)0x1000a020)
#define D5_CHCR     ((volatile u_int *)0x1000c000)

#define D_CHCR_DIR_M        (0x01 << 0)     /* 1: from memory to the device */
#define D_CHCR_STR_M        (0x01 << 8)     /* start, busy */

/* DMA controller */
#define D_CTRL      ((volatile u_int *)0x1000e000)
#define D_STAT      ((volatile u_int *)0x1000e010)

#define D_CTRL_MFD_M        (0x03 << 2)     /* memory FIFO drain channel */
#define D_CTRL_STS_M        (0x03 << 4)     /* stall control source */
#define D_CTRL_STD_M        (0x03 << 6)     /* stall control drain */
#define D_STAT_CIS5_M       (0x01 << 5)     /* end of a transfer of channel 5; written 1 clears */
#define D_STAT_CIM1_M       (0x01 << 17)    /* interrupts of a channel enabled; written 1 inverts */
#define D_STAT_CIM2_M       (0x01 << 18)

/* interrupt controller: a bit for each INTC_* cause of eekernel.h */
#define INTC_STAT   ((volatile u_int *)0x1000f000)  /* pending; written 1 clears */
#define INTC_MASK   ((volatile u_int *)0x1000f010)  /* enabled; written 1 inverts */

/* GS privileged registers */
#define GS_CSR      ((volatile u_long *)0x12001000)
#define GS_IMR      ((volatile u_long *)0x12001010)
#define GS_BUSDIR   ((volatile u_long *)0x12001040)

#define GS_CSR_FINISH_M     (0x01UL << 1)   /* the drawing before a FINISH has ended; written 1 clears */
#define GS_IMR_ALL          (~0UL)          /* every interrupt masked */
#define GS_BUSDIR_IN        0UL             /* from memory to the GS */
#define GS_BUSDIR_OUT       1UL

#endif /* SCE_EEREGS_H */
