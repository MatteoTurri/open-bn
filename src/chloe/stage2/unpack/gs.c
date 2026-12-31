/*
 * Transfers of images to and from the memory of the GS, by the CPU and DMA
 * channels 1 and 2. No interrupts: every wait is a loop on a register.
 */

#include <eeregs.h>
#include <eestruct.h>
#include <kseg.h>
#include "gs.h"

/* Resets VIF1, its registers, VU1 and the GIF. */
void gs_reset_path(void)
{
	static const u_int vif_init[8] __attribute__((aligned(16))) = {
		SCE_VIF1_SET_STCYCL(4, 4, 0),
		SCE_VIF1_SET_STMASK(0),
		0,      /* the mask */
		SCE_VIF1_SET_STMOD(0, 0),
		SCE_VIF1_SET_MSKPATH3(0, 0),
		SCE_VIF1_SET_BASE(0, 0),
		SCE_VIF1_SET_OFFSET(0, 0),
		SCE_VIF1_SET_ITOP(0, 0),
	};

	KSEG1_REG(VIF1_FBRST) = VIF1_FBRST_RST_M;
	KSEG1_REG(VIF1_ERR) = VIF1_ERR_ME0_M;
	__asm__ volatile("sync");
	/* Make the coprocessors usable, then reset VU1 through FBRST ($vi28) */
	__asm__ volatile("mfc0	$8, $12\n"
	                 "	li	$9, %0\n"
	                 "	or	$8, $8, $9\n"
	                 "	mtc0	$8, $12\n"
	                 "	sync.p\n"
	                 "	cfc2	$8, $vi28\n"
	                 "	ori	$8, $8, %1\n"
	                 "	ctc2	$8, $vi28\n"
	                 "	sync.p"
	    :
	    : "i"(STATUS_CU_M), "i"(FBRST_RS1_M)
	    : "$8", "$9");
	KSEG1_REG(VIF1_FIFO) = *(u_long128 *)&vif_init[0];
	KSEG1_REG(VIF1_FIFO) = *(u_long128 *)&vif_init[4];
	KSEG1_REG(GIF_CTRL) = GIF_CTRL_RST_M;
}

/* Waits until DMA, VIF1, VU1 and the GIF are idle. Nothing calls it. */
int gs_sync_path(void)
{
	u_int vpu_stat;

	while (KSEG1_REG(D1_CHCR) & D_CHCR_STR_M)
		;
	while (KSEG1_REG(D2_CHCR) & D_CHCR_STR_M)
		;
	while (KSEG1_REG(VIF1_STAT) & (VIF1_STAT_FQC_M | VIF1_STAT_VPS_M))
		;
	do {
		__asm__ volatile("cfc2	%0, $vi29" : "=r"(vpu_stat));  /* VPU_STAT */
	} while (vpu_stat & VPU_STAT_VBS1_M);
	while (KSEG1_REG(GIF_STAT) & GIF_STAT_APATH_M)
		;
	return 0;
}

/* Uploads an image of rrw by rrh pixels to the GS and waits for the end of the DMA. */
int gs_load_image(int dbp, int dbw, int dpsm, int dsax, int dsay, int rrw, int rrh, void *src)
{
	static u_long packet[12] __attribute__((aligned(64))) = {
		SCE_GIF_SET_TAG(4, 0, 0, 0, SCE_GIF_PACKED, 1),
		SCE_GIF_PACKED_AD,
		0,
		SCE_GS_BITBLTBUF,
		0,
		SCE_GS_TRXPOS,
		0,
		SCE_GS_TRXREG,
		SCE_GS_SET_TRXDIR(0),
		SCE_GS_TRXDIR,
		SCE_GIF_SET_TAG(0, 1, 0, 0, SCE_GIF_IMAGE, 0),
		0,
	};
	int qwc = 0;
	int i;

	while (KSEG1_REG(D2_CHCR) & D_CHCR_STR_M)
		;
	switch (dpsm) {
	case SCE_GS_PSMCT32:
	case SCE_GS_PSMZ32:
		qwc = (rrw * rrh * 4) >> 4;
		break;
	case SCE_GS_PSMCT24:
	case SCE_GS_PSMZ24:
		qwc = (rrw * rrh * 3) >> 4;
		break;
	case SCE_GS_PSMCT16:
	case SCE_GS_PSMCT16S:
	case SCE_GS_PSMZ16:
	case SCE_GS_PSMZ16S:
		qwc = (rrw * rrh * 2) >> 4;
		break;
	case SCE_GS_PSMT8:
	case SCE_GS_PSMT8H:
		qwc = (rrw * rrh) >> 4;
		break;
	case SCE_GS_PSMT4:
	case SCE_GS_PSMT4HL:
	case SCE_GS_PSMT4HH:
		qwc = (rrw * rrh / 2) >> 4;
		break;
	}
	packet[2] = SCE_GS_SET_BITBLTBUF(0, 0, 0, dbp, dbw, dpsm);
	packet[4] = SCE_GS_SET_TRXPOS(0, 0, dsax, dsay, 0);
	packet[6] = SCE_GS_SET_TRXREG(rrw, rrh);
	packet[10] = SCE_GIF_SET_TAG(qwc, 1, 0, 0, SCE_GIF_IMAGE, 0);
	__asm__ volatile("sync");
	for (i = 0; i < 12; i += 2) {
		KSEG1_REG(GIF_FIFO) = *(u_long128 *)&packet[i];
	}
	KSEG1_REG(D2_QWC) = qwc;
	KSEG1_REG(D2_MADR) = PHYS_ADDR(src);
	KSEG1_REG(D2_CHCR) = D_CHCR_STR_M | D_CHCR_DIR_M;
	while (KSEG1_REG(D2_CHCR) & D_CHCR_STR_M)
		;
	return 0;
}

/* Downloads an image from the GS: by DMA up to a multiple of eight quadwords, the rest by the CPU. */
int gs_store_image(int sbp, int sbw, int spsm, int ssax, int ssay, int rrw, int rrh, u_long128 *dst)
{
	static u_long packet[12] __attribute__((aligned(64))) = {
		SCE_GIF_SET_TAG(5, 1, 0, 0, SCE_GIF_PACKED, 1),
		SCE_GIF_PACKED_AD,
		0,
		SCE_GS_BITBLTBUF,
		0,
		SCE_GS_TRXPOS,
		0,
		SCE_GS_TRXREG,
		0,
		SCE_GS_FINISH,
		SCE_GS_SET_TRXDIR(1),
		SCE_GS_TRXDIR,
	};
	static const u_int path3_on[4] __attribute__((aligned(16))) = { SCE_VIF1_SET_MSKPATH3(0, 0), 0, 0, 0 };
	int size = 0;
	int qwc, rest;
	int i;

	KSEG1_REG(GS_IMR) = GS_IMR_ALL;
	KSEG1_REG(GS_CSR) = GS_CSR_FINISH_M;
	packet[2] = SCE_GS_SET_BITBLTBUF(sbp, sbw, spsm, 0, 0, 0);
	packet[4] = SCE_GS_SET_TRXPOS(ssax, ssay, 0, 0, 0);
	packet[6] = SCE_GS_SET_TRXREG(rrw, rrh);
	__asm__ volatile("sync");
	for (i = 0; i < 12; i += 2) {
		KSEG1_REG(GIF_FIFO) = *(u_long128 *)&packet[i];
	}
	while (KSEG1_REG(GIF_STAT) & GIF_STAT_FQC_M)
		;
	while (!(KSEG1_REG(GS_CSR) & GS_CSR_FINISH_M))
		;
	KSEG1_REG(VIF1_STAT) = VIF1_STAT_FDR_M;
	KSEG1_REG(GS_BUSDIR) = GS_BUSDIR_OUT;
	switch (spsm) {
	case SCE_GS_PSMCT32:
	case SCE_GS_PSMZ32:
		size = rrw * rrh * 4;
		break;
	case SCE_GS_PSMCT24:
	case SCE_GS_PSMZ24:
		size = rrw * rrh * 3;
		break;
	case SCE_GS_PSMCT16:
	case SCE_GS_PSMCT16S:
	case SCE_GS_PSMZ16:
	case SCE_GS_PSMZ16S:
		size = rrw * rrh * 2;
		break;
	case SCE_GS_PSMT8:
	case SCE_GS_PSMT8H:
		size = rrw * rrh;
		break;
	case SCE_GS_PSMT4:
	case SCE_GS_PSMT4HL:
	case SCE_GS_PSMT4HH:
		size = rrw * rrh / 2;
		break;
	}
	qwc = (size >> 4) & ~7;
	rest = (size >> 4) & 7;
	if (qwc != 0) {
		KSEG1_REG(D1_QWC) = qwc;
		KSEG1_REG(D1_MADR) = PHYS_ADDR(dst);
		KSEG1_REG(D1_CHCR) = D_CHCR_STR_M;
		while (KSEG1_REG(D1_CHCR) & D_CHCR_STR_M)
			;
	}
	for (i = 0; i < rest; i++) {
		dst[qwc + i] = KSEG1_REG(VIF1_FIFO);
	}
	KSEG1_REG(VIF1_STAT) = 0;
	KSEG1_REG(GS_BUSDIR) = GS_BUSDIR_IN;
	KSEG1_REG(GS_IMR) = GS_IMR_ALL;
	KSEG1_REG(GS_CSR) = GS_CSR_FINISH_M;
	KSEG1_REG(VIF1_FIFO) = *(u_long128 *)path3_on;
	while (KSEG1_REG(VIF1_STAT) & VIF1_STAT_FQC_M)
		;
	while (KSEG1_REG(GIF_STAT) & GIF_STAT_M3P_M)
		;
	return 0;
}
