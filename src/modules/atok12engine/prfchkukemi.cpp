/*
 * CAnalysis: the proofreading (kousei) of the passive (ukemi): a verb with "reru" or "rareru", as "kakareru" (is
 * written) and "taberareru" (is eaten). The user sees "passive form".
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "constkousei.h"
#include "canalysis.h"
#include "cbunsetu.h"
#include "kana.h"
#include "keitaiso.h"
#include "kouseidata.h"
#include "mstrlen.h"

/* num: of keitaiso. Returns 1 if there is something to show. */
int CAnalysis::PrfChkUkemi(const CBunsetu &bunsetu, short num, const tag_KEITAISO *keitaiso)
{
	short i;
	const unsigned char *str;
	unsigned short len;
	int rareru = 0;

	if (!(bunsetu.GetWordInfo()->hyokiNo & HYOKINO_IN_DIC) || num < 2)
		return 0;
	if (keitaiso[0].kind == 0 || keitaiso[1].kind & KEITAISO_JOSI)
		return 0;

	str = bunsetu.GetKanaString() + keitaiso[0].end;
	len = keitaiso[1].end - keitaiso[0].end;
	if (*str == KANA_RA) {
		rareru = 1;
		str++;
		len--;
	}
	if (*str == KANA_RE) {
		for (i = 0; i < RERU_TABLE_NUM; i++) {
			if (len == ReruTable[i].len && ystrcmp(ReruTable[i].yomi, str) >= 0) {
				/* "reru" after a verb of one step is a form without "ra", not a passive. */
				if (!rareru && bunsetu.GetWordInfo()->hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN
				    && str[1] == KANA_RU)
					return 0;
				PrfSetResult(bunsetu, bunsetu.GetCurrentPos(), 0, wzUkemiMessage);
				return 1;
			} else if (len < ReruTable[i].len) {
				break;
			}
		}
	}
	return 0;
}
