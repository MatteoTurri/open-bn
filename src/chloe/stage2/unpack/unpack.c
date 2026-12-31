/* unpack: puts romboot together with VIF1, VU1 and the GS, and calls it. */

#include <eeregs.h>
#include <eestruct.h>
#include <cpureset.h>
#include <kseg.h>
#include <sbios.h>
#include "gs.h"
#include "packets.h"

/* physical addresses */
#define ROMBOOT_ADDR    0x01002000      /* where the packets are: romboot takes their place */
#define ROMBOOT_ENTRY   0x01002040      /* start_with_args */

#define GS_WORK_BP      0x3800          /* the block of the GS memory the halves go through */

/* romboot takes only the first five arguments: stage 1 has no value for the others. */
typedef void (*romboot_t)(sbios_t *sbios, u_int memsize, u_int program_size, int argc, char **argv, int unused5,
    int unused6, int unused7);

/* Sends a packet to VIF1 and waits for the end of the DMA. */
static inline void vif1_send(void *start, void *end)
{
	KSEG1_REG(D1_MADR) = PHYS_ADDR(start);
	KSEG1_REG(D1_QWC) = ((u_int)end - (u_int)start + 15) / 16;
	KSEG1_REG(D1_CHCR) = D_CHCR_STR_M | D_CHCR_DIR_M;
	__asm__ volatile("sync");
	while (KSEG1_REG(D1_CHCR) & D_CHCR_STR_M)
		;
}

/* Copies the data memory of VU1 to the physical address dst. */
static inline void vu1_read(u_int dst)
{
	u_long128 *s = (u_long128 *)KSEG1(VU1_MEM);
	u_long128 *d = (u_long128 *)KSEG1(dst);
	int i;

	for (i = 0; i < VU1_MEM_SIZE; i += 4 * sizeof(*s)) {
		*d++ = *s++;
		*d++ = *s++;
		*d++ = *s++;
		*d++ = *s++;
	}
}

/*
 * Puts romboot together and calls it with the arguments received. VIF1 unpacks each of its two halves into the data
 * memory of VU1; then the half is written to the GS as 32-bit pixels and read back as 8-bit ones, which puts its
 * bytes in order.
 */
void unscramble_romboot(sbios_t *sbios, u_int memsize, u_int program_size, int argc, char **argv, int unused5,
    int unused6, int unused7)
{
	/* No interrupts from INTC or from the two DMA channels used, no memory FIFO and no stall control */
	KSEG1_REG(INTC_MASK) = KSEG1_REG(INTC_MASK);
	KSEG1_REG(D_CTRL) &= ~(D_CTRL_MFD_M | D_CTRL_STS_M | D_CTRL_STD_M);
	KSEG1_REG(D_STAT) &= D_STAT_CIM1_M | D_STAT_CIM2_M;
	RUN_UNCACHED();
	KSEG0_UNCACHED();
	DCACHE_WBINV_ALL();
	gs_reset_path();
	vif1_send(packet0, packet0_end);
	vu1_read(ROMBOOT_ADDR);
	vif1_send(packet1, packet1_end);
	vu1_read(ROMBOOT_ADDR + VU1_MEM_SIZE);
	gs_load_image(GS_WORK_BP, 1, SCE_GS_PSMCT32, 0, 0, 64, 64, (void *)KSEG1(ROMBOOT_ADDR));
	gs_store_image(GS_WORK_BP, 2, SCE_GS_PSMT8, 0, 0, 128, 128, (u_long128 *)KSEG1(ROMBOOT_ADDR));
	gs_load_image(GS_WORK_BP, 1, SCE_GS_PSMCT32, 0, 0, 64, 64, (void *)KSEG1(ROMBOOT_ADDR + VU1_MEM_SIZE));
	gs_store_image(GS_WORK_BP, 2, SCE_GS_PSMT8, 0, 0, 128, 128, (u_long128 *)KSEG1(ROMBOOT_ADDR + VU1_MEM_SIZE));
	((romboot_t)KSEG0(ROMBOOT_ENTRY))(sbios, memsize, program_size, argc, argv, unused5, unused6, unused7);
}
