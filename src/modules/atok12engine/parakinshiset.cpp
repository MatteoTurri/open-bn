/*
 * CAnalysis: what the phrase before allows for the words of the next one.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"

/*
 * Returns KINSHI_*, and the kakari of the phrase as the high byte. Sets the nouns and the suffixes that HinMatch() and
 * SetDicHin() can take: meishiMask, setubiMask, afterMeishiOk.
 */
short CAnalysis::ParaKinshiSet(short no)
{
	unsigned char kakari;
	register short kinshi;

	kakari = answers[no].kakari;
	if (kakari == KAKARI_SUUSI)
		kinshi = KINSHI_SUUSI;
	else if (kakari == KAKARI_RENYOU || kakari == KAKARI_RENYOU_JOSI)
		kinshi = KINSHI_RENYOU;
	else if (kakari == KAKARI_MEISHI || kakari == KAKARI_SETSUBIGO || kakari == KAKARI_JOSUUSI)
		kinshi = KINSHI_MEISHI;
	else if (kakari == KAKARI_RENTAI)
		kinshi = KINSHI_RENTAI;
	else
		kinshi = KINSHI_NONE;
	if (engine->henkanMode == HENKANMODE_FUKUGO)
		kinshi = KINSHI_FUKUGO;
	kinshi += kakari * 0x100;

	if (engine->paraMode == PARAMODE_NEXT) {
		meishiMask = 0xFF;
		setubiMask = ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI;
		afterMeishiOk = 1;
	} else {
		meishiMask = 0xFF & ~(ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI);
		setubiMask = ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI;
		afterMeishiOk = 0;
		switch (kakari) {
		case KAKARI_MEISHI:
			meishiMask = 0xFF & ~(ANLHIN_SETTOGO | ANLHIN_KANSUSHI);
			setubiMask = ANLHIN_SETSUBIGO;
			afterMeishiOk = 1;
			break;
		case KAKARI_SUUSI:
			meishiMask = 0xFF & ~(ANLHIN_SETTOGO | ANLHIN_KANSUSHI);
			setubiMask = ANLHIN_JOSUSHI;
			break;
		case KAKARI_JOSUUSI:
			meishiMask = 0xFF & ~(ANLHIN_SETTOGO | ANLHIN_KANSUSHI);
			setubiMask = ANLHIN_SETSUBIGO;
			afterMeishiOk = 1;
			break;
		}
	}
	return kinshi;
}
