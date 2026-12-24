/*
 * The settings and the folders: one object of each for the whole module.
 */

#include "data.h"

CDataFolder *s_pDataFolder = NULL;
CConfig *s_pConfig = NULL;

/* Creates the settings first: a new mailbox takes the account that they have set, if any. Returns TRUE. */
BOOL DataCreate()
{
	if (s_pConfig == NULL)
		s_pConfig = new CConfig;
	if (s_pDataFolder == NULL)
		s_pDataFolder = new CDataFolder;
	return TRUE;
}

/* Returns TRUE. */
BOOL DataDestroy()
{
	if (s_pDataFolder != NULL) {
		delete s_pDataFolder;
		s_pDataFolder = NULL;
	}
	if (s_pConfig != NULL) {
		delete s_pConfig;
		s_pConfig = NULL;
	}
	return TRUE;
}

/* This and GetConfig return NULL before DataCreate. */
CDataFolder *GetDataFolder()
{
	return s_pDataFolder;
}

CConfig *GetConfig()
{
	return s_pConfig;
}
