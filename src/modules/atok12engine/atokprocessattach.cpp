/*
 * What the program calls from outside: to open a session of the conversion, to give it a command, to close it.
 */

#include "consthin.h"
#include "constatok.h"
#include "constnum.h"
#include "constflag.h"
#include "constlim.h"
#include "atokprocessattach.h"
#include "canalysis.h"
#include "cmanager.h"
#include "global.h"

int ATOKprocessattach(void *module)
{
	MI = module;
	return 1;
}

int ATOKprocessdetach()
{
	return 1;
}

/* Does nothing. */
int ATOKcmmuInit(unsigned short cmd, _tagATOKCEPACKET *packet)
{
	return 0;
}

/* Returns the session, 0 on an error. */
void *ATOKopen(ATOKOPENPARM *parm)
{
	pMngDef = (CManager *)ATOKCtxtCreate();
	if (!pMngDef)
		return 0;
	if (!pMngDef->Init(parm)) {
		ATOKCtxtDestroy(pMngDef);
		return 0;
	}
	return pMngDef;
}

void *ATOKCtxtCreate()
{
	return new CManager;
}

int ATOKCtxtDestroy(void *ctxt)
{
	CManager *manager = (CManager *)ctxt;

	delete manager;
	return 1;
}

/* Gives cmd to the session; without ctxt, to the last one that was opened. */
int ATOKcmmu(unsigned short cmd, void *ctxt, _tagATOKCEPACKET *packet)
{
	CManager *manager = (CManager *)ctxt;

	if (!manager) {
		if (!pMngDef)
			return 0;
		else
			manager = pMngDef;
	}
	manager->atok_int(cmd, packet);
	return 1;
}

int ATOKclose(void *ctxt)
{
	int ret;
	CManager *manager = (CManager *)ctxt;

	if (!manager) {
		if (!pMngDef) {
			return 0;
		} else {
			manager->DicFileClose();
			ret = ATOKCtxtDestroy(manager);
			if (ret)
				pMngDef = 0;
			return ret;
		}
	}
	manager->DicFileClose();
	ret = ATOKCtxtDestroy(manager);
	return ret;
}
