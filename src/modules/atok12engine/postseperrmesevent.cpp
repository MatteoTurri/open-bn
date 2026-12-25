/*
 * CManager: the error messages.
 */

#include "consthin.h"
#include "cmanager.h"
#include "mgrdata.h"
#include "mstrlen.h"
#include "syscolor.h"

/* From the thread of the analysis: the message is shown later. Only the first one is kept. */
void CManager::PostSepErrMesEvent(short no)
{
	if (!sepErrMes)
		sepErrMes = no;
}

void CManager::CallSepErrMesEvent(short no)
{
	emeseg(no);
}

/*
 * Shows the message `no` (SEPERR_*) on the system line, until the next key: only the first one (errMesShown), if the
 * client wants the messages (errMesOn), and not if the phrases already decided are used (decEnable), now or before the
 * call.
 */
void CManager::emeseg(short no)
{
	if (!errMesShown) {
		errMesShown = 1;
		if (!errMesOn)
			return;
		if (engine->decEnable || prevDecEnable)
			return;
		syscl2();
		errTextLen = mstrcpy_w(errText, ErrMesBuf[no]);
		if (errTextLen) {
			errText[errTextLen] = 0; /* redundant as written */
			errKind = ERRKIND_MESSAGE;
			errIcon = 0;
			if (no == SEPERR_DIC_NOT_FOUND || no == SEPERR_NOT_DIC || no == SEPERR_NO_DIC)
				errIcon = ERRICON_STOP;
			meseg(ap_err, dispCol + errMesCol, (unsigned char *)errText, ErrMesCol);
		}
	}
	return;
}
