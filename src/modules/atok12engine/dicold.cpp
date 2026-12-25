/*
 * The dictionaries of the versions before ATOK 12: a library with one function reads them, and here its packets are
 * filled and its answers are changed into the form that the engine has now.
 */

#include "constatok.h"
#include "constdic.h"
#include "dicmanager.h"
#include "dicold.h"
#include "atokdic.h"
#include "atokerror.h"
#include "catinfo.h"
#include "kugiriinfo.h"
#include "memutil.h"
#include "srchpac.h"
#include "system.h"
#include "tango.h"

/* The numbers of CallDicOld. */
enum {
	DICOLD_INIT,
	DICOLD_OPEN,
	DICOLD_CLOSE,
	DICOLD_SEARCH,
	DICOLD_SEARCH_CAT,
	DICOLD_GET_CMNT
};

/* The parts of speech of the older dictionaries: they have three bytes fewer before the masks. */
#define OLD_HINSI_ANL_SIZE 12
#define OLD_HINSI_ANL_MASK 6
#define HINSI_MASK_SIZE 6

/* What DICOLD_SEARCH_CAT gives for a word: the words that the user registered. */
#define OLD_CAT_USER 7

/* tagKGRINF with the older parts of speech. */
struct tagKGRINFOLD {
	unsigned char kugiriPos;
	unsigned char yomiLen1;
	unsigned char yomi1[33];
	unsigned char hyokiLen1;
	unsigned char hinsi1[OLD_HINSI_ANL_SIZE];
	unsigned char yomiLen2;
	unsigned char yomi2[33];
	unsigned char hyokiLen2;
	unsigned char hinsi2[OLD_HINSI_ANL_SIZE];
};

/* The packet of CallDicOld. */
struct tagOLDPAC {
	int found;
	unsigned long error;
	tagDICSET *set;
	const tagTANGO *tango;
	unsigned long unk_10; /* unused, but part of the layout */
	unsigned long kind;
	unsigned long mode;
	unsigned long size;
	unsigned long next;
	unsigned long flags;
	/* What they are depends on the call. */
	const void *data;
	const void *data2;
	tagKGRINFOLD *kugiri;
	unsigned long unk_34[2]; /* unused, but part of the layout */
};

static const char LIBRARY_NAME[] = "ATOK12DR";
static const char FUNCTION_NAME[] = "CallDicOld";

CDicOld::CDicOld()
{
	library = 0;
	call = 0;
	handle = -1;
}

CDicOld::~CDicOld()
{
	if (library)
		dFreeLibrary(library);
}

/* Loads the library if it is not there yet, and starts it. */
int CDicOld::Init()
{
	tagOLDPAC pac;

	if (library == 0 && call == 0) {
		if ((library = dLoadLibrary(LIBRARY_NAME)) == 0) {
			error = ATOKERR_NO_LIBRARY;
			return 0;
		}
		if ((call = (CALLDICOLD)dGetProcAddress(library, FUNCTION_NAME)) == 0) {
			dFreeLibrary(library);
			library = 0;
			error = ATOKERR_NO_LIBRARY;
			return 0;
		}
	}
	if (!call(DICOLD_INIT, &pac)) {
		error = pac.error;
		return 0;
	}
	return 1;
}

/* Keeps the handle of the library here and puts DICHANDLE_OLD in set. */
int CDicOld::Open(tagDICSET *set, unsigned long version, unsigned long mode, unsigned long size, unsigned long next,
    const unsigned short *name, unsigned long *blockKosu)
{
	tagOLDPAC pac;

	pac.set = set;
	pac.kind = version;
	if (version == DICVER_ATOK10) {
		pac.mode = mode;
		pac.size = size;
		pac.next = next;
		pac.data = name;
	}
	if (!call(DICOLD_OPEN, &pac)) {
		error = pac.error;
		return 0;
	} else {
		handle = set->handle;
		set->handle = DICHANDLE_OLD;
		*blockKosu = pac.flags; /* in this call, the number of blocks */
		return 1;
	}
}

int CDicOld::Close()
{
	tagOLDPAC pac;
	tagDICSET set;

	set.handle = handle;
	pac.set = &set;
	if (!call(DICOLD_CLOSE, &pac)) {
		error = pac.found; /* not pac.error, but nothing reads it after Close() */
		return 0;
	} else {
		handle = -1;
		return 1;
	}
}

int CDicOld::Search(tagSRCHPAC *search, tagTANGO *tango, tagKGRINF *kugiri, unsigned long &flags, unsigned long *size,
    unsigned long *next, int &found)
{
	tagOLDPAC pac;
	tagDICSET set;
	tagKGRINFOLD old;

	set.handle = handle;
	pac.set = &set;
	pac.tango = tango;
	pac.data = search->range;
	pac.data2 = search->hinsi;
	pac.kind = search->flags | (flags & 0xFFFF); /* the SRCHFLAG_*, without the FINDFLAG_* */
	pac.mode = search->mode;
	pac.kugiri = &old;
	if (search->mode == SRCH_RESUME)
		pac.mode = SRCH_NEXT;
	if (!call(DICOLD_SEARCH, &pac)) {
		error = pac.error;
		return 0;
	}
	if (size)
		*size = pac.size;
	if (next)
		*next = pac.next;
	flags |= pac.flags & (FINDFLAG_CMNT | FINDFLAG_KUGIRI);
	if (flags & FINDFLAG_KUGIRI) {
		kugiri->kugiriPos = old.kugiriPos;
		kugiri->yomiLen1 = old.yomiLen1;
		dStrCopy(kugiri->yomi1, old.yomi1);
		kugiri->hyokiLen1 = old.hyokiLen1;
		dCopyMemory(kugiri->hinsi1 + HINSI_ANL_MASK, old.hinsi1 + OLD_HINSI_ANL_MASK, HINSI_MASK_SIZE);
		kugiri->yomiLen2 = old.yomiLen2;
		dStrCopy(kugiri->yomi2, old.yomi2);
		kugiri->hyokiLen2 = old.hyokiLen2;
		dCopyMemory(kugiri->hinsi2 + HINSI_ANL_MASK, old.hinsi2 + OLD_HINSI_ANL_MASK, HINSI_MASK_SIZE);
	}
	found = pac.found;
	return 1;
}

/* Gives one pair of words at a time: the library gives all those of a word together, and cat keeps them. */
int CDicOld::SearchUserKyoki(tagSRCHPAC *search, tagTANGO *key, tagTANGO *target, unsigned char *frontMask,
    unsigned char *backMask, unsigned long *next, int &found)
{
	tagOLDPAC pac;
	tagDICSET set;
	tagCATGET info;

	dZeroMemory(&pac, sizeof(pac));
	dZeroMemory(&set, sizeof(set));
	set.handle = handle;
	pac.set = &set;
	pac.tango = key;
	pac.data = search->range;
	pac.data2 = cat;
	pac.kind = OLD_CAT_USER;
	pac.mode = search->mode;
	if (search->mode == SRCH_RESUME)
		pac.mode = SRCH_NEXT;
	if (search->mode != SRCH_SAME_YOMI) {
		if (!call(DICOLD_SEARCH_CAT, &pac)) {
			error = pac.error;
			return 0;
		}
		catNo = 0;
		found = pac.found;
		if (next)
			*next = pac.next;
		if (found)
			return 1;
		catSize = pac.size;
	}
	dZeroMemory(&info, sizeof(info));
	info.buf = cat;
	info.userSize = catSize;
	info.size = sizeof(cat);
	if (CCatInfo::CnvCatGetToUtCat(&info, catNo, key, target, frontMask, backMask, 1)) {
		found = SRCHRES_FOUND;
		return 1;
	}
	/* No pair is left for this word: goes on with the other words of the reading. */
	catNo = 0;
	while (1) {
		pac.mode = SRCH_SAME_YOMI;
		if (!call(DICOLD_SEARCH_CAT, &pac)) {
			error = pac.error;
			return 0;
		}
		if (pac.found == SRCHRES_FOUND) {
			info.userSize = catSize = pac.size;
			if (CCatInfo::CnvCatGetToUtCat(&info, catNo, key, target, frontMask, backMask, 1)) {
				found = SRCHRES_FOUND;
				return 1;
			} else {
				catNo = 0;
				continue;
			}
		} else {
			found = pac.found;
			break;
		}
	}
	return 1;
}

/* Gives the next word with all the words that go together with it, in the form that they have now. */
int CDicOld::SearchCatGet(tagSRCHPAC *search, tagTANGO *tango, tagCATGET *info, unsigned long *next, int &found)
{
	tagOLDPAC pac;
	tagDICSET set;

	dZeroMemory(&pac, sizeof(pac));
	dZeroMemory(&set, sizeof(set));
	set.handle = handle;
	pac.set = &set;
	pac.tango = tango;
	pac.data = search->range;
	pac.data2 = info->buf;
	pac.kind = 0;
	pac.mode = search->mode;
	if (search->mode == SRCH_RESUME)
		pac.mode = SRCH_NEXT;
	if (!call(DICOLD_SEARCH_CAT, &pac)) {
		error = pac.error;
		return 0;
	}
	found = pac.found;
	if (next)
		*next = pac.next;
	if (found == SRCHRES_FOUND) {
		unsigned long size = 0;
		unsigned char *buf = new unsigned char[CAT_MAX_SIZE + CAT_LEARN_MAX_SIZE];

		if (buf == 0) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		CCatInfo::CnvOldCatToNewCat(buf, size, info->buf, pac.size);
		dCopyMemory(info->buf, buf, size);
		info->userSize = size;
		info->systemSize = 0;
		delete[] buf;
	}
	return 1;
}

int CDicOld::GetCmnt(const tagTANGO *tango, unsigned long hinsi, tagCMNTPAC *cmnt, int &found)
{
	tagOLDPAC pac;
	tagDICSET set;

	dZeroMemory(&pac, sizeof(pac));
	dZeroMemory(&set, sizeof(set));
	set.handle = handle;
	pac.set = &set;
	pac.tango = tango;
	pac.data = cmnt;
	pac.kind = hinsi;
	if (!call(DICOLD_GET_CMNT, &pac)) {
		error = pac.error;
		return 0;
	}
	found = pac.found;
	return 1;
}
