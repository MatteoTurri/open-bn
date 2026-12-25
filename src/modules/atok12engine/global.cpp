/*
 * The global variables of the engine: the default session, the readings of the particles, and the tables that turn the
 * codes of JIS X 0208 into half-width characters.
 */

#include "consthin.h"
#include "constatok.h"
#include "constnum.h"
#include "constflag.h"
#include "constlim.h"
#include "atokprocessattach.h"
#include "global.h"
#include "kana.h"

/* A half-width character and what stands beside it: its voicing mark, or a space. */
#define HAN(mark, c) ((mark) << 8 | (c))

void *MI;

const char mapfilename[] = "JsMmf_ATOK12CE_SHARED_DATA";
const char MutexName[] = "JsMtx_ATOK12CE_SHARED_DATA";

unsigned char josi_ga[] = { KANA_KA, KANA_DAKUTEN, 0 };
unsigned char josi_no[] = { KANA_NO, 0 };
unsigned char josi_wo[] = { KANA_WO, 0 };
unsigned char josi_ni[] = { KANA_NI, 0 };
unsigned char josi_he[] = { KANA_HE, 0 };
unsigned char josi_to[] = { KANA_TO, 0 };
unsigned char josi_yori[] = { KANA_YO, KANA_RI, 0 };
unsigned char josi_kara[] = { KANA_KA, KANA_RA, 0 };
unsigned char josi_made[] = { KANA_MA, KANA_TE, KANA_DAKUTEN, 0 };
unsigned char josi_demo[] = { KANA_TE, KANA_DAKUTEN, KANA_MO, 0 };
unsigned char josi_de[] = { KANA_TE, KANA_DAKUTEN, 0 };
unsigned char josi_ha[] = { KANA_HA, 0 };
unsigned char josi_mo[] = { KANA_MO, 0 };
unsigned char josi_koso[] = { KANA_KO, KANA_SO, 0 };
unsigned char josi_sika[] = { KANA_SI, KANA_KA, 0 };
unsigned char josi_sae[] = { KANA_SA, KANA_E, 0 };
unsigned char josi_sura[] = { KANA_SU, KANA_RA, 0 };
unsigned char josi_dake[] = { KANA_TA, KANA_DAKUTEN, KANA_KE, 0 };
unsigned char josi_bakari[] = { KANA_HA, KANA_DAKUTEN, KANA_KA, KANA_RI, 0 };
unsigned char josi_kurai[] = { KANA_KU, KANA_RA, KANA_I, 0 };
unsigned char josi_gurai[] = { KANA_KU, KANA_DAKUTEN, KANA_RA, KANA_I, 0 };
unsigned char josi_nado[] = { KANA_NA, KANA_TO, KANA_DAKUTEN, 0 };
unsigned char josi_nanka[] = { KANA_NA, KANA_N, KANA_KA, 0 };
unsigned char josi_nante[] = { KANA_NA, KANA_N, KANA_TE, 0 };
unsigned char josi_hodo[] = { KANA_HO, KANA_TO, KANA_DAKUTEN, 0 };
unsigned char josi_datte[] = { KANA_TA, KANA_DAKUTEN, KANA_SMALL_TU, KANA_TE, 0 };
unsigned char josi_ya[] = { KANA_YA, 0 };
unsigned char josi_ka[] = { KANA_KA, 0 };
unsigned char josi_toten1[] = { KANA_TOUTEN, 0 };
unsigned char josi_toten2[] = { ',', 0 };
unsigned char josi_end[] = { 0 };

unsigned char *CatJosiTbl[CATJOSI_MAX] = {
	josi_ga,
	josi_no,
	josi_wo,
	josi_ni,
	josi_he,
	josi_to,
	josi_yori,
	josi_kara,
	josi_made,
	josi_demo,
	josi_de,
	josi_ha,
	josi_mo,
	josi_koso,
	josi_sika,
	josi_sae,
	josi_sura,
	josi_dake,
	josi_bakari,
	josi_kurai,
	josi_gurai,
	josi_nado,
	josi_nanka,
	josi_nante,
	josi_hodo,
	josi_datte,
	josi_ya,
	josi_ka,
	josi_toten1,
	josi_toten2,
	josi_end,
};

/* clang-format off */
unsigned short toktbl2[] = {
	HAN(' ', KANA_DAKUTEN), 0x212B,
	HAN(' ', KANA_HANDAKUTEN), 0x212C,
	HAN(KANA_DAKUTEN, ' '), 0x212B, /* never found: the code is above */
	HAN(KANA_HANDAKUTEN, ' '), 0x212C, /* never found: the code is above */
	HAN(KANA_DAKUTEN, KANA_U), 0x2574, /* "vu" */
	HAN(' ', KANA_CHOON), 0x213C,
	HAN(KANA_CHOON, ' '), 0x213C, /* never found: the code is above */
	0, 0,
};

unsigned char bkfk21[] = {
	/* the signs */
	' ', 0x21, '!', 0x2A, '"', 0x49, '#', 0x74, '$', 0x70, '%', 0x73, '&', 0x75, '\'', 0x47,
	'(', 0x4A, ')', 0x4B, '*', 0x76, '+', 0x5C, ',', 0x24, '-', 0x5D, '.', 0x25, '/', 0x3F,
	':', 0x27, ';', 0x28, '<', 0x63, '=', 0x61, '>', 0x64, '?', 0x29, '@', 0x77, '[', 0x4E,
	'\\', 0x6F, ']', 0x4F, '^', 0x30, '_', 0x32, '`', 0x2E, '{', 0x50, '|', 0x43, '}', 0x51,
	'~', 0x31,
	KANA_KUTEN, 0x23, KANA_KAGI_OPEN, 0x56, KANA_KAGI_CLOSE, 0x57, KANA_TOUTEN, 0x22,
	KANA_NAKATEN, 0x26, KANA_DAKUTEN, 0x2B, KANA_HANDAKUTEN, 0x2C,
	BKFK_END, BKFK_END,
	/* the kana */
	KANA_A, 0x22, KANA_I, 0x24, KANA_U, 0x26, KANA_E, 0x28,
	KANA_O, 0x2A, KANA_KA, 0x2B, KANA_KI, 0x2D, KANA_KU, 0x2F,
	KANA_KE, 0x31, KANA_KO, 0x33, KANA_SA, 0x35, KANA_SI, 0x37,
	KANA_SU, 0x39, KANA_SE, 0x3B, KANA_SO, 0x3D, KANA_TA, 0x3F,
	KANA_TI, 0x41, KANA_TU, 0x44, KANA_TE, 0x46, KANA_TO, 0x48,
	KANA_NA, 0x4A, KANA_NI, 0x4B, KANA_NU, 0x4C, KANA_NE, 0x4D,
	KANA_NO, 0x4E, KANA_HA, 0x4F, KANA_HI, 0x52, KANA_FU, 0x55,
	KANA_HE, 0x58, KANA_HO, 0x5B, KANA_MA, 0x5E, KANA_MI, 0x5F,
	KANA_MU, 0x60, KANA_ME, 0x61, KANA_MO, 0x62, KANA_YA, 0x64,
	KANA_YU, 0x66, KANA_YO, 0x68, KANA_RA, 0x69, KANA_RI, 0x6A,
	KANA_RU, 0x6B, KANA_RE, 0x6C, KANA_RO, 0x6D, KANA_WA, 0x6F,
	KANA_N, 0x73, KANA_WO, 0x72, KANA_SMALL_A, 0x21, KANA_SMALL_I, 0x23,
	KANA_SMALL_U, 0x25, KANA_SMALL_E, 0x27, KANA_SMALL_O, 0x29, KANA_SMALL_YA, 0x63,
	KANA_SMALL_YU, 0x65, KANA_SMALL_YO, 0x67, KANA_SMALL_TU, 0x43, KANA_WI, 0x70,
	KANA_WE, 0x71, KANA_SMALL_KA, 0x75, KANA_SMALL_KE, 0x76, KANA_SMALL_WA, 0x6E,
	0, 0,
};

unsigned char fksde[] = {
	KANA_U, 0x74, KANA_KA, 0x2C, KANA_KI, 0x2E, KANA_KU, 0x30,
	KANA_KE, 0x32, KANA_KO, 0x34, KANA_SA, 0x36, KANA_SI, 0x38,
	KANA_SU, 0x3A, KANA_SE, 0x3C, KANA_SO, 0x3E, KANA_TA, 0x40,
	KANA_TI, 0x42, KANA_TU, 0x45, KANA_TE, 0x47, KANA_TO, 0x49,
	KANA_HA, 0x50, KANA_HI, 0x53, KANA_FU, 0x56, KANA_HE, 0x59,
	KANA_HO, 0x5C, KANA_U, 0x74,
	0, 0,
};

unsigned char fksdf[] = {
	KANA_HA, 0x51, KANA_HI, 0x54, KANA_FU, 0x57, KANA_HE, 0x5A,
	KANA_HO, 0x5D,
	0, 0,
};
/* clang-format on */

tagADRS adrs[ADRS_MAX + 1] = {
	{ ' ', bkfk21 },
	{ KANA_DAKUTEN, fksde },
	{ KANA_HANDAKUTEN, fksdf },
	{ 0, 0 },
};

CManager *pMngDef = 0;
