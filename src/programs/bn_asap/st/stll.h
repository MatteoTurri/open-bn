/*
 * The low-level layer of ST: GIF packets built from lists of GS register fields, their DMA, VIF codes.
 */

#ifndef STLL_H
#define STLL_H

#include <sys/types.h>
#include <linux/ps2/gs.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Set in the number of a register that has one copy per GS context: the current one is used. */
#define STLL_CONTEXT 0x80

/* Gives the number of the register for the current context. */
#define STLL_SELECT_CONTEXT(reg) \
	{ \
		if ((reg) & STLL_CONTEXT) \
			reg = ((reg) & ~STLL_CONTEXT) + stllGs__Context; \
	}

/* The GS registers of stllGs__RegisterAddrAndParameters that exist once per context. */
enum {
	stllGsTEX0 = STLL_CONTEXT | PS2_GS_TEX0_1,
	stllGsCLAMP = STLL_CONTEXT | PS2_GS_CLAMP_1,
	stllGsTEX1 = STLL_CONTEXT | PS2_GS_TEX1_1,
	stllGsXYOFFSET = STLL_CONTEXT | PS2_GS_XYOFFSET_1,
	stllGsSCISSOR = STLL_CONTEXT | PS2_GS_SCISSOR_1,
	stllGsALPHA = STLL_CONTEXT | PS2_GS_ALPHA_1,
	stllGsTEST = STLL_CONTEXT | PS2_GS_TEST_1,
	stllGsFRAME = STLL_CONTEXT | PS2_GS_FRAME_1,
	stllGsZBUF = STLL_CONTEXT | PS2_GS_ZBUF_1
};

/* The fields of the GS registers; the same field name in several registers is one parameter. */
enum {
	stllGsEnd = 0, /* ends the list of parameters */

	stllGsP_FBP = 46,
	stllGsP_FBW = 47,
	stllGsP_PSM = 48,
	stllGsP_ID = 87,
	stllGsP_DIR = 95,

	stllGsP_A = 99,
	stllGsP_B = 100,
	stllGsP_C = 101,
	stllGsP_D = 102,
	stllGsP_FIX = 103,

	stllGsP_SBP = 104,
	stllGsP_SBW = 105,
	stllGsP_SPSM = 106,
	stllGsP_DBP = 107,
	stllGsP_DBW = 108,
	stllGsP_DPSM = 109,

	stllGsP_WMS = 110,
	stllGsP_WMT = 111,
	stllGsP_MINU = 112,
	stllGsP_MAXU = 113,
	stllGsP_MINV = 114,
	stllGsP_MAXV = 115,

	stllGsP_CLAMP = 116,

	stllGsP_DM00 = 117,
	stllGsP_DM01 = 118,
	stllGsP_DM02 = 119,
	stllGsP_DM03 = 120,
	stllGsP_DM10 = 121,
	stllGsP_DM11 = 122,
	stllGsP_DM12 = 123,
	stllGsP_DM13 = 124,
	stllGsP_DM20 = 125,
	stllGsP_DM21 = 126,
	stllGsP_DM22 = 127,
	stllGsP_DM23 = 128,
	stllGsP_DM30 = 129,
	stllGsP_DM31 = 130,
	stllGsP_DM32 = 131,
	stllGsP_DM33 = 132,
	stllGsP_DTHE = 133,

	stllGsP_FBA = 134,
	stllGsP_F = 135,
	stllGsP_FCB = 136,
	stllGsP_FCG = 137,
	stllGsP_FCR = 138,
	stllGsP_FBMSK = 139,
	stllGsP_HWREG = 140,
	stllGsP_IDMSK = 141,

	stllGsP_TBP1 = 142,
	stllGsP_TBW1 = 143,
	stllGsP_TBP2 = 144,
	stllGsP_TBW2 = 145,
	stllGsP_TBP3 = 146,
	stllGsP_TBW3 = 147,
	stllGsP_TBP4 = 148,
	stllGsP_TBW4 = 149,
	stllGsP_TBP5 = 150,
	stllGsP_TBW5 = 151,
	stllGsP_TBP6 = 152,
	stllGsP_TBW6 = 153,

	stllGsP_PABE = 154,

	stllGsP_PRIM = 155,
	stllGsP_IIP = 156,
	stllGsP_TME = 157,
	stllGsP_FGE = 158,
	stllGsP_ABE = 159,
	stllGsP_AA1 = 160,
	stllGsP_FST = 161,
	stllGsP_CTXT = 162,
	stllGsP_AC = 163,

	stllGsP_R = 164,
	stllGsP_G = 165,
	stllGsP_Q = 166,

	stllGsP_MSK = 167,
	stllGsP_SCAX0 = 168,
	stllGsP_SCAX1 = 169,
	stllGsP_SCAY0 = 170,
	stllGsP_SCAY1 = 171,

	stllGsP_S = 172,
	stllGsP_T = 173,

	stllGsP_ATE = 174,
	stllGsP_ATST = 175,
	stllGsP_AREF = 176,
	stllGsP_AFAIL = 177,
	stllGsP_DATE = 178,
	stllGsP_DATM = 179,
	stllGsP_ZTE = 180,
	stllGsP_ZTST = 181,

	stllGsP_TBP0 = 182,
	stllGsP_TBW = 183,
	stllGsP_TW = 184,
	stllGsP_TH = 185,
	stllGsP_TCC = 186,
	stllGsP_TFX = 187,
	stllGsP_CBP = 188,
	stllGsP_CPSM = 189,
	stllGsP_CSM = 190,
	stllGsP_CSA = 191,
	stllGsP_CLD = 192,

	stllGsP_LCM = 193,
	stllGsP_MXL = 194,
	stllGsP_MMAG = 195,
	stllGsP_MMIN = 196,
	stllGsP_MTBA = 197,
	stllGsP_L = 198,
	stllGsP_K = 199,

	stllGsP_TA0 = 200,
	stllGsP_TA1 = 201,
	stllGsP_AEM = 202,
	stllGsP_CBW = 203,
	stllGsP_COU = 204,
	stllGsP_COV = 205,

	stllGsP_XDIR = 206,
	stllGsP_SSAX = 207,
	stllGsP_SSAY = 208,
	stllGsP_DSAX = 209,
	stllGsP_DSAY = 210,
	stllGsP_RRW = 211,
	stllGsP_RRH = 212,

	stllGsP_U = 213,
	stllGsP_V = 214,
	stllGsP_OFX = 215,
	stllGsP_OFY = 216,
	stllGsP_X = 217,
	stllGsP_Y = 218,
	stllGsP_Z = 219,
	stllGsP_ZBP = 220,
	stllGsP_ZMSK = 221
};

/* One quadword of a packet in the A+D format: the value of a register and its number. */
#define STLL_AD(type) \
	struct { \
		type d; \
		u_int addr; \
		u_int pad; \
	}

typedef STLL_AD(ps2_gsreg_alpha) stllAD_ALPHA;
typedef STLL_AD(ps2_gsreg_clamp) stllAD_CLAMP;
typedef STLL_AD(ps2_gsreg_dimx) stllAD_DIMX;
typedef STLL_AD(ps2_gsreg_dthe) stllAD_DTHE;
typedef STLL_AD(ps2_gsreg_pabe) stllAD_PABE;
typedef STLL_AD(ps2_gsreg_prim) stllAD_PRIM;
typedef STLL_AD(ps2_gsreg_rgbaq) stllAD_RGBAQ;
typedef STLL_AD(ps2_gsreg_scissor) stllAD_SCISSOR;
typedef STLL_AD(ps2_gsreg_test) stllAD_TEST;
typedef STLL_AD(ps2_gsreg_xyoffset) stllAD_XYOFFSET;
typedef STLL_AD(ps2_gsreg_xyz) stllAD_XYZ;

/* The frame buffers: what is drawn has a packet for each, and rebuilds them all after a change. */
#define STLL_NUM_FRAME_BUFFERS 2

/* A GIF tag. */
typedef struct {
	/* 0x00 */ u_int word[4];
} stllGifTag; /* size = 0x10 */

typedef struct {
	/* 0x00 */ stllAD_RGBAQ color;
	/* 0x10 */ stllAD_XYZ position;
} stllVertex; /* size = 0x20 */

/* The packet that moves the drawing offset. */
typedef struct {
	/* 0x00 */ stllGifTag tag;
	/* 0x10 */ stllAD_XYOFFSET xyoffset;
} stllOffsetPacket; /* size = 0x20 */

/* stllGs.c */
extern int stllGs__Context; /* GS context the packets are built for, 0 or 1 */

/* Writes the value of a register, from a list of pairs (stllGsP_*, value) ended by stllGsEnd, and its number. */
void stllGs__RegisterAddrAndParameters(void *ad, int reg, ...);

/* Transparent pixels are not drawn; there is no Z test. */
#define STLL_SET_TEST(ad) \
	stllGs__RegisterAddrAndParameters(ad, stllGsTEST, stllGsP_ATE, PS2_GS_TEST_ATE_ON, stllGsP_ATST, \
	    PS2_GS_TEST_ATST_GREATER, stllGsP_AREF, 0, stllGsP_AFAIL, PS2_GS_TEST_AFAIL_KEEP, stllGsP_DATE, \
	    PS2_GS_TEST_DATE_OFF, stllGsP_ZTE, PS2_GS_TEST_ZTE_OFF, stllGsP_ZTST, PS2_GS_TEST_ZTST_NEVER, stllGsEnd)

#define STLL_SET_CLAMP(ad) \
	stllGs__RegisterAddrAndParameters(ad, stllGsCLAMP, stllGsP_WMS, PS2_GS_CLAMP_REPEAT, stllGsP_WMT, \
	    PS2_GS_CLAMP_REPEAT, stllGsP_MINU, 0, stllGsP_MAXU, 255, stllGsP_MINV, 0, stllGsP_MAXV, 255, stllGsEnd)

/* Blends what is drawn over the buffer by its alpha: (Cs - Cd) * As + Cd. */
#define STLL_SET_ALPHA(ad) \
	stllGs__RegisterAddrAndParameters(ad, stllGsALPHA, stllGsP_A, PS2_GS_ALPHA_A_CS, stllGsP_B, \
	    PS2_GS_ALPHA_B_CD, stllGsP_C, PS2_GS_ALPHA_C_AS, stllGsP_D, PS2_GS_ALPHA_D_CD, stllGsP_FIX, 128, \
	    stllGsEnd)

#define STLL_SET_PABE(ad) \
	stllGs__RegisterAddrAndParameters(ad, PS2_GS_PABE, stllGsP_PABE, PS2_GS_PABE_OFF, stllGsEnd)

/* A primitive without texture; the last four arguments are the fields of the register. */
#define STLL_SET_PRIM(ad, prim, iip, abe, fix) \
	stllGs__RegisterAddrAndParameters(ad, PS2_GS_PRIM, stllGsP_PRIM, prim, stllGsP_IIP, iip, stllGsP_TME, \
	    PS2_GS_PRIM_TME_OFF, stllGsP_FGE, PS2_GS_PRIM_FGE_OFF, stllGsP_ABE, abe, stllGsP_AA1, \
	    PS2_GS_PRIM_AA1_OFF, stllGsP_FST, PS2_GS_PRIM_FST_UV, stllGsP_CTXT, stllGs__Context, stllGsP_FIX, fix, \
	    stllGsEnd)

/* stllDma.c: add to the DMA chain of the frame. */
void stllDma__AddCall(void *packet);
void stllDma__AddRefGifData(void *packet, int qwc);

/* stllGif.c */

/* The nregs arguments at the end are PS2_GIFTAG_REGS_*. */
void stllGif__MakeGifTag(void *tag, int nloop, int eop, int pre, unsigned long long prim, u_int flg, int nregs, ...);
void stllGif__MakeGifPacketHeader_PACKED_AD(void *tag, int nloop);
void stllGif__MakeGifPacketHeader_IMAGE(void *tag, int nloop);

/* Builds a packet from num pairs: the number of a register, and its value as an unsigned long long. */
void stllGif__MakeGifPacket_PACKED_AD(void *packet, int num, ...);

/* The num arguments at the end are PS2_GIFTAG_REGS_*. */
void stllGif__MakeGifPacketHeader_REGLIST(void *tag, int num, ...);

/* Builds a packet from num pairs: a PS2_GIFTAG_REGS_*, and the value as an unsigned long long. */
void stllGif__MakeGifPacket_REGLIST(void *packet, int num, ...);

void stllGif__PrintGifPacket_PACKED(void *packet);
void stllGif__PrintGifPacket_REGLIST(void *packet);

/* stllVif.c */
u_int stllVif__MakeVifCode(int cmd, int num, int immediate, int flg);

#ifdef __cplusplus
}
#endif

#endif
