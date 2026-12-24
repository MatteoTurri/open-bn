/*
 * CConfig: the settings of the mailer, the common ones and those of the account.
 */

#ifndef MAILER_CONFIG_H
#define MAILER_CONFIG_H

#pragma interface

#include "bool.h"

extern "C" {
#include "account.h"
#include "prefs_common.h"
}

/* The ports of an account by default. */
#define DEFAULT_SMTP_PORT 25
#define DEFAULT_POP3_PORT 110

class CConfig {
public:
	CConfig();
	virtual ~CConfig();

	void ReadConfigFile();
	void DeleteConfigFile();
	PrefsAccount *CreateNewAccount();
	void Save();

	BOOL SetString(char **dest, char *string);
	BOOL SetPassword(char **dest, char *password);
	char *GetPassword(char *password);
	void CheckPassword(int *result);

	PrefsCommon *GetCommon() { return prefs_common_get_config(); }
	PrefsAccount *GetAccount() { return m_account; }
	BOOL IsNewAccount() { return m_newAccount; }
	int GetReadConfigResult() { return m_readResult; }

private:
	/* 0x00 */ PrefsAccount *m_account;
	/* 0x04 */ BOOL m_newAccount; /* there was no account: m_account has not been saved yet */
	/* 0x08 */ int m_readResult; /* PREFS_ACCOUNT_BAD_* bits, 0 if all went well */
}; /* size = 0x10, with the pointer to the virtual functions at 0x0C */

#endif
