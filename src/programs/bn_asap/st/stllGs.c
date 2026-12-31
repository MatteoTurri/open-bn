/*
 * The values of the GS registers, built from lists of named fields.
 */

#include <assert.h>
#include <stdarg.h>
#include <stdlib.h>
#include "stll.h"

#define NUM_GS_REGISTERS 0x63
#define NO_REGISTER 0xFE
#define END_OF_LIST 0xFF

/* The numbers that the table gives to these two registers; the GS has them at 0x0D and 0x0C. */
#define STLL_GS_XYZ3 0x0C
#define STLL_GS_XYZF3 0x0B

int stllGs__Context = 0;

/* Number, number of fields, and for each field parameter, first bit and width (not used). Index 0 is not a register.
 * The first bits of T in ST, MSK in SCANMSK and L in TEX1 are wrong, but no packet sets them. */
/* clang-format off */
static u_char reglist[] = {
	NO_REGISTER, 0,
	PS2_GS_ALPHA_1, 5,
	    stllGsP_A, 0, 2, stllGsP_B, 2, 2, stllGsP_C, 4, 2, stllGsP_D, 6, 2, stllGsP_FIX, 32, 8,
	PS2_GS_ALPHA_2, 5,
	    stllGsP_A, 0, 2, stllGsP_B, 2, 2, stllGsP_C, 4, 2, stllGsP_D, 6, 2, stllGsP_FIX, 32, 8,
	PS2_GS_BITBLTBUF, 6,
	    stllGsP_SBP, 0, 14, stllGsP_SBW, 16, 6, stllGsP_SPSM, 24, 6, stllGsP_DBP, 32, 14,
	    stllGsP_DBW, 48, 6, stllGsP_DPSM, 56, 6,
	PS2_GS_CLAMP_1, 6,
	    stllGsP_WMS, 0, 2, stllGsP_WMT, 2, 2, stllGsP_MINU, 4, 10, stllGsP_MAXU, 14, 10,
	    stllGsP_MINV, 24, 10, stllGsP_MAXV, 34, 10,
	PS2_GS_CLAMP_2, 6,
	    stllGsP_WMS, 0, 2, stllGsP_WMT, 2, 2, stllGsP_MINU, 4, 10, stllGsP_MAXU, 14, 10,
	    stllGsP_MINV, 24, 10, stllGsP_MAXV, 34, 10,
	PS2_GS_COLCLAMP, 1,
	    stllGsP_CLAMP, 0, 1,
	PS2_GS_DIMX, 16,
	    stllGsP_DM00, 0, 3, stllGsP_DM01, 4, 3, stllGsP_DM02, 8, 3, stllGsP_DM03, 12, 3,
	    stllGsP_DM10, 16, 3, stllGsP_DM11, 20, 3, stllGsP_DM12, 24, 3, stllGsP_DM13, 28, 3,
	    stllGsP_DM20, 32, 3, stllGsP_DM21, 36, 3, stllGsP_DM22, 40, 3, stllGsP_DM23, 44, 3,
	    stllGsP_DM30, 48, 3, stllGsP_DM31, 52, 3, stllGsP_DM32, 56, 3, stllGsP_DM33, 60, 3,
	PS2_GS_DTHE, 1,
	    stllGsP_DTHE, 0, 1,
	PS2_GS_FBA_1, 1,
	    stllGsP_FBA, 0, 1,
	PS2_GS_FBA_2, 1,
	    stllGsP_FBA, 0, 1,
	PS2_GS_FINISH, 0,
	PS2_GS_FOG, 1,
	    stllGsP_F, 56, 8,
	PS2_GS_FOGCOL, 3,
	    stllGsP_FCR, 0, 8, stllGsP_FCG, 8, 8, stllGsP_FCB, 16, 8,
	PS2_GS_FRAME_1, 4,
	    stllGsP_FBP, 0, 9, stllGsP_FBW, 16, 6, stllGsP_PSM, 24, 6, stllGsP_FBMSK, 32, 32,
	PS2_GS_FRAME_2, 4,
	    stllGsP_FBP, 0, 9, stllGsP_FBW, 16, 6, stllGsP_PSM, 24, 6, stllGsP_FBMSK, 32, 32,
	PS2_GS_HWREG, 1,
	    stllGsP_HWREG, 0, 64,
	PS2_GS_LABEL, 2,
	    stllGsP_IDMSK, 32, 32, stllGsP_ID, 0, 32,
	PS2_GS_MIPTBP1_1, 6,
	    stllGsP_TBP1, 0, 14, stllGsP_TBW1, 14, 6, stllGsP_TBP2, 20, 14, stllGsP_TBW2, 34, 6,
	    stllGsP_TBP3, 40, 14, stllGsP_TBW3, 54, 6,
	PS2_GS_MIPTBP1_2, 6,
	    stllGsP_TBP1, 0, 14, stllGsP_TBW1, 14, 6, stllGsP_TBP2, 20, 14, stllGsP_TBW2, 34, 6,
	    stllGsP_TBP3, 40, 14, stllGsP_TBW3, 54, 6,
	PS2_GS_MIPTBP2_1, 6,
	    stllGsP_TBP4, 0, 14, stllGsP_TBW4, 14, 6, stllGsP_TBP5, 20, 14, stllGsP_TBW5, 34, 6,
	    stllGsP_TBP6, 40, 14, stllGsP_TBW6, 54, 6,
	PS2_GS_MIPTBP2_2, 6,
	    stllGsP_TBP4, 0, 14, stllGsP_TBW4, 14, 6, stllGsP_TBP5, 20, 14, stllGsP_TBW5, 34, 6,
	    stllGsP_TBP6, 40, 14, stllGsP_TBW6, 54, 6,
	PS2_GS_PABE, 1,
	    stllGsP_PABE, 0, 1,
	PS2_GS_PRIM, 9,
	    stllGsP_PRIM, 0, 3, stllGsP_IIP, 3, 1, stllGsP_TME, 4, 1, stllGsP_FGE, 5, 1, stllGsP_ABE, 6, 1,
	    stllGsP_AA1, 7, 1, stllGsP_FST, 8, 1, stllGsP_CTXT, 9, 1, stllGsP_FIX, 10, 1,
	PS2_GS_PRMODE, 8,
	    stllGsP_IIP, 3, 1, stllGsP_TME, 4, 1, stllGsP_FGE, 5, 1, stllGsP_ABE, 6, 1, stllGsP_AA1, 7, 1,
	    stllGsP_FST, 8, 1, stllGsP_CTXT, 9, 1, stllGsP_FIX, 10, 1,
	PS2_GS_PRMODECONT, 1,
	    stllGsP_AC, 0, 1,
	PS2_GS_RGBAQ, 5,
	    stllGsP_R, 0, 8, stllGsP_G, 8, 8, stllGsP_B, 16, 8, stllGsP_A, 24, 8, stllGsP_Q, 32, 32,
	PS2_GS_SCANMSK, 1,
	    stllGsP_MSK, 1, 2,
	PS2_GS_SCISSOR_1, 4,
	    stllGsP_SCAX0, 0, 11, stllGsP_SCAX1, 16, 11, stllGsP_SCAY0, 32, 11, stllGsP_SCAY1, 48, 11,
	PS2_GS_SCISSOR_2, 4,
	    stllGsP_SCAX0, 0, 11, stllGsP_SCAX1, 16, 11, stllGsP_SCAY0, 32, 11, stllGsP_SCAY1, 48, 11,
	PS2_GS_SIGNAL, 2,
	    stllGsP_ID, 0, 32, stllGsP_IDMSK, 32, 32,
	PS2_GS_ST, 2,
	    stllGsP_S, 0, 32, stllGsP_T, 0, 32,
	PS2_GS_TEST_1, 8,
	    stllGsP_ATE, 0, 1, stllGsP_ATST, 1, 3, stllGsP_AREF, 4, 8, stllGsP_AFAIL, 12, 2,
	    stllGsP_DATE, 14, 1, stllGsP_DATM, 15, 1, stllGsP_ZTE, 16, 1, stllGsP_ZTST, 17, 2,
	PS2_GS_TEST_2, 8,
	    stllGsP_ATE, 0, 1, stllGsP_ATST, 1, 3, stllGsP_AREF, 4, 8, stllGsP_AFAIL, 12, 2,
	    stllGsP_DATE, 14, 1, stllGsP_DATM, 15, 1, stllGsP_ZTE, 16, 1, stllGsP_ZTST, 17, 2,
	PS2_GS_TEX0_1, 12,
	    stllGsP_TBP0, 0, 14, stllGsP_TBW, 14, 6, stllGsP_PSM, 20, 6, stllGsP_TW, 26, 4, stllGsP_TH, 30, 4,
	    stllGsP_TCC, 34, 1, stllGsP_TFX, 35, 2, stllGsP_CBP, 37, 14, stllGsP_CPSM, 51, 4,
	    stllGsP_CSM, 55, 1, stllGsP_CSA, 56, 5, stllGsP_CLD, 61, 3,
	PS2_GS_TEX0_2, 12,
	    stllGsP_TBP0, 0, 14, stllGsP_TBW, 14, 6, stllGsP_PSM, 20, 6, stllGsP_TW, 26, 4, stllGsP_TH, 30, 4,
	    stllGsP_TCC, 34, 1, stllGsP_TFX, 35, 2, stllGsP_CBP, 37, 14, stllGsP_CPSM, 51, 4,
	    stllGsP_CSM, 55, 1, stllGsP_CSA, 56, 5, stllGsP_CLD, 61, 3,
	PS2_GS_TEX1_1, 7,
	    stllGsP_LCM, 0, 1, stllGsP_MXL, 2, 3, stllGsP_MMAG, 5, 1, stllGsP_MMIN, 6, 3, stllGsP_MTBA, 9, 1,
	    stllGsP_L, 15, 1, stllGsP_K, 32, 8,
	PS2_GS_TEX1_2, 7,
	    stllGsP_LCM, 0, 1, stllGsP_MXL, 2, 3, stllGsP_MMAG, 5, 1, stllGsP_MMIN, 6, 3, stllGsP_MTBA, 9, 1,
	    stllGsP_L, 15, 1, stllGsP_K, 32, 8,
	PS2_GS_TEX2_1, 6,
	    stllGsP_PSM, 20, 6, stllGsP_CBP, 37, 14, stllGsP_CPSM, 51, 4, stllGsP_CSM, 55, 1,
	    stllGsP_CSA, 56, 5, stllGsP_CLD, 61, 3,
	PS2_GS_TEX2_2, 6,
	    stllGsP_PSM, 20, 6, stllGsP_CBP, 37, 14, stllGsP_CPSM, 51, 4, stllGsP_CSM, 55, 1,
	    stllGsP_CSA, 56, 5, stllGsP_CLD, 61, 3,
	PS2_GS_TEXA, 3,
	    stllGsP_TA0, 0, 8, stllGsP_TA1, 32, 8, stllGsP_AEM, 15, 1,
	PS2_GS_TEXCLUT, 3,
	    stllGsP_CBW, 0, 6, stllGsP_COU, 6, 6, stllGsP_COV, 12, 10,
	PS2_GS_TEXFLUSH, 0,
	PS2_GS_TRXDIR, 1,
	    stllGsP_XDIR, 0, 2,
	PS2_GS_TRXPOS, 5,
	    stllGsP_SSAX, 0, 11, stllGsP_SSAY, 16, 11, stllGsP_DSAX, 32, 11, stllGsP_DSAY, 48, 11,
	    stllGsP_DIR, 59, 2,
	PS2_GS_TRXREG, 2,
	    stllGsP_RRW, 0, 12, stllGsP_RRH, 32, 12,
	PS2_GS_UV, 2,
	    stllGsP_U, 0, 16, stllGsP_V, 16, 16,
	PS2_GS_XYOFFSET_1, 2,
	    stllGsP_OFX, 0, 16, stllGsP_OFY, 32, 16,
	PS2_GS_XYOFFSET_2, 2,
	    stllGsP_OFX, 0, 16, stllGsP_OFY, 32, 16,
	PS2_GS_XYZ2, 3,
	    stllGsP_X, 0, 16, stllGsP_Y, 16, 16, stllGsP_Z, 32, 32,
	STLL_GS_XYZ3, 3,
	    stllGsP_X, 0, 16, stllGsP_Y, 16, 16, stllGsP_Z, 32, 32,
	PS2_GS_XYZF2, 4,
	    stllGsP_X, 0, 16, stllGsP_Y, 16, 16, stllGsP_Z, 32, 24, stllGsP_F, 56, 8,
	STLL_GS_XYZF3, 4,
	    stllGsP_X, 0, 16, stllGsP_Y, 16, 16, stllGsP_Z, 32, 24, stllGsP_F, 56, 8,
	PS2_GS_ZBUF_1, 3,
	    stllGsP_ZBP, 0, 9, stllGsP_PSM, 24, 4, stllGsP_ZMSK, 32, 1,
	PS2_GS_ZBUF_2, 3,
	    stllGsP_ZBP, 0, 9, stllGsP_PSM, 24, 4, stllGsP_ZMSK, 32, 1,
	END_OF_LIST,
};
/* clang-format on */

/* Index in reglist of the entry of each register. */
static u_short *indexTable = NULL;

static u_char *FindRegister(int reg);
static void GenerateRegisterIndexTable(u_short **table, u_char *reglist, int num_entries);
static unsigned long long MakeRegisterValue(u_char *entry, int param, va_list ap);

void stllGs__RegisterAddrAndParameters(void *ad, int reg, ...)
{
	va_list ap;
	int param;
	unsigned long long *p = ad;

	va_start(ap, reg);
	param = va_arg(ap, int);
	p[0] = MakeRegisterValue(FindRegister(reg), param, ap);
	p[1] = (u_int)reg;
	va_end(ap);
}

static u_char *FindRegister(int reg)
{
	STLL_SELECT_CONTEXT(reg);

	if (indexTable == NULL)
		GenerateRegisterIndexTable(&indexTable, reglist, NUM_GS_REGISTERS);

	return indexTable[reg] ? &reglist[indexTable[reg]] : NULL;
}

static void GenerateRegisterIndexTable(u_short **table, u_char *reglist, int num_entries)
{
	u_short *lookup;
	u_short i;

	*table = lookup = calloc(num_entries, sizeof(u_short));
#line 1429 /* the line number is part of the binary */
	assert(lookup);

	for (i = 2; reglist[i] != END_OF_LIST; i += 2 + reglist[i + 1] * 3) {
		/* clang-format off */
#line 1433 /* the line number is part of the binary */
		assert(reglist [i] < num_entries);
		/* clang-format on */
		lookup[reglist[i]] = i;
	}
}

static unsigned long long MakeRegisterValue(u_char *entry, int param, va_list ap)
{
	unsigned long long registerValue = 0;
	int i = -1;

	while (param != stllGsEnd) {
		u_int value;
		unsigned long long bits;

		if (i == -1 || entry[i] != param) {
			for (i = 0; i < entry[1] * 3; i += 3) {
				if (entry[i + 2] == param)
					break;
			}
			if (i == entry[1] * 3)
				return 0;
		}
		value = va_arg(ap, u_int);
		bits = value;
		param = va_arg(ap, int);
		registerValue |= bits << entry[i + 3];
		i += 3;
	}

	return registerValue;
}
