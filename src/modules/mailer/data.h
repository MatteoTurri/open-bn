/*
 * The two objects that hold the data of the mailer: the settings and the folders.
 */

#ifndef MAILER_DATA_H
#define MAILER_DATA_H

#include "config.h"
#include "datafolder.h"

extern "C" {
BOOL DataCreate();
BOOL DataDestroy();
CDataFolder *GetDataFolder();
CConfig *GetConfig();
}

/* Returns the account, NULL before DataCreate. */
static inline PrefsAccount *l_GetAccount()
{
	return GetConfig() != NULL ? GetConfig()->GetAccount() : NULL;
}

#endif
