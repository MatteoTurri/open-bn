/*
 * The entry points of the engine.
 */

#ifndef ATOK12ENGINE_ATOKPROCESSATTACH_H
#define ATOK12ENGINE_ATOKPROCESSATTACH_H

class CManager;
struct ATOKOPENPARM;
struct _tagATOKCEPACKET;

/* The module of the engine, where its resources are. */
extern void *MI;

int ATOKprocessattach(void *module);
int ATOKprocessdetach();
int ATOKcmmuInit(unsigned short cmd, _tagATOKCEPACKET *packet);
void *ATOKopen(ATOKOPENPARM *parm);
void *ATOKCtxtCreate();
int ATOKCtxtDestroy(void *ctxt);
int ATOKcmmu(unsigned short cmd, void *ctxt, _tagATOKCEPACKET *packet);
int ATOKclose(void *ctxt);

#endif
