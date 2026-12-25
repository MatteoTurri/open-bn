/*
 * CManager: the client says whether it is a program of JustSystems. Nothing depends on it.
 */

#include "consthin.h"
#include "atokcepacket.h"
#include "cmanager.h"

void CManager::JSAplOn(_tagATOKCEPACKET *packet, short on)
{
	if (on)
		jsAplOn = 1;
	return;
}

void CManager::JSAplOff(_tagATOKCEPACKET *packet, short off)
{
	if (off)
		jsAplOn = 0;
	return;
}
