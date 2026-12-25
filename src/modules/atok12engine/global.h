/*
 * Tables and names shared by the whole engine.
 */

#ifndef ATOK12ENGINE_GLOBAL_H
#define ATOK12ENGINE_GLOBAL_H

class CManager;

/* The names of the memory shared by all the sessions, and of the mutex that protects it. */
extern const char mapfilename[];
extern const char MutexName[];

/* The particles (josi), in half-width kana, and then the comma, which can stand in the place of one. */
extern unsigned char josi_ga[];
extern unsigned char josi_no[];
extern unsigned char josi_wo[];
extern unsigned char josi_ni[];
extern unsigned char josi_he[];
extern unsigned char josi_to[];
extern unsigned char josi_yori[];
extern unsigned char josi_kara[];
extern unsigned char josi_made[];
extern unsigned char josi_demo[];
extern unsigned char josi_de[];
extern unsigned char josi_ha[];
extern unsigned char josi_mo[];
extern unsigned char josi_koso[];
extern unsigned char josi_sika[];
extern unsigned char josi_sae[];
extern unsigned char josi_sura[];
extern unsigned char josi_dake[];
extern unsigned char josi_bakari[];
extern unsigned char josi_kurai[];
extern unsigned char josi_gurai[];
extern unsigned char josi_nado[];
extern unsigned char josi_nanka[];
extern unsigned char josi_nante[];
extern unsigned char josi_hodo[];
extern unsigned char josi_datte[];
extern unsigned char josi_ya[];
extern unsigned char josi_ka[];
extern unsigned char josi_toten1[];
extern unsigned char josi_toten2[];
extern unsigned char josi_end[];

#define CATJOSI_MAX 31

extern unsigned char *CatJosiTbl[CATJOSI_MAX]; /* josi_end is the last */

/* The numbers of the particles in CatJosiTbl. */
enum {
	JOSINO_GA,
	JOSINO_NO,
	JOSINO_WO,
	JOSINO_NI,
	JOSINO_HE,
	JOSINO_TO,
	JOSINO_YORI,
	JOSINO_KARA,
	JOSINO_MADE,
	JOSINO_DEMO,
	JOSINO_DE,
	JOSINO_HA,
	JOSINO_MO,
	JOSINO_KOSO,
	JOSINO_SIKA,
	JOSINO_SAE,
	JOSINO_SURA,
	JOSINO_DAKE,
	JOSINO_BAKARI,
	JOSINO_KURAI,
	JOSINO_GURAI,
	JOSINO_NADO,
	JOSINO_NANKA,
	JOSINO_NANTE,
	JOSINO_HODO,
	JOSINO_DATTE,
	JOSINO_YA,
	JOSINO_KA,
	JOSINO_TOTEN1,
	JOSINO_TOTEN2,
	JOSINO_END
};

/*
 * From JIS X 0208 to half-width, for CConvertEngine::sconve(): pairs of the half-width characters (voicing mark << 8 |
 * kana) and of the code. The other kana with a voicing mark are in fksde and fksdf.
 */
extern unsigned short toktbl2[];

/*
 * Pairs of the half-width character and of the second byte of the JIS code: symbols (row 0x21), then kana (rows 0x24
 * and 0x25) from BKFK_KANA on. fksde has the voiced kana, fksdf the half-voiced ones; a search goes through all.
 */
extern unsigned char bkfk21[];
extern unsigned char fksde[];
extern unsigned char fksdf[];

#define ADRS_MAX 3

/* The mark that goes with the characters of a table. */
struct tagADRS {
	unsigned char mark;
	unsigned char *table;
};

extern tagADRS adrs[ADRS_MAX + 1];

extern CManager *pMngDef; /* the default session */

#endif
