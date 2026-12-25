/*
 * CManager: the kanji with a radical (busyu), from the reading of the radical: the list of the symbols opens at the
 * first of them. A few readings are for other groups, such as the Roman numerals.
 */

#include "consthin.h"
#include "cconvertengine.h"
#include "cmanager.h"
#include "coderange.h"
#include "mgrdata.h"
#include "mstrlen.h"

/* Characters of BusyuData that need a test. mrsuji and rmsuji say whether the first two exist; here they always do. */
#define BUSYU_MARU_SUUJI 0x8740  /* the digits in a circle */
#define BUSYU_ROMA_SUUJI 0x8754  /* the Roman numerals */
#define BUSYU_GAIJI 0xF040       /* the characters of the user */

/* j_busyu(): the longest reading that it takes from BusyuData, where none has more than 9 characters. */
#define BUSYU_ENTRY_MAX 43

/* Returns 1 if the list is open. */
short CManager::busyu()
{
	short len;
	short i;
	short opened = 0;
	unsigned char *src;
	unsigned char *dst;

	if (!engine->yomiLen) {
		emeseg(SEPERR_BAD_YOMI);
		goto end;
	}
	if ((len = engine->yomiLen) > BUSYU_YOMI_MAX)
		len = BUSYU_YOMI_MAX;
	src = engine->yomi;
	dst = engine->busyuYomi;
	for (i = 0; i < len; i++, src++, dst++)
		*dst = *src;
	*dst = 0;
	if (j_busyu())
		goto end;
	if (busyuCode == BUSYU_MARU_SUUJI) {
		if (!mrsuji) {
			emeseg(SEPERR_BAD_YOMI);
		} else {
			To_KigouInit(busyuCode);
			opened = 1;
		}
	} else if (busyuCode == BUSYU_ROMA_SUUJI) {
		if (!rmsuji) {
			emeseg(SEPERR_BAD_YOMI);
		} else {
			To_KigouInit(busyuCode);
			opened = 1;
		}
	} else {
		if (busyuCode == BUSYU_GAIJI) {
			CodeFlgSet();
			busyuCode = gaimin; /* redundant as written */
		}
		To_KigouInit(busyuCode);
		opened = 1;
	}
end:
	return opened;
}

/* Opens the list of the symbols at this character of Shift JIS. */
void CManager::To_KigouInit(short code)
{
	kigouTop = code;
	status = STATUS_KIGOU_CALLED;
	rotMode = ROTMODE_KIGOU;
	errMesShown = 0;
	sysMsgOn = 0;
	kigouCur = 0;
	kigouPrev = 0;
	sysclr();
	modmsg();
	initDisp();
	return;
}

/* Looks for busyuYomi in BusyuData: busyuCode is the first character. Returns -1 if it is not there. */
int CManager::j_busyu()
{
	register short pos;
	register short len;
	unsigned char yomi[BUSYU_ENTRY_MAX + 1];
	unsigned char *data;

	busyuCode = 0;
	data = BusyuData;
	for (pos = 0; pos < BUSYU_SIZE - 3;) {
		len = 0;
		while (len < BUSYU_ENTRY_MAX) {
			if (data[pos] == BUSYU_END)
				break;
			yomi[len] = data[pos];
			pos++;
			len++;
		}
		yomi[len] = 0;
		pos++;
		if (len >= (short)sizeof(engine->busyuYomi)) /* redundant as written */
			break;
		if (!yystrcmp(yomi, engine->busyuYomi)) {
			busyuCode = data[pos + 1] * 0x100 + data[pos];
			return 0;
		}
		pos += 2;
	}
	emeseg(SEPERR_BAD_YOMI);
	return -1;
}
