/*
 * CCmntInfo: the comments of a word.
 */

#ifndef ATOK12ENGINE_CMNTINFO_H
#define ATOK12ENGINE_CMNTINFO_H

#include "cmntdata.h"

class CCmntInfo {
public:
	CCmntInfo();
	~CCmntInfo();
	int Init();
	int Copy(const CCmntInfo &src);
	int Copy(const CCmntInfo &src, unsigned long hinsi);
	/* The form of the dictionary file; pos: the length of the data. */
	int SetCmntData(const unsigned char *src, unsigned short &pos);
	int GetCmntData(unsigned char *dst, unsigned short &pos);
	int MergeCmnt(const CCmntInfo &src, unsigned long hinsi);
	/* The comments of the user for a part of speech, all the comments if it is 0. */
	unsigned short GetCmntCtr(unsigned long hinsi);
	/* The index of the comment no of a part of speech, CMNT_INDEX_NONE if there is none. */
	unsigned short GetCmntHinsiIndex(unsigned long hinsi, unsigned short no);
	unsigned short GetSize();
	int SetCmntInfo(const tagCMNTPAC *pac, unsigned long hinsi);
	int MergeCmntInfo(const tagCMNTPAC *pac, unsigned long hinsi);
	int DeleteCmntInfo(const tagCMNTPAC *pac, unsigned long hinsi);
	/* The next comment of the user from pos on; end: set to 1 if there are no more. */
	int GetCmntInfo(tagCMNTPAC *pac, unsigned long hinsi, unsigned short &pos, int *end);
	int IsSameCmntExist(const tagCMNTPAC *pac, unsigned long hinsi);
	int IsCmntDataExist(unsigned long hinsi);
	/* Deletes the comments for the other parts of speech, up to the first one that is for all of them. */
	void CheckAndDeleteCmntInfo(unsigned long hinsi);
	/* The next comment from pos on, for a part of speech only those of the user; found: 0 if there are no more. */
	int GetCmntInfo(tagCMNTGET *get, unsigned long hinsi, unsigned short &pos, int *found);
	unsigned short GetCmntSize() const { return size; }
	unsigned short GetCmntCtr() const { return kosu; }
	const CCmntData &GetCmntData(unsigned long n) const { return *data[n]; }
	unsigned long GetLastError() const { return error; }

private:
	unsigned short size;
	unsigned short kosu;
	CCmntData **data;
	unsigned long error;
};

#endif
