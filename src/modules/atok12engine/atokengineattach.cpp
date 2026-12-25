/*
 * The door of the library: the functions that a client looks for by name.
 *
 * AtokEngineAttach() comes first. AtokCreateSession() then opens a session with the settings of the client: an
 * ATOKOPENPARM, with 0xFF in all that is not given, and 0 in sepaThreadOn (see dummythread.cpp). All the rest goes
 * through AtokCommunicate(), with the number of a call (CMCALL_*) and a packet for its arguments and its results:
 * _tagATOKCEPACKET, in atokcepacket.h. A client can give its own tables of the keys and of the romaji
 * (CMCALL_CUSTOM_DATA); it turns the conversion on (CMCALL_KANJI_ON), chooses what is typed (CMCALL_CHAR_ATTRIBUTE,
 * CMCALL_ROTMODE), and then sends each key with CMCALL_TRANS. The packet comes back with what became of the key
 * (CMRES_*), the text that is decided and the one that is still being converted. When the result is CMRES_ASK_HISTORY,
 * the client answers with CMCALL_RESULT_CLASS. CMCALL_KOHO_NO reads the list of the candidates or chooses one.
 * AtokDestroySession() ends the session, AtokEngineDettach() the use of the library.
 */

#include "consthin.h"
#include "constatok.h"
#include "constnum.h"
#include "constflag.h"
#include "constlim.h"
#include "atokengineattach.h"
#include "atokdic.h"
#include "atokprocessattach.h"
#include "canalysis.h"

SJIS2UCS psjis2ucs;
UCS2SJIS pucs2sjis;

/* Takes the two converters of atokcodeconv.so, that all the sessions use. Returns 0 if one is missing. */
int AtokEngineAttach(SJIS2UCS sjis2ucs, UCS2SJIS ucs2sjis)
{
	if (sjis2ucs && ucs2sjis) {
		psjis2ucs = sjis2ucs;
		pucs2sjis = ucs2sjis;
		return 1;
	}
	return 0;
}

/* Does nothing. */
int AtokEngineDettach(void)
{
	return 1;
}

/*
 * parm: an ATOKOPENPARM. A setting whose bytes are all 0xFF keeps its default, but userName must be there, and hostName
 * must be a name or 0. Returns the session, 0 on an error.
 */
void *AtokCreateSession(void *parm)
{
	return ATOKopen((ATOKOPENPARM *)parm);
}

/* Closes the dictionaries of the session too. */
int AtokDestroySession(void *session)
{
	if (session) {
		ATOKclose(session);
		return 1;
	}
	return 0;
}

/*
 * cmd: CMCALL_*; msg: the _tagATOKCEPACKET. Returns 0 only without a session: an error of the call itself is in the
 * packet.
 */
int AtokCommunicate(unsigned short cmd, void *session, void *msg)
{
	int ret;
	_tagATOKCEPACKET *packet = (_tagATOKCEPACKET *)msg;

	if (session) {
		ret = ATOKcmmu(cmd, session, packet);
		return ret;
	}
	return 0;
}

/* The dictionaries without a session: `no` is DICCMN_* or DICUTL_*, after DICCMN_INIT. Nothing calls these four. */
CAtokDic *DICUT_new_CAtokDic(void)
{
	return new CAtokDic;
}

void DICUT_delete_CAtokDic(CAtokDic *dic)
{
	delete dic;
}

int DICUT_CallDicCmn(CAtokDic *dic, unsigned long no, tagCMNPAC *pac)
{
	return dic->CallDicCmn(no, pac);
}

int DICUT_CallDicUtl(CAtokDic *dic, unsigned long no, tagUTPAC *pac)
{
	return dic->CallDicUtl(no, pac);
}
