/*
 * CConfig: the settings are read when the object is created and kept by libscemail. In the files a password starts
 * with a fixed mark, which tells whether the encrypted text was decoded with the right key.
 */

#pragma implementation

#include "config.h"
#include <stdio.h>
#include <string.h>
#include "app/biff.h"
#include "pfs.h"

extern "C" {
#include "defs.h"
#include "pfsfile.h"
#include "utils.h"
}

#define DEFAULT_SIZE_LIMIT 64 /* of the messages to receive, in KB */

/* The mark, with the halves of each byte swapped. */
static const char s_szSwappedMark[] = {
#include "../../../assets/modules/mailer/password_mark.inc"
	0
};

/* Returns the mark that a password has in the files. */
static inline char *l_GetMark()
{
	static char mark[sizeof(s_szSwappedMark)] = "";
	const unsigned char *src = (const unsigned char *)s_szSwappedMark;
	char *dst = mark;

	for (int i = 0; i < sizeof(s_szSwappedMark); i++) {
		unsigned char c = *src++;

		*dst++ = ((c & 0x0F) << 4) | (c >> 4);
	}
	return mark;
}

CConfig::CConfig()
{
	m_account = NULL;
	ReadConfigFile();
}

CConfig::~CConfig()
{}

/* Reads the files; if they cannot be used they are deleted, and an account is created if there is none. */
void CConfig::ReadConfigFile()
{
	unsigned char code[ENCRYPT_CODE_LEN];

	Biff::GetUniqueID(code);
	scemail_set_encrypt_code(code);
	prefs_common_read_config();
	m_readResult = account_read_config_all();
	if (m_readResult == 0)
		CheckPassword(&m_readResult);
	if (m_readResult > 0)
		DeleteConfigFile();

	PrefsAccount *account = account_get_default();

	if (account == NULL) {
		m_account = CreateNewAccount();
		m_newAccount = TRUE;
	} else {
		m_account = account;
		m_newAccount = FALSE;
	}
}

/* Deletes the files and the accounts, and reads the settings again, which gives the defaults. */
void CConfig::DeleteConfigFile()
{
	char path[PATH_SIZE];
	GList *list;

	sprintf(path, "%s%s/%s/%s", PfsGetPrefix(), HOME_DIR, RC_DIR, COMMON_RC);
	pfs_remove(path);
	sprintf(path, "%s%s/%s/%s", PfsGetPrefix(), HOME_DIR, RC_DIR, ACCOUNT_RC);
	pfs_remove(path);
	while ((list = account_get_list()) != NULL)
		account_destroy((PrefsAccount *)list->data);
	prefs_common_read_config();
	account_read_config_all();
}

/* Adds an account with the default settings, and makes it the default one. */
PrefsAccount *CConfig::CreateNewAccount()
{
	PrefsAccount *account = account_new();

	account->name = NULL;
	account->address = NULL;
	account->userid = NULL;
	account->passwd = NULL;
	account->smtp_server = NULL;
	account->recv_server = NULL;
	account->enable_size_limit = TRUE;
	account->size_limit = DEFAULT_SIZE_LIMIT;
	account->protocol = A_POP3;
	account->rmmail = FALSE;
	account->set_smtpport = TRUE;
	account->smtpport = DEFAULT_SMTP_PORT;
	account->set_popport = TRUE;
	account->popport = DEFAULT_POP3_PORT;
	account->pop_before_smtp = FALSE;
	account->use_smtp_auth = FALSE;
	account->smtp_userid = NULL;
	account->smtp_passwd = NULL;
	account->sig_path = NULL;
	account->signature_type = SIGNATURE_NONE;
	account->signature_text = NULL;
	account->filter_on_recv = FALSE;
	account->getall = FALSE;
	account_add(account);
	account_set_as_default(account);
	return account_get_default();
}

/* Writes the files. The passwords have the mark only while they are written. */
void CConfig::Save()
{
	if (m_account != NULL) {
		if (m_account->passwd != NULL) {
			char *password = s_strdup(m_account->passwd);

			SetPassword(&m_account->passwd, password);
			s_free(password);
		}
		if (m_account->smtp_passwd != NULL) {
			char *password = s_strdup(m_account->smtp_passwd);

			SetPassword(&m_account->smtp_passwd, password);
			s_free(password);
		}
	}
	account_save_config_all();
	prefs_common_save_config();
	if (m_newAccount)
		m_newAccount = FALSE;
	if (m_account != NULL) {
		char *password;

		password = m_account->passwd;
		if (password != NULL) {
			m_account->passwd = s_strdup(password + strlen(l_GetMark()));
			s_free(password);
		}
		password = m_account->smtp_passwd;
		if (password != NULL) {
			m_account->smtp_passwd = s_strdup(password + strlen(l_GetMark()));
			s_free(password);
		}
	}
}

/* Replaces *dest, a string of the settings, with a copy of string, or with NULL if string is empty. */
BOOL CConfig::SetString(char **dest, char *string)
{
	if (strlen(string) == 0) {
		if (*dest != NULL)
			s_free(*dest);
		*dest = NULL;
		return TRUE;
	}
	if (*dest != NULL)
		s_free(*dest);
	*dest = s_strdup(string);
	return *dest != NULL;
}

/* Like SetString, with the mark before the password. */
BOOL CConfig::SetPassword(char **dest, char *password)
{
	if (strlen(password) == 0) {
		if (*dest != NULL)
			s_free(*dest);
		*dest = NULL;
		return TRUE;
	}
	if (*dest != NULL)
		s_free(*dest);

	char *marked = new char[strlen(password) + strlen(l_GetMark()) + 1];

	if (marked == NULL)
		return FALSE;
	sprintf(marked, "%s%s", l_GetMark(), password);
	*dest = s_strdup(marked);
	delete[] marked;
	return *dest != NULL;
}

/* Returns the password of the settings as text: the mark is not there after CheckPassword. */
char *CConfig::GetPassword(char *password)
{
	return password;
}

/* Removes the mark from the passwords just read, or sets a bit of *result for a password without it. */
void CConfig::CheckPassword(int *result)
{
	PrefsAccount *account = account_get_default();

	if (account == NULL)
		return;
	if (account->passwd != NULL) {
		if (strlen(account->passwd) < strlen(l_GetMark())
		    || strncmp(account->passwd, l_GetMark(), strlen(l_GetMark())) != 0) {
			*result |= PREFS_ACCOUNT_BAD_PASSWD;
		} else {
			char *password = account->passwd;

			account->passwd = s_strdup(password + strlen(l_GetMark()));
			s_free(password);
		}
	}
	if (account->smtp_passwd != NULL) {
		if (strlen(account->smtp_passwd) < strlen(l_GetMark())
		    || strncmp(account->smtp_passwd, l_GetMark(), strlen(l_GetMark())) != 0) {
			*result |= PREFS_ACCOUNT_BAD_SMTP_PASSWD;
		} else {
			char *password = account->smtp_passwd;

			account->smtp_passwd = s_strdup(password + strlen(l_GetMark()));
			s_free(password);
		}
	}
}
