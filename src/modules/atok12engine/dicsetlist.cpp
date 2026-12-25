/*
 * A search that gives the words of all the files of a set as if they were one dictionary: every file is at its own next
 * reading, and each step takes the nearest of them. A reading that more than one file has is given once, with the words
 * of all of them.
 */

#include "constatok.h"
#include "constdic.h"
#include "dicset.h"
#include "atokerror.h"
#include "hyokimode.h"
#include "listtango.h"
#include "memutil.h"
#include "srchpac.h"

CDicSetList::CDicSetList()
{
	list = 0;
}

CDicSetList::~CDicSetList()
{
	if (list)
		delete list;
}

int CDicSetList::Init(CDicSet &set)
{
	unsigned long i;

	for (i = 0; i < DICSETLIST_KOSU; i++) {
		dZeroMemory(&states[i], sizeof(states[i]));
		used[i] = 0;
	}
	current = DICSETLIST_MERGED;
	if (list) {
		delete list;
		list = 0;
	}
	return 1;
}

/* result: SRCHRES_*. A failure (0) leaves its reason in the error of the set, not in the one of the list. */
int CDicSetList::GetListStart(CDicSet &set, tagSRCHPAC *search, tagTANGO *tango, unsigned long &flags,
    unsigned long *count, unsigned long *percent, tagHYOKIMODE &mode, int &result, tagKGRINF *kugiri, tagCATGET *cat)
{
	unsigned long filePercent;
	unsigned long i;
	int exist = 0;

	for (i = 0; i < DICSETLIST_KOSU; i++) {
		if (set.files[i]) {
			if (set.files[i]->GetListRecord(search, flags, &filePercent, result)) {
				if (result == SRCHRES_END) {
					dStrCopy(states[i].yomi, search->range->last);
					states[i].result = result;
					states[i].exist = 0;
				} else if (result == SRCHRES_FOUND) {
					dStrCopy(states[i].yomi, set.files[i]->listYomi);
					states[i].percent = filePercent;
					states[i].result = result;
					states[i].exist = 1;
				} else {
					dStrCopy(states[i].yomi,
					    set.files[i]->blockInfo.GetBlockIndex(set.files[i]->listBlockNo));
					states[i].percent = filePercent;
					states[i].result = result;
					states[i].exist = 0;
				}
			} else {
				set.error = set.files[i]->GetLastError();
				return 0;
			}
		}
	}
	if (CheckSearchingEnd(set)) {
		unsigned long j;

		for (j = 0; j < DICSETLIST_KOSU; j++) {
			if (set.files[j])
				used[j] = 1;
		}
		current = DICSETLIST_MERGED;
		*percent = 100;
		result = SRCHRES_END;
		return 1;
	}
	exist = 0; /* redundant as written */
	if (CompareYomi(set, flags & SRCHFLAG_BACK, &exist)) {
		if (exist) {
			if (!MakeListImage(set, search->hinsi, flags, count, mode, result))
				return 0;
			if (flags & SRCHFLAG_KYOKI)
				GetListKyoki(tango, cat, result);
			else
				GetListTango(tango, kugiri, flags, result);
		} else {
			*percent = 0;
			result = SRCHRES_CONTINUE;
		}
	} else {
		if (states[current].exist) {
			if (!set.files[current]->MakeListImage(search->hinsi, flags, count, mode, result, 1)) {
				set.error = set.files[current]->GetLastError();
				return 0;
			}
			if (flags & SRCHFLAG_KYOKI) {
				if (!set.files[current]->GetListKyoki(tango, cat, result)) {
					set.error = set.files[current]->GetLastError();
					return 0;
				}
			} else {
				if (!set.files[current]->GetListTango(tango, kugiri, flags, result)) {
					set.error = set.files[current]->GetLastError();
					return 0;
				}
			}
		} else {
			*percent = 0;
			result = SRCHRES_CONTINUE;
		}
	}
	return 1;
}

/*
 * Forwards only the files that had the last reading (current or used) go on: the others already are at a later one.
 * Backwards a file whose reading is after search->range->current goes on too. Each goes on from its own last reading:
 * GetListRecord() looks at search->range->current only at the start of a search.
 */
int CDicSetList::GetList(CDicSet &set, tagSRCHPAC *search, tagTANGO *tango, unsigned long &flags, unsigned long *count,
    unsigned long *percent, tagHYOKIMODE &mode, int &result, tagKGRINF *kugiri, tagCATGET *cat)
{
	unsigned long i;
	unsigned long filePercent;
	unsigned char *saved;
	unsigned char yomi[DIC_YOMI_SIZE];
	int back = flags & SRCHFLAG_BACK;

	if (current != DICSETLIST_MERGED) {
		saved = search->range->current;
		if (!back) {
			if (dStrCompare(search->range->current, states[current].yomi) < 0) {
				dStrCopy(yomi, states[current].yomi);
				search->range->current = yomi;
			}
		} else {
			if (dStrCompare(search->range->current, states[current].yomi) > 0) {
				dStrCopy(yomi, states[current].yomi);
				search->range->current = yomi;
			}
		}
		if (states[current].result == SRCHRES_RESUME)
			search->mode = SRCH_NEXT;
		if (set.files[current]->GetListRecord(search, flags, &filePercent, result)) {
			if (result == SRCHRES_END) {
				if (back)
					dStrCopy(states[current].yomi, search->range->first);
				else
					dStrCopy(states[current].yomi, search->range->last);
				states[current].result = result;
				states[current].exist = 0;
			} else if (result == SRCHRES_FOUND) {
				dStrCopy(states[current].yomi, set.files[current]->listYomi);
				states[current].percent = filePercent;
				states[current].result = result;
				states[current].exist = 1;
			} else {
				dStrCopy(states[current].yomi,
				    set.files[current]->blockInfo.GetBlockIndex(set.files[current]->listBlockNo));
				states[current].percent = filePercent;
				states[current].result = result;
				states[current].exist = 0;
			}
		} else {
			set.error = set.files[current]->GetLastError();
			return 0;
		}
		search->range->current = saved;
		if (back) {
			/* The others go on too if their reading is after the one that the search is at. */
			for (i = 0; i < DICSETLIST_KOSU; i++) {
				if (i == current)
					continue;
				if (set.files[i] && dStrCompare(states[i].yomi, search->range->current) > 0) {
					dStrCopy(yomi, states[i].yomi);
					CDicFile::MakeLastYomi(yomi);
					saved = search->range->current;
					search->range->current = yomi;
					if (set.files[i]->GetListRecord(search, flags, &filePercent, result)) {
						if (result != SRCHRES_END) {
							dStrCopy(states[i].yomi, set.files[i]->listYomi);
							states[i].percent = filePercent;
							states[i].result = result;
							states[i].exist = 1;
						} else {
							dStrCopy(states[i].yomi, search->range->first);
							states[i].percent = filePercent;
							states[i].result = result;
							states[i].exist = 0;
						}
					} else {
						set.error = set.files[i]->GetLastError();
						return 0;
					}
					search->range->current = saved;
				}
			}
		}
	} else {
		for (i = 0; i < DICSETLIST_KOSU; i++) {
			if (used[i]) {
				saved = search->range->current;
				if (!back) {
					if (states[i].result != SRCHRES_END
					    && dStrCompare(search->range->current, states[i].yomi) < 0) {
						dStrCopy(yomi, states[i].yomi);
						search->range->current = yomi;
					}
				} else {
					if (states[i].result != SRCHRES_END
					    && dStrCompare(search->range->current, states[i].yomi) > 0) {
						dStrCopy(yomi, states[i].yomi);
						search->range->current = yomi;
					}
				}
				if (states[i].result == SRCHRES_RESUME)
					search->mode = SRCH_NEXT;
				if (set.files[i]->GetListRecord(search, flags, &filePercent, result)) {
					if (result == SRCHRES_END) {
						if (back)
							dStrCopy(states[i].yomi, search->range->first);
						else
							dStrCopy(states[i].yomi, search->range->last);
						states[i].result = result;
						states[i].exist = 0;
					} else if (result == SRCHRES_FOUND) {
						dStrCopy(states[i].yomi, set.files[i]->listYomi);
						states[i].percent = filePercent;
						states[i].result = result;
						states[i].exist = 1;
					} else {
						dStrCopy(states[i].yomi,
						    set.files[i]->blockInfo.GetBlockIndex(set.files[i]->listBlockNo));
						states[i].percent = filePercent;
						states[i].result = result;
						states[i].exist = 0;
					}
				} else {
					set.error = set.files[i]->GetLastError();
					return 0;
				}
				search->range->current = saved;
			} else if (back) {
				if (set.files[i] && dStrCompare(states[i].yomi, search->range->current) > 0) {
					dStrCopy(yomi, states[i].yomi);
					CDicFile::MakeLastYomi(yomi);
					saved = search->range->current;
					search->range->current = yomi;
					if (states[i].result == SRCHRES_RESUME)
						search->mode = SRCH_NEXT;
					if (set.files[i]->GetListRecord(search, flags, &filePercent, result)) {
						if (result == SRCHRES_END) {
							dStrCopy(states[i].yomi, search->range->first);
							states[i].result = result;
							states[i].exist = 0;
						} else if (result == SRCHRES_FOUND) {
							dStrCopy(states[i].yomi, set.files[i]->listYomi);
							states[i].percent = filePercent;
							states[i].result = result;
							states[i].exist = 1;
						} else {
							dStrCopy(states[i].yomi,
							    set.files[i]->blockInfo.GetBlockIndex(
							        set.files[i]->listBlockNo));
							states[i].percent = filePercent;
							states[i].result = result;
							states[i].exist = 0;
						}
					} else {
						return 0;
					}
					search->range->current = saved;
				}
			}
		}
	}
	if (CheckSearchingEnd(set)) {
		for (i = 0; i < DICSETLIST_KOSU; i++) {
			if (set.files[i])
				used[i] = 1;
		}
		current = DICSETLIST_MERGED;
		*percent = 100;
		result = SRCHRES_END;
		return 1;
	}
	int exist = 0;
	if (CompareYomi(set, back, &exist)) {
		if (exist) {
			if (!MakeListImage(set, search->hinsi, flags, count, mode, result))
				return 0;
			if (!*count) {
				result = SRCHRES_CONTINUE;
			} else if (flags & SRCHFLAG_KYOKI) {
				GetListKyoki(tango, cat, result);
			} else {
				GetListTango(tango, kugiri, flags, result);
			}
		} else {
			result = SRCHRES_CONTINUE;
		}
	} else {
		if (states[current].exist) {
			if (!set.files[current]->GetCont(states[current].yomi, result, 1)) {
				set.error = set.files[current]->GetLastError();
				return 0;
			}
			if (!set.files[current]->MakeListImage(search->hinsi, flags, count, mode, result, 1)) {
				set.error = set.files[current]->GetLastError();
				return 0;
			}
			if (!*count) {
				result = SRCHRES_CONTINUE;
			} else if (flags & SRCHFLAG_KYOKI) {
				if (!set.files[current]->GetListKyoki(tango, cat, result)) {
					set.error = set.files[current]->GetLastError();
					return 0;
				}
			} else {
				if (!set.files[current]->GetListTango(tango, kugiri, flags, result)) {
					set.error = set.files[current]->GetLastError();
					return 0;
				}
			}
		} else {
			result = SRCHRES_CONTINUE;
		}
	}
	return 1;
}

int CDicSetList::GetListOnly(CDicSet &set, tagTANGO *tango, unsigned long &flags, unsigned long *percent, int &result,
    tagKGRINF *kugiri, tagCATGET *cat)
{
	if (current != DICSETLIST_MERGED) {
		if (flags & SRCHFLAG_KYOKI) {
			if (!set.files[current]->GetListKyoki(tango, cat, result)) {
				set.error = set.files[current]->GetLastError();
				return 0;
			}
		} else {
			if (!set.files[current]->GetListTango(tango, kugiri, flags, result)) {
				set.error = set.files[current]->GetLastError();
				return 0;
			}
		}
	} else {
		/* The two functions do not fail, so current, which is no file here, is not used. */
		if (flags & SRCHFLAG_KYOKI) {
			if (!GetListKyoki(tango, cat, result)) { /* redundant as written */
				set.error = set.files[current]->GetLastError();
				return 0;
			}
		} else {
			if (!GetListTango(tango, kugiri, flags, result)) { /* redundant as written */
				set.error = set.files[current]->GetLastError();
				return 0;
			}
		}
	}
	return 1;
}

/* Only for the pairs (GetListKyoki()): GetListTango() goes to the next word by itself. */
void CDicSetList::NextTango(CDicSet &set)
{
	if (current != DICSETLIST_MERGED)
		set.files[current]->listTangoNo++;
	else
		listNo++;
}

int CDicSetList::MakeListImage(CDicSet &set, const unsigned char *hinsi, unsigned long &flags, unsigned long *count,
    tagHYOKIMODE &mode, int &result)
{
	unsigned long i;
	unsigned char yomi[DIC_YOMI_SIZE];

	for (i = 0; i < DICSETLIST_KOSU; i++) {
		if (used[i]) {
			dStrCopy(yomi, states[i].yomi);
			break;
		}
	}
	set.koho.Init();
	if (!set.GetCont(yomi, mode, 1))
		return 0;
	if (!list) {
		if (!(list = new CListTango)) {
			set.error = ATOKERR_NO_MEMORY;
			return 0;
		}
	} else {
		list->Init();
	}

	tagTANGO tango;
	tagKGRINF kugiri;
	unsigned short hyoki[DIC_HYOKI_SIZE];

	tango.yomi = yomi;
	tango.hyoki = hyoki;

	CTangoInfoEdit merged;
	CTangoInfoEdit *tangoInfo;
	unsigned short koho;
	unsigned short dic;
	unsigned long autoKind;
	unsigned long j;
	unsigned long wordFlags;
	unsigned long okuriMode;
	unsigned long okuri;
	unsigned long kosu;
	tagCATGET cat;
	unsigned char catBuf[CAT_BUF_SIZE];

	list->SetKey(yomi);
	kosu = set.koho.GetInfoCtr();
	cat.buf = catBuf;
	cat.size = CAT_BUF_SIZE;
	for (i = 0; i < kosu;) {
		koho = set.koho.Get(i);
		if (koho & KOHO_DELETED) {
			i = set.koho.GetNextIndex(i);
			continue;
		} else if (koho & KOHO_SAME_NEXT) {
			if (!set.GetMergeTango(merged, i, 0))
				return 0;
			tangoInfo = &merged;
		} else {
			dic = KOHO_DIC(koho);
			tangoInfo = set.files[dic]->record.GetTangoInfoPtr(KOHO_TANGO(koho));
		}
		i = set.koho.GetNextIndex(i);
		if (tangoInfo->IsLrnTango())
			continue;
		if (tangoInfo->IsInvisible())
			continue;
		if (flags & SRCHFLAG_KUGIRI) {
			autoKind = tangoInfo->GetAutoKind();
			if (autoKind == AUTOKIND_KUGIRI || autoKind == AUTOKIND_FUKUGO
			    || autoKind == AUTOKIND_FUKUGO_EI) {
				if (!(tangoInfo->GetTngInfoTbl2() & TANGO2_KUGIRI))
					continue;
			}
		}
		if ((flags & SRCHFLAG_KYOKI) && !(tangoInfo->GetTngInfoTbl2() & TANGO2_USER_KYOKI))
			continue;
		tango.kind = tangoInfo->GetTangoKind();
		for (j = 0; j < tangoInfo->GetHinsiCtr(1); j++) {
			tango.hinsi = tangoInfo->GetHinsiNo(j, 1);
			if (!hinsi[tango.hinsi - 1])
				continue;
			wordFlags = 0;
			if (tangoInfo->IsCmntInfoExist(tangoInfo->GetHinsiCtr(1) != 1 ? tango.hinsi : 0))
				wordFlags |= FINDFLAG_CMNT;
			if (tangoInfo->GetTngInfoTbl2() & TANGO2_KUGIRI) {
				wordFlags |= FINDFLAG_KUGIRI;
				tangoInfo->GetKugiriInfo(&kugiri);
			}
			if (flags & SRCHFLAG_KYOKI)
				tangoInfo->GetInfo((tagIMIGET *)0, &cat);
			/* The word is listed once, not for each okurigana. */
			okuriMode = 0;
			if (mode.okuri == OKURI_ANY) {
				mode.okuri = 0;
				okuriMode = OKURI_ANY;
			}
			tangoInfo->GetHyoki(yomi, hyoki, mode, okuri);
			if (okuriMode == OKURI_ANY)
				mode.okuri = okuriMode;
			if (!list->Add(&tango, &kugiri, flags & SRCHFLAG_KYOKI ? &cat : 0, wordFlags,
			        KOHO_DIC(koho) == DICSET_USER)) {
				set.error = list->GetLastError();
				return 0;
			}
		}
	}
	/* The kind and the marks of a word are known only when all its equals are in the list. */
	for (i = 0; i < list->GetCount();) {
		wordFlags = 0;
		if (!list->GetAt(i, &tango, (tagKGRINF *)0, wordFlags))
			break;
		if (!(tango.kind & (flags & TANGO_KIND_ALL)))
			list->Delete(&tango);
		else if ((flags & SRCHFLAG_CMNT) && !(wordFlags & FINDFLAG_CMNT))
			list->Delete(&tango);
		else
			i++;
	}
	*count = list->GetCount();
	listNo = 0;
	return 1;
}

int CDicSetList::GetListTango(tagTANGO *tango, tagKGRINF *kugiri, unsigned long &flags, int &result)
{
	if (!list->GetAt(listNo, tango, kugiri, flags)) {
		result = SRCHRES_NO_WORD;
		return 1;
	}
	listNo++;
	result = SRCHRES_FOUND;
	return 1;
}

int CDicSetList::GetListKyoki(tagTANGO *tango, tagCATGET *cat, int &result)
{
	if (!list->GetAt(listNo, tango, cat)) {
		result = SRCHRES_NO_WORD;
		return 1;
	}
	result = SRCHRES_FOUND;
	return 1;
}

int CDicSetList::CompareYomi(CDicSet &set, int back, int *exist)
{
	unsigned long i;
	unsigned long j;
	int cmp;

	dZeroMemory(used, sizeof(used));
	for (i = 0; i < DICSETLIST_KOSU; i++) {
		if (set.files[i] && states[i].result != SRCHRES_END) {
			current = i;
			for (j = 0; j < DICSETLIST_KOSU; j++) {
				if (j == i)
					continue;
				if (set.files[j] && states[j].result != SRCHRES_END) {
					/* Of two equal readings a record is the last forwards, the first backwards. */
					if (!back) {
						cmp = dStrCompare(states[i].yomi, states[j].yomi);
						if (cmp > 0)
							break;
						if (cmp == 0 && states[i].exist && !states[j].exist)
							break;
					} else {
						cmp = dStrCompare(states[i].yomi, states[j].yomi);
						if (cmp < 0)
							break;
						if (cmp == 0 && !states[i].exist && states[j].exist)
							break;
					}
				}
			}
			if (j == DICSETLIST_KOSU) {
				for (j = 0; j < DICSETLIST_KOSU; j++) {
					if (j == i)
						continue;
					if (set.files[j] && states[j].result != SRCHRES_END
					    && dStrCompare(states[i].yomi, states[j].yomi) == 0
					    && states[i].exist == states[j].exist) {
						*exist = states[i].exist;
						current = DICSETLIST_MERGED;
						used[i] = 1;
						used[j] = 1;
					}
				}
				if (current == DICSETLIST_MERGED) {
					return 1;
				} else {
					used[current] = 1;
					return 0;
				}
			}
		}
	}
	/* Never here: CheckSearchingEnd() has found a file that still has readings. */
	used[current] = 1;
	return 0;
}

/* Whether no file has any more readings. */
int CDicSetList::CheckSearchingEnd(CDicSet &set)
{
	int end = 1;
	unsigned long i;

	for (i = 0; i < DICSETLIST_KOSU; i++) {
		if (set.files[i] && states[i].result != SRCHRES_END)
			end = 0;
	}
	return end;
}

/* The mean of the files. Without a dictionary of the user the set has one less. */
unsigned long CDicSetList::GetPercent(CDicSet &set)
{
	unsigned long opened = 0;
	unsigned long total = 0;
	unsigned long kosu;
	unsigned long i;

	kosu = set.IsDicNull() ? DICSET_USER : DICSET_FILE_KOSU;
	for (i = 0; i < kosu; i++) {
		if (set.files[i]) {
			opened++;
			total += states[i].percent;
		}
	}
	if (!opened)
		return 0;
	return total / opened;
}
