/*
 * CDicOld: a dictionary of an older ATOK, which a library of its own reads.
 */

#ifndef ATOK12ENGINE_DICOLD_H
#define ATOK12ENGINE_DICOLD_H

struct tagCATGET;
struct tagCMNTPAC;
struct tagDICSET;
struct tagKGRINF;
struct tagOLDPAC;
struct tagSRCHPAC;
struct tagTANGO;

/* The versions of the dictionaries; the ones before DICVER_ATOK12 are for CDicOld. */
#define DICVER_ATOK10 10
#define DICVER_ATOK12 12

#define DICOLD_CAT_SIZE 0x1000

/* The only function of the library. */
typedef int (*CALLDICOLD)(unsigned long no, tagOLDPAC *pac);

class CDicOld {
public:
	CDicOld();
	~CDicOld();
	int Init();
	/* mode, size, next and name are for DICVER_ATOK10 only, and the engine gives 0 for all of them. */
	int Open(tagDICSET *set, unsigned long version, unsigned long mode, unsigned long size, unsigned long next,
	    const unsigned short *name, unsigned long *blockKosu);
	int Close();
	/* found: SRCHRES_*. */
	int Search(tagSRCHPAC *search, tagTANGO *tango, tagKGRINF *kugiri, unsigned long &flags, unsigned long *size,
	    unsigned long *next, int &found);
	int SearchUserKyoki(tagSRCHPAC *search, tagTANGO *key, tagTANGO *target, unsigned char *frontMask,
	    unsigned char *backMask, unsigned long *next, int &found);
	int SearchCatGet(tagSRCHPAC *search, tagTANGO *tango, tagCATGET *info, unsigned long *next, int &found);
	int GetCmnt(const tagTANGO *tango, unsigned long hinsi, tagCMNTPAC *cmnt, int &found);
	unsigned long GetLastError() { return error; }

private:
	void *library;
	CALLDICOLD call;
	/* The handle that the library gave, -1 if no file is open. */
	unsigned long handle;
	/* The next pair to give of cat, the words that go together (kyoki) with the last word. */
	int catNo;
	unsigned char cat[DICOLD_CAT_SIZE];
	unsigned long catSize;
	unsigned char unk_1014[180]; /* nothing uses it */
	unsigned long error;
};

#endif
