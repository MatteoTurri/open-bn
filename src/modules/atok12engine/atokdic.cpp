/*
 * The calls to the dictionaries: each number is a function of CDicManager, with its parameters in the packet.
 * DICCMN_INIT makes the manager, so it comes before all the others.
 */

#include "constatok.h"
#include "constdic.h"
#include "atokdic.h"
#include "dicmanager.h"
#include "atokerror.h"
#include "memutil.h"

CAtokDic::CAtokDic()
{
	manager = 0;
}

CAtokDic::~CAtokDic()
{
	if (manager) {
		delete manager;
	}
}

/* Returns 0 on a failure, with the reason in pac->error. */
int CAtokDic::CallDicCmn(unsigned long no, tagCMNPAC *pac)
{
	int ret = 1;

	switch (no) {
	case DICCMN_INIT:
		if (manager == 0) {
			if ((manager = new CDicManager) == 0) {
				pac->error = ATOKERR_NO_MEMORY;
				return 0;
			}
		}
		manager->uid = uid;
		manager->gid = gid;
		ret = manager->Init(pac ? (const unsigned short *)pac->data : 0,
		    pac ? (const unsigned short *)pac->data2 : 0);
		break;
	case DICCMN_GET_DIC_NAME:
		ret = manager->GetDicName(pac->set);
		break;
	case DICCMN_SET_DIC_NAME:
		ret = manager->SetDicName(pac->set);
		break;
	case DICCMN_GET_DIC_TITLES:
		ret = manager->GetDicTitle((tagDICTITLESET *)pac->data);
		break;
	case DICCMN_GET_DIC_TITLE:
		ret = manager->GetDicTitle(pac->name, (unsigned short *)pac->data);
		break;
	case DICCMN_GET_DIC_SET_TITLE:
		if (manager->GetDicSetTitle(pac->set->no)) {
			dWStrCopy((unsigned short *)pac->data, manager->GetDicSetTitle(pac->set->no));
		}
		break;
	case DICCMN_SET_DIC_SET_TITLE:
		manager->SetDicSetTitle(pac->set->no, (const unsigned short *)pac->data);
		break;
	case DICCMN_GET_SHARE_DIC:
		pac->flag = manager->GetShareDic();
		break;
	case DICCMN_SET_SHARE_DIC:
		ret = manager->SetShareDic(pac->flag, &pac->oldFlag);
		break;
	case DICCMN_DISABLE_SHARED_MEMORY:
		manager->DisableSharedMemory();
		break;
	case DICCMN_GET_GAKU_MODE:
		pac->value = manager->GetGakuMode(pac->set->no);
		break;
	case DICCMN_SET_GAKU_MODE:
		manager->SetGakuMode(pac->set->no, pac->value, &pac->oldValue);
		break;
	case DICCMN_GET_AUTO_APPEND_MODE:
		pac->value = manager->GetAutoAppendMode(pac->set->no, pac->kind);
		break;
	case DICCMN_SET_AUTO_APPEND_MODE:
		manager->SetAutoAppendMode(pac->set->no, pac->kind, pac->value, &pac->oldValue);
		break;
	case DICCMN_GET_AI_GAKU_MODE:
		pac->value = manager->GetAiGakuMode(pac->set->no);
		break;
	case DICCMN_SET_AI_GAKU_MODE:
		manager->SetAiGakuMode(pac->set->no, pac->value, &pac->oldValue);
		break;
	case DICCMN_GET_HYOKI_MODE:
		if (((tagHYOKIMODE *)pac->data)->items & HYOKIMODE_OKURI) {
			((tagHYOKIMODE *)pac->data)->okuri = manager->GetOkuriMode();
		}
		if (((tagHYOKIMODE *)pac->data)->items & HYOKIMODE_HNZN) {
			((tagHYOKIMODE *)pac->data)->hnZn = manager->GetHnZnHyokiMode();
		}
		if (((tagHYOKIMODE *)pac->data)->items & HYOKIMODE_HNZN_KIND) {
			((tagHYOKIMODE *)pac->data)->hnZnKind = manager->GetHnZnHyokiKind();
		}
		if (((tagHYOKIMODE *)pac->data)->items & HYOKIMODE_HNZN_TANGO_KIND) {
			((tagHYOKIMODE *)pac->data)->hnZnTangoKind = manager->GetHnZnHyokiTangoKind();
		}
		if (((tagHYOKIMODE *)pac->data)->items & HYOKIMODE_ZEN_CODE_RULE) {
			((tagHYOKIMODE *)pac->data)->zenCodeRule = manager->GetZenkakuCodeRule();
		}
		if (((tagHYOKIMODE *)pac->data)->items & HYOKIMODE_HAN_KIGO) {
			dStrCopy(((tagHYOKIMODE *)pac->data)->hanKigo, manager->GetHanHyokiKigo());
		}
		if (((tagHYOKIMODE *)pac->data)->items & HYOKIMODE_ZEN_KIGO) {
			dStrCopy(((tagHYOKIMODE *)pac->data)->zenKigo, manager->GetZenHyokiKigo());
		}
		break;
	case DICCMN_SET_HYOKI_MODE:
		if (((tagHYOKIMODE *)pac->data)->items & HYOKIMODE_OKURI) {
			manager->SetOkuriMode(((tagHYOKIMODE *)pac->data)->okuri);
		}
		if (((tagHYOKIMODE *)pac->data)->items & HYOKIMODE_HNZN) {
			manager->SetHnZnHyokiMode(((tagHYOKIMODE *)pac->data)->hnZn);
		}
		if (((tagHYOKIMODE *)pac->data)->items & HYOKIMODE_HNZN_KIND) {
			manager->SetHnZnHyokiKind(((tagHYOKIMODE *)pac->data)->hnZnKind);
		}
		if (((tagHYOKIMODE *)pac->data)->items & HYOKIMODE_HNZN_TANGO_KIND) {
			manager->SetHnZnHyokiTangoKind(((tagHYOKIMODE *)pac->data)->hnZnTangoKind);
		}
		if (((tagHYOKIMODE *)pac->data)->items & HYOKIMODE_ZEN_CODE_RULE) {
			manager->SetZenkakuCodeRule(((tagHYOKIMODE *)pac->data)->zenCodeRule);
		}
		if (((tagHYOKIMODE *)pac->data)->items & HYOKIMODE_HAN_KIGO) {
			manager->SetHanHyokiKigo(((tagHYOKIMODE *)pac->data)->hanKigo);
		}
		if (((tagHYOKIMODE *)pac->data)->items & HYOKIMODE_ZEN_KIGO) {
			manager->SetZenHyokiKigo(((tagHYOKIMODE *)pac->data)->zenKigo);
		}
		break;
	case DICCMN_GET_APPEND_CAPS:
		pac->value = manager->GetAppendCaps(pac->set->no);
		break;
	case DICCMN_SET_APPEND_CAPS:
		manager->SetAppendCaps(pac->set->no, pac->value, &pac->oldValue);
		break;
	case DICCMN_GET_REGISTER_WORD_STYLE:
		ret = manager->GetRegisterWordStyle((tagHINSTR *)pac->data);
		break;
	case DICCMN_CHECK_ATOK_DIC:
		ret = manager->CheckAtokDic(pac->name, (tagDICCHECK *)pac->data, &pac->flag);
		break;
	case DICCMN_MAKE_DIC_FILE:
		ret = manager->MakeDicFile(pac->name, pac->flag, (const unsigned char *)pac->data);
		break;
	case DICCMN_OPEN:
		ret = manager->Open(pac->value);
		break;
	case DICCMN_CLOSE:
		ret = manager->Close();
		break;
	case DICCMN_CLOSE_LITE:
		ret = manager->CloseLite();
		break;
	case DICCMN_GET_ACTIVE_DIC:
		pac->value = manager->GetActiveDic();
		break;
	case DICCMN_SET_ACTIVE_DIC:
		ret = manager->SetActiveDic(pac->value, &pac->oldValue);
		break;
	case DICCMN_GET_DEFAULT_DIC:
		pac->value = manager->GetDefaultDic();
		break;
	case DICCMN_SET_DEFAULT_DIC:
		ret = manager->SetDefaultDic(pac->value, &pac->oldValue);
		break;
	case DICCMN_RESTORE_DEFAULT_DIC:
		manager->RestoreDefaultDic();
		break;
	case DICCMN_APPEND_WORD:
		ret = manager->AppendWord((const tagTANGO *)pac->data);
		if (!ret) {
			pac->error = manager->GetAppWordError(); /* APPWORDERR_* */
		}
		return ret;
	case DICCMN_DELETE_WORD:
		ret = manager->DeleteWord((const tagTANGO *)pac->data);
		break;
	case DICCMN_GET_LAST_ERROR:
		pac->error = manager->GetLastError();
		break;
	case DICCMN_GET_OKURI_MODE:
		pac->value = manager->GetOkuriMode();
		break;
	case DICCMN_SET_OKURI_MODE:
		pac->oldValue = manager->GetOkuriMode();
		manager->SetOkuriMode(pac->value);
		break;
	case DICCMN_GET_ZENKAKU_CODE_RULE:
		pac->value = manager->GetZenkakuCodeRule();
		break;
	case DICCMN_SET_ZENKAKU_CODE_RULE:
		pac->oldValue = manager->GetZenkakuCodeRule();
		manager->SetZenkakuCodeRule(pac->value);
		break;
	case DICCMN_GET_HNZN_HYOKI_MODE:
		pac->flag = manager->GetHnZnHyokiMode();
		break;
	case DICCMN_SET_HNZN_HYOKI_MODE:
		pac->oldFlag = manager->GetHnZnHyokiMode();
		manager->SetHnZnHyokiMode(pac->flag);
		break;
	/* The kinds (UNITY_*) of the kana, of the letters and of the digits have a byte each. */
	case DICCMN_GET_HNZN_HYOKI_KIND1:
		pac->value = manager->GetHnZnHyokiKind() & 0xFF;
		break;
	case DICCMN_SET_HNZN_HYOKI_KIND1:
		pac->oldValue = manager->GetHnZnHyokiKind() & 0xFF;
		manager->SetHnZnHyokiKind((pac->value & 0xFF) | (manager->GetHnZnHyokiKind() & 0xFFFF00));
		break;
	case DICCMN_GET_HNZN_HYOKI_KIND2:
		pac->value = manager->GetHnZnHyokiKind() & 0xFF00;
		break;
	case DICCMN_SET_HNZN_HYOKI_KIND2:
		pac->oldValue = manager->GetHnZnHyokiKind() & 0xFF00;
		manager->SetHnZnHyokiKind((pac->value & 0xFF00) | (manager->GetHnZnHyokiKind() & 0xFF00FF));
		break;
	case DICCMN_GET_HNZN_HYOKI_KIND3:
		pac->value = manager->GetHnZnHyokiKind() & 0xFF0000;
		break;
	case DICCMN_SET_HNZN_HYOKI_KIND3:
		pac->oldValue = manager->GetHnZnHyokiKind() & 0xFF0000;
		manager->SetHnZnHyokiKind((pac->value & 0xFF0000) | (manager->GetHnZnHyokiKind() & 0xFFFF));
		break;
	case DICCMN_GET_HAN_HYOKI_KIGO:
		dStrCopy((unsigned char *)pac->data, manager->GetHanHyokiKigo());
		break;
	case DICCMN_SET_HAN_HYOKI_KIGO:
		manager->SetHanHyokiKigo((const unsigned char *)pac->data);
		break;
	case DICCMN_GET_ZEN_HYOKI_KIGO:
		dStrCopy((unsigned char *)pac->data, manager->GetZenHyokiKigo());
		break;
	case DICCMN_SET_ZEN_HYOKI_KIGO:
		manager->SetZenHyokiKigo((const unsigned char *)pac->data);
		break;
	case DICCMN_GET_HNZN_HYOKI_TANGO_KIND:
		pac->flag = manager->GetHnZnHyokiTangoKind() & (TANGOKIND_USER | TANGOKIND_AUTO);
		break;
	case DICCMN_SET_HNZN_HYOKI_TANGO_KIND:
		pac->oldFlag = manager->GetHnZnHyokiTangoKind() & (TANGOKIND_USER | TANGOKIND_AUTO);
		manager->SetHnZnHyokiTangoKind(pac->flag ? TANGO_KIND_ALL : TANGOKIND_SYSTEM);
		break;
	case DICCMN_CHECK_SHARED_DIC:
		ret = manager->CheckSharedDic();
		break;
	case DICCMN_END:
		if (manager) {
			delete manager;
			manager = 0;
		}
		break;
	case DICCMN_IS_DIC_SET_AVAILABLE:
		pac->flag = manager->IsDicSetAvailable(pac->set->no);
		break;
	case DICCMN_IS_ANY_DIC_CHANGED:
		pac->flag = manager->IsDicChanged((unsigned long)-1);
		break;
	case DICCMN_GET_USER_NAME:
		ret = manager->GetUserName((unsigned short *)pac->data, (unsigned short *)pac->data2);
		break;
	case DICCMN_SET_USER_NAME:
		ret = manager->SetUserName((const unsigned short *)pac->data, (const unsigned short *)pac->data2);
		break;
	case DICCMN_IS_DIC_CHANGED:
		pac->flag = manager->IsDicChanged(pac->value);
		break;
	default:
		if (pac) {
			pac->error = 0;
		}
		return 0;
	}
	if (!ret && pac) {
		pac->error = manager->GetLastError();
	}
	return ret;
}

/* As CallDicCmn(), but DICANL_SEARCH_EXC and DICANL_GET_EXC do not set pac->error: 0 is that there is no rule. */
int CAtokDic::CallDicAnl(unsigned long no, tagANLPAC *pac)
{
	int ret;

	switch (no) {
	case DICANL_GET_HINSI:
		ret = manager->GetHinsi(pac->get);
		break;
	case DICANL_GET_FIRST:
		ret = manager->GetFirst(pac->get, pac->imi);
		break;
	case DICANL_GET_NEXT:
		ret = manager->GetNext(pac->get, pac->imi);
		break;
	case DICANL_GET_CAT_FIRST:
		ret = manager->GetCatFirst(pac->get, pac->imi, pac->cat);
		break;
	case DICANL_GET_CAT_NEXT:
		ret = manager->GetCatNext(pac->get, pac->imi, pac->cat);
		break;
	case DICANL_GET_CAT_HYOKI_NO:
		ret = manager->GetCatHyokiNo(pac->get, pac->imi, pac->cat);
		break;
	case DICANL_GET_CAT_PRONOUN:
		ret = manager->GetCatProNoun((tagPRONOUN *)pac->data);
		break;
	case DICANL_GET_CAT_CANCEL:
		ret = manager->GetCatCancel((const unsigned short *)pac->data, (const unsigned short *)pac->data2,
		    pac->value);
		break;
	case DICANL_GET_REC_CANCEL:
		ret = manager->GetRecCancel((tagRECOUT *)pac->data);
		break;
	case DICANL_REVIVE_REC_CANCEL:
		ret = manager->ReviveRecCancel((tagRECOUT *)pac->data);
		break;
	case DICANL_SET_REC_CANCEL:
		ret = manager->SetRecCancel((const tagRECOUT *)pac->data);
		break;
	case DICANL_INIT_EXC:
		ret = manager->InitExc((tagEXCGET *)pac->data);
		break;
	case DICANL_SEARCH_EXC:
		return manager->SearchExc((tagEXCGET *)pac->data);
	case DICANL_GET_EXC:
		return manager->GetExc((tagEXCGET *)pac->data);
	case DICANL_GET_EXC_CANCEL:
		ret = manager->GetExcCancel((tagEXCGET *)pac->data);
		break;
	case DICANL_SET_EXC_CANCEL:
		ret = manager->SetExcCancel((tagEXCGET *)pac->data);
		break;
	case DICANL_GET_KAKARI:
		ret = manager->GetKakari(pac->get, (unsigned char)pac->value);
		break;
	case DICANL_GET_AUTO_HINSI:
		ret = manager->GetAutoHinsi(pac->get);
		break;
	case DICANL_GET_AUTO_FIRST:
		ret = manager->GetAutoFirst(pac->get, pac->imi);
		break;
	case DICANL_GET_AUTO_NEXT:
		ret = manager->GetAutoNext(pac->get, pac->imi);
		break;
	case DICANL_GET_AUTO_CAT_FIRST:
		ret = manager->GetAutoCatFirst(pac->get, pac->imi, pac->cat);
		break;
	case DICANL_GET_AUTO_CAT_NEXT:
		ret = manager->GetAutoCatNext(pac->get, pac->imi, pac->cat);
		break;
	case DICANL_CHECK_DIC:
		ret = manager->CheckDic();
		break;
	case DICANL_GET_CMNT_DATA_FIRST:
		ret = manager->GetCmntDataFirst(pac->get, (tagCMNTGET *)pac->data, pac->flag);
		break;
	case DICANL_GET_CMNT_DATA_NEXT:
		ret = manager->GetCmntDataNext(pac->get, (tagCMNTGET *)pac->data);
		break;
	case DICANL_LRN_START:
		ret = manager->LrnStart(pac->get);
		break;
	case DICANL_LRN_END:
		ret = manager->LrnEnd(pac->get);
		break;
	case DICANL_LRN_TANGO:
		ret = manager->LrnTango(pac->get);
		break;
	case DICANL_LRN_TANGOKAN:
		ret = manager->LrnTangokan(pac->get);
		break;
	case DICANL_APPEND_WORD:
		switch (pac->value) {
		case APPENDWORD_KUGIRI:
			ret = manager->AppendWordKugiri(pac->get, (const tagKGRINF *)pac->data);
			break;
		case APPENDWORD_FUKUGO:
			ret = manager->AppendWordFukugo(pac->get, (const tagKGRINF *)pac->data);
			break;
		case APPENDWORD_MITOROKU:
			ret = manager->AppendWordMitoroku(pac->get);
			break;
		case APPENDWORD_ATO_EIJI:
			ret = manager->AppendWordAtoEiji(pac->get);
			break;
		case APPENDWORD_ATO_KATA:
			ret = manager->AppendWordAtoKata(pac->get);
			break;
		case APPENDWORD_ATO_HIRA:
			ret = manager->AppendWordAtoHira(pac->get);
			break;
		case APPENDWORD_FUKUGO_EI:
			ret = manager->AppendWordFukugoEi(pac->get, (const tagKGRINF *)pac->data);
			break;
		default:
			if (pac) {
				pac->error = 0;
			}
			return 0;
		}
		break;
	case DICANL_REVIVE_CAT_CANCEL:
		ret = manager->ReviveCatCancel((const unsigned short *)pac->data, (const unsigned short *)pac->data2,
		    pac->value);
		break;
	case DICANL_SET_CAT_CANCEL:
		ret = manager->SetCatCancel((const unsigned short *)pac->data, (const unsigned short *)pac->data2,
		    pac->value);
		break;
	case DICANL_SET_CAT_CANCEL_ALL:
		ret = manager->SetCatCancelAll((const unsigned short *)pac->data, (const unsigned short *)pac->data2);
		break;
	case DICANL_LRN_CAT:
		ret = manager->LrnCat((const tagGAKTGT *)pac->data, (const tagGAKINF *)pac->data2);
		break;
	case DICANL_LRN_KAKARI:
		ret = manager->LrnKakari(pac->get, pac->value);
		break;
	case DICANL_LRN_AUTO_TANGO_REAL:
		ret = manager->LrnAutoTangoReal(pac->get);
		break;
	case DICANL_GET_BY_HYOKI_NO:
		ret = manager->GetByHyokiNo(pac->get);
		break;
	default:
		if (pac) {
			pac->error = 0;
		}
		return 0;
	}
	if (!ret && pac) {
		pac->error = manager->GetLastError();
	}
	return ret;
}

/* As CallDicCmn(), for the dictionary in pac->set. */
int CAtokDic::CallDicUtl(unsigned long no, tagUTPAC *pac)
{
	int ret;

	if (manager == 0) {
		pac->error = 0;
		return 0;
	}
	switch (no) {
	case DICUTL_CHECK_ATOK_DIC:
		ret = manager->CheckAtokDic(pac->set, pac->value2, &pac->value, pac->flag, &pac->flag2);
		break;
	case DICUTL_OPEN:
		ret = manager->Open(pac->set, pac->value, pac->value2, &pac->result);
		break;
	case DICUTL_CLOSE:
		ret = manager->Close(pac->set);
		break;
	case DICUTL_SEARCH:
		ret = manager->Search(pac);
		break;
	case DICUTL_APPEND_WORD:
		ret = manager->AppendWord(pac->set->handle, pac->tango, (const tagKGRINF *)pac->data, pac->flag);
		break;
	case DICUTL_DELETE_WORD:
		ret = manager->DeleteWord(pac->set->handle, pac->tango);
		break;
	case DICUTL_SEARCH_WORD:
		ret = manager->SearchWord(pac->set->handle, pac->tango, (unsigned char *)pac->data, &pac->value,
		    pac->found);
		break;
	case DICUTL_CHANGE_WORD:
		ret = manager->ChangeWord(pac->set->handle, pac->tango, pac->tango2);
		break;
	case DICUTL_GAB_COLLECT:
		ret = manager->GabCollect(pac->set->handle, pac->value, &pac->value2, pac->found);
		break;
	case DICUTL_NOP:
		/* No code asks for it; the result would have no value. */
		break;
	case DICUTL_EXTEND_BLOCK:
		ret = manager->ExtendBlock(pac->set->handle, pac->value, &pac->value2, &pac->result, pac->found);
		break;
	case DICUTL_MAKE_DIC_FILE:
		ret = manager->MakeDicFile(pac->set->name, pac->flag, (const unsigned char *)pac->data);
		break;
	case DICUTL_APPEND_CMNT:
		ret = manager->AppendCmnt(pac->set->handle, pac->tango, (const tagCMNTPAC *)pac->data);
		break;
	case DICUTL_DELETE_CMNT:
		ret = manager->DeleteCmnt(pac->set->handle, pac->tango, (const tagCMNTPAC *)pac->data);
		break;
	case DICUTL_GET_CMNT:
		ret = manager->GetCmnt(pac->set->handle, pac->tango, pac->value, (tagCMNTPAC *)pac->data, pac->found);
		break;
	case DICUTL_MERGE_CMNT:
		ret = manager->MergeCmnt(pac->set->handle, pac->tango, (const tagCMNTPAC *)pac->data);
		break;
	case DICUTL_SEARCH_USER_KYOKI:
		ret = manager->SearchUserKyoki(pac->set->handle, (tagSEARCH *)pac->data, pac->value, pac->tango,
		    pac->tango2, (unsigned char *)pac->data2, (unsigned char *)pac->data3, &pac->result2, pac->found);
		break;
	case DICUTL_APPEND_USER_KYOKI:
		ret = manager->AppendUserKyoki(pac->set->handle, pac->tango, pac->tango2, (unsigned char *)pac->data,
		    (unsigned char *)pac->data2, pac->flag);
		break;
	case DICUTL_DELETE_USER_KYOKI:
		ret = manager->DeleteUserKyoki(pac->set->handle, pac->tango, pac->tango2, (unsigned char *)pac->data,
		    (unsigned char *)pac->data2);
		break;
	case DICUTL_MERGE_USER_KYOKI:
		ret = manager->MergeUserKyoki(pac->set->handle, (tagSEARCH *)pac->data, pac->value, pac->value2,
		    pac->flag, &pac->result2, pac->found);
		break;
	default:
		return 0;
	}
	if (!ret && pac) {
		pac->error = manager->GetLastError();
	}
	return ret;
}
