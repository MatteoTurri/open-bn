/*
 * The resources of the engine: the tables of a new session, that CManager copies into ATOKMAPMEM, and what the
 * dictionaries need (CDicResource).
 */

#include "atokresource.h"

/* The keys: fkeyIndex, fkeyAssign, fkeyState and vfkeyAssign of ATOKMAPMEM. */
unsigned char lpFKEYASSIGNINDEX[] = {
#include "../../../assets/modules/atok12engine/fkeyassignindex.inc"
};

unsigned char lpFKEYASSIGNDATA[] = {
#include "../../../assets/modules/atok12engine/fkeyassigndata.inc"
};

unsigned char lpFKEYSTATETABLE[] = {
#include "../../../assets/modules/atok12engine/fkeystatetable.inc"
};

unsigned char lpVFKEYASSIGNDATA[] = {
#include "../../../assets/modules/atok12engine/vfkeyassigndata.inc"
};

/* The letters with an accent: ATOKMAPMEM::tuduri. */
unsigned char lpTUDURI[] = {
#include "../../../assets/modules/atok12engine/tuduri.inc"
};

/* What the keys give (KEYTOP): those that all the keyboards have, then the others of each keyboard. */
unsigned char lpKEYTOPCMNDAT[] = {
#include "../../../assets/modules/atok12engine/keytopcmndat.inc"
};

unsigned char lpKEYTOP106DAT[] = {
#include "../../../assets/modules/atok12engine/keytop106dat.inc"
};

unsigned char lpKEYTOP98DAT[] = {
#include "../../../assets/modules/atok12engine/keytop98dat.inc"
};

unsigned char lpKEYTOP101DAT[] = {
#include "../../../assets/modules/atok12engine/keytop101dat.inc"
};

unsigned char lpKEYTOPAXDAT[] = {
#include "../../../assets/modules/atok12engine/keytopaxdat.inc"
};

unsigned char lpKEYTOPJ3100DAT[] = {
#include "../../../assets/modules/atok12engine/keytopj3100dat.inc"
};

/* The indexes of the first blocks of a new dictionary of the user. */
unsigned char lpResBlock[] = {
#include "../../../assets/modules/atok12engine/resblock.inc"
};

/* The names of the parts of speech, in Shift JIS. */
unsigned char lpResString[] = {
#include "../../../assets/modules/atok12engine/resstring.inc"
};

/* The codes of the characters for the tries of a new dictionary (CDicCode). */
unsigned char lpResDouble[] = {
#include "../../../assets/modules/atok12engine/resdouble.inc"
};

/* The CMNHEADER_SIZE bytes that begin a new dictionary. */
unsigned char lpResCmnHeader[] = {
#include "../../../assets/modules/atok12engine/rescmnheader.inc"
};
