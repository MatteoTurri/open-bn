/*
 * fwPk*, fwHig*: the DMA chain of GS packets of the fw framework (fw_pk.c).
 */

#ifndef FW_PK_H
#define FW_PK_H

#ifdef __cplusplus
extern "C" {
#endif

int fwPkInitChainBuf(void *base, int size, int mode);
int fwPkFlipChainBuf(void);
void fwPkReleaseChainBuf(void);
int fwPkKickChainBuf(void *handle, int drawBuf);
int fwPkWaitDma(void);
int fwPkAddDmaChain_withRef(void *data, int nqw);
int fwPkAddDmaChain_withRef_setVif(void *data, unsigned int nqw, int vif1, unsigned int vif2);
int fwPkAddDmaChain_withCall(void *addr);
int fwPkAddDmaChain_withCont(void *data, int nqw);
int fwPkAddDmaChain_withCont_setVif(void *data, int nqw, unsigned int vif1, unsigned int vif2);
int fwPkSetBufMode(int mode);
int fwPkCheckBufMode(void);
int fwPkCheckReady(void);
int fwHigIsAfterKick(void);

#ifdef __cplusplus
}
#endif

#endif
