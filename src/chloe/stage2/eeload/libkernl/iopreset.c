/*
 * libkernl: resetting the IOP. The reset command carries the argument string for
 * the IOP boot loader (a module list, or "rom0:UDNL <image>").
 */

#include <eekernel.h>
#include <sifcmd.h>
#include <sifdev.h>
#include <cp0.h>

static sceSifCmdResetData reset_pkt __attribute__((aligned(CACHE_LINE_SIZE)));

/*
 * Sends the argument without its terminator. The caller must keep it within reset_pkt.arg. Returns 1, or 0 if the
 * command could not be sent.
 */
int sceSifResetIop(const char *arg, int mode)
{
	sceSifDmaData dmat;
	u_int iopbuf;
	int i;

	sceSifStopDma();
	iopbuf = sceSifGetReg(SIF_SYSREG_SUBADDR);
	reset_pkt.flag = mode;
	for (i = 0; arg[i]; i++) {
		reset_pkt.arg[i] = arg[i];
	}
	reset_pkt.chdr.daddr = 0;
	reset_pkt.size = i;
	reset_pkt.chdr.fcode = SIF_CMDC_RESET_CMD;
	reset_pkt.chdr.dsize = 0;
	reset_pkt.chdr.psize = sizeof(reset_pkt);

	dmat.data = (u_int)&reset_pkt;
	dmat.addr = iopbuf;
	dmat.size = sizeof(reset_pkt);
	dmat.mode = SIF_DMA_ERT | SIF_DMA_INT_O;
	sceSifWriteBackDCache(&reset_pkt, sizeof(reset_pkt));
	if (sceSifSetDma(&dmat, 1)) {
		/* A bit written as 1 clears the flag. */
		sceSifSetReg(SIF_SMFLG, SIF_STAT_SIFINIT);
		sceSifSetReg(SIF_SMFLG, SIF_STAT_CMDINIT);
		sceSifSetReg(SIF_SYSREG_RPCINIT, 0);
		sceSifSetReg(SIF_SYSREG_SUBADDR, 0);
		return 1;
	}
	return 0;
}

int sceSifIsAliveIop(void)
{
	if (sceSifGetReg(SIF_SMFLG) & SIF_STAT_SIFINIT) {
		return 1;
	}
	return 0;
}
