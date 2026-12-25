/*
 * CLineupInfo: the order in which the words of a record are offered.
 * CLineupKoho: the candidates (koho) of a reading, the words of all the dictionaries in the order in which they are
 * offered.
 */

#ifndef ATOK12ENGINE_LINEUPINFO_H
#define ATOK12ENGINE_LINEUPINFO_H

#include "memutil.h"

#define LINEUP_MAX 512

class CLineupInfo {
public:
	CLineupInfo();
	~CLineupInfo();
	int Init();
	int Copy(const CLineupInfo &src);
	int GetData(unsigned char *dst);
	int SetData(const unsigned char *src);
	unsigned short Get(unsigned long n);
	int Add(unsigned short tangoNo);
	int Insert(unsigned long n, unsigned short tangoNo);
	int Move(unsigned long n, unsigned short tangoNo);
	/* -1 if the word is not there. */
	unsigned long GetIndex(unsigned short tangoNo);
	int Delete(unsigned short tangoNo);
	int Undelete(unsigned short tangoNo);
	int Remove(unsigned short tangoNo);
	unsigned short GetInfoCtr() { return infoCtr; }
	int IsDeleted(unsigned long n) { return info[n] & KOHO_DELETED; }
	unsigned long GetLastError() { return error; }

private:
	unsigned long error;
	unsigned short infoCtr;
	/* The numbers of the words (KOHO_TANGO_MASK), with the flag of the deleted ones (KOHO_DELETED). */
	unsigned short info[LINEUP_MAX];
};

#define LINEUPKOHO_MAX 1024UL
#define LINEUPKOHO_KEY_SIZE 34

/*
 * A candidate: the number of its dictionary in the set, from 1 on, and that of the word in the record. The equal words
 * of more dictionaries are together, all but the last with KOHO_SAME_NEXT; KOHO_DELETED is a deleted word.
 */
#define KOHO_NO(dic, tango) ((((dic) + 1) << KOHO_DIC_SHIFT) | (tango))
#define KOHO_DIC(koho) ((((koho) & KOHO_DIC_MASK) >> KOHO_DIC_SHIFT) - 1)
#define KOHO_TANGO(koho) ((koho) & KOHO_TANGO_MASK)

class CLineupKoho {
public:
	CLineupKoho();
	~CLineupKoho();
	int Init();
	int Copy(const CLineupKoho &src);
	unsigned short Get(unsigned long n);
	int Add(unsigned short koho);
	int Insert(unsigned long n, unsigned short koho);
	int Move(unsigned long n, unsigned short koho);
	/* -1 if the candidate is not there. */
	unsigned long GetIndex(unsigned short koho);
	/* The first candidate after n and the words equal to it. */
	unsigned long GetNextIndex(unsigned long n);
	/* The candidate that learns for koho: the equal word of the user's dictionary, if there is one. */
	unsigned short GetLrnTgt(unsigned short koho);
	/* Adds a word of the user's dictionary after the equal one. */
	int AddUserTango(unsigned short koho, unsigned short same);
	void SetKey(const unsigned char *yomi) { dStrCopy(key, yomi); }
	int IsSameKey(const unsigned char *yomi) { return dStrCompare(key, yomi) == 0; }
	int IsDeleted(unsigned long n) { return info[n] & KOHO_DELETED; }
	void Chain(unsigned long n) { info[n] |= KOHO_SAME_NEXT; }
	unsigned short GetInfoCtr() { return infoCtr; }

private:
	unsigned long error;
	unsigned char key[LINEUPKOHO_KEY_SIZE];
	unsigned short infoCtr;
	unsigned short info[LINEUPKOHO_MAX];
};

#endif
