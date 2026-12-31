/*
 * stllDma, the packets of ST in the DMA chain of the frame.
 */

#include "programs/bn_asap/fw/fw_pk.h"
#include "stll.h"

void stllDma__AddCall(void *packet)
{
	fwPkAddDmaChain_withCall(packet);
}

void stllDma__AddRefGifData(void *packet, int qwc)
{
	fwPkAddDmaChain_withRef(packet, qwc);
}
