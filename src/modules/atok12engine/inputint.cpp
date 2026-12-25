/*
 * CManager: the calls of the client, by their number (CMCALL_*).
 */

#include "consthin.h"
#include "atokcepacket.h"
#include "cmanager.h"

/*
 * AX is an argument, and then the answer: 0, if the call gives no other one. Returns 0, or -1 if CMCALL_KEY_KANJI_OFF
 * cannot switch the input off now.
 */
short CManager::InputInt(unsigned short no, _tagATOKCEPACKET *packet)
{
	unsigned short ax = packet->ax;
	short result = 0;

	IctPreProc();
	packet->ax = 0;
	switch (no) {
	case CMCALL_TRANS_CHECK:
		TransProcCheck(packet);
		break;
	case CMCALL_TRANS:
		TransProc(packet);
		break;
	case CMCALL_STAT_SENCE:
		statSence(packet);
		break;
	case CMCALL_REDISP:
		reDispProc();
		break;
	case CMCALL_KANJI_ON:
		KanjiOn(packet);
		break;
	case CMCALL_KANJI_OFF:
		KanjiOff(packet);
		break;
	case CMCALL_ROTMODE_FORCE:
		setRotModeF(packet, ax);
		break;
	case CMCALL_ROTMODE:
		setRotMode(packet, ax);
		break;
	case CMCALL_GET_ROTMODE:
		getRotModeEX(packet, ax);
		break;
	case CMCALL_CHAR_ATTRIBUTE:
		setCharAttribute(packet, ax);
		break;
	case CMCALL_READ_TO_ZEN:
		ReadToZenStrConvert(packet, ax);
		break;
	case CMCALL_FLASH:
		atokFlash();
		break;
	case CMCALL_UNDO_CLEAR:
		setUndoClear();
		break;
	case CMCALL_UNDO:
		UndoCmdProc();
		break;
	case CMCALL_GET_KANALOCK_REQ:
		GetKanalockReq(packet);
		break;
	case CMCALL_CHANGE_COMPOSITION_A:
		ReTransCompA(packet, ax);
		break;
	case CMCALL_CHANGE_COMPOSITION_W:
		ReTransCompW(packet, ax);
		break;
	case CMCALL_CHECK_RECONVERT:
		CheckReConvertString(packet, ax);
		break;
	case CMCALL_RECONVERT:
		SetReConvertString(packet, ax);
		break;
	case CMCALL_CHANGE_READ:
		SetChangeRead(packet, ax);
		break;
	case CMCALL_DOCUMENT_FEED:
		SetDocumentFeedString(packet, ax);
		break;
	case CMCALL_RESULT_CLASS:
		SetResultStcClass(packet, ax);
		break;
	case CMCALL_ERROR_STRING:
		SetErrorMessageString(packet, ax);
		break;
	case CMCALL_KEY_KANJI_ON:
		result = KanOnKeyProc(packet);
		break;
	case CMCALL_KEY_KANJI_OFF:
		result = KanOffKeyProc(packet);
		break;
	default:
		packet->ax = ax;
		InputInt2(no, packet);
		break;
	}
	IctAfterProc();
	return result;
}

/* The settings and the other calls. A number that is not known leaves AX as it is. */
void CManager::InputInt2(unsigned short no, _tagATOKCEPACKET *packet)
{
	unsigned short ax = packet->ax;

	packet->ax = 0;
	if (no < 80) {
		/* Above all the modes, the keys, the dictionaries. */
		switch (no) {
		case CMCALL_HENKAN_MODE:
			sethenMode(packet, ax);
			break;
		case CMCALL_CODE_MODE:
			setcodeMode(packet, ax);
			break;
		case CMCALL_GAKU_MODE:
			setgakuMode(packet, ax);
			break;
		case CMCALL_KUTOUTEN:
			setkutoData(packet, ax);
			break;
		case CMCALL_KOTEI_MODE:
			setkoteMode(packet, ax);
			break;
		case CMCALL_OKURI_MODE:
			setOkuriMode(packet, ax);
			break;
		case CMCALL_HAN_MODE_ON:
			setSPCS(packet, ax);
			break;
		case CMCALL_KUTOUTEN_MODE:
			setkutoMode(packet, ax);
			break;
		case CMCALL_SKEY_CODE:
			setSkeycode(packet, ax);
			break;
		case CMCALL_TKEY_CODE:
			setTkeycode(packet, ax);
			break;
		case CMCALL_MENU_IM_VALID:
			imValid(packet, ax);
			break;
		case CMCALL_HAN_MODE_FORCE:
			setHanModeF(packet, ax);
			break;
		case CMCALL_HAN_MODE:
			setHanMode(packet, ax);
			break;
		case CMCALL_KANA_MODE:
			setKanMode(packet, ax);
			break;
		case CMCALL_KANA_DISP:
			setKanDsp(packet, ax);
			break;
		case CMCALL_FKEY_VALID:
			fkeyValid(packet, ax);
			break;
		case CMCALL_DIC_OPEN:
			DICopen(packet);
			break;
		case CMCALL_DIC_CLOSE:
			DICclose(packet);
			break;
		case CMCALL_DIC_MAKE:
			DICmake(packet, ax);
			break;
		case CMCALL_DIC_SHARED:
			setDICSharedMode(packet, ax);
			break;
		case CMCALL_DIC_NAME:
			setFilename(packet, ax);
			break;
		case CMCALL_SYSTEM_DIC_NO:
			setSysDFileNo(packet, ax);
			break;
		case CMCALL_AUTO_APPEND_MODE:
			setJappMode(packet, ax);
			break;
		case CMCALL_SPACE_FNC:
			setSpaceFnc(packet, ax);
			break;
		case CMCALL_GRPH_MODE:
			setGrphMode(packet, ax);
			break;
		case CMCALL_ROMAJI_BACK_MODE:
			setRmRcvMode(packet, ax);
			break;
		/* 52 to 54 are known, but there is only an error for them. */
		case 52:
			packet->ax = CMAX_ERROR;
			break;
		case 53:
			packet->ax = CMAX_ERROR;
			break;
		case 54:
			packet->ax = CMAX_ERROR;
			break;
		case CMCALL_UNITY_EXTRA_OLD:
			setZnhnHykExtraflg(packet, ax);
			break;
		case CMCALL_APPEND_CAPS:
			setEijiRegType(packet, ax);
			break;
		case CMCALL_GET_DIC_TITLE:
			getFileToTitle(packet);
			break;
		case CMCALL_GET_DIC_TITLES:
			getFileTitle(packet);
			break;
		case CMCALL_DIC_GAKU_MODE:
			setGakuFile(packet, ax);
			break;
		case CMCALL_DIC_SET_TITLE:
			setFileUserTitle(packet, ax);
			break;
		case CMCALL_CHECK_DIC_NAME:
			CheckDicFileName(packet);
			break;
		case CMCALL_PRE_READ:
			setPreReadSw(packet, ax);
			break;
		case CMCALL_AUTO_DECIDE:
			setKAutoSw(packet, ax);
			break;
		case CMCALL_KOHO_LIST_COUNT:
			setKohoSw1(packet, ax);
			break;
		case CMCALL_KOHO_SW2:
			setKohoSw2(packet, ax);
			break;
		case CMCALL_ERROR_MESSAGE:
			setErrMesSw(packet, ax);
			break;
		case CMCALL_ERROR_BEEP:
			setErrBeepSw(packet, ax);
			break;
		case CMCALL_AI_GAKU_MODE:
			setCatLearnSw(packet, ax);
			break;
		case CMCALL_GET_ACTIVE_DIC_NO:
			getActDFileNo(packet);
			break;
		case CMCALL_REC:
			setAutoRecMode(packet, ax);
			break;
		case CMCALL_REC_ROMAJI_RULES:
			setAutoRecType1(packet, ax);
			break;
		case CMCALL_REC_KANA_RULES:
			setAutoRecType2(packet, ax);
			break;
		case CMCALL_REC_KUTOUTEN_RULES:
			setAutoRecType3(packet, ax);
			break;
		case CMCALL_CHECK_DIC_SET:
			CheckDicSetValid(packet, ax);
			break;
		default:
			packet->ax = ax;
			break;
		}
	} else if (no < 256) {
		/* Above all the proofreading, the conversion, the candidates. */
		switch (no) {
		case CMCALL_PROOF:
			setProofMode(packet, ax);
			break;
		case CMCALL_PROOF_MARKS:
			setProofCommentMarkStr(packet, ax);
			break;
		case CMCALL_PROOF_JYOSHI:
			setProofJoshiKind(packet, ax);
			break;
		case CMCALL_PROOF_RANUKI:
			setProofRanukiKind(packet, ax);
			break;
		case CMCALL_PROOF_BUNTAI:
			setProofBuntaiKind(packet, ax);
			break;
		case CMCALL_PROOF_SYUSYOKU:
			setProofSyuusyokuKind(packet, ax);
			break;
		case CMCALL_PROOF_UKEMI:
			setProofUkemiKind(packet, ax);
			break;
		case CMCALL_PROOF_COMMENT_POS:
			setProofCommentPosMode(packet, ax);
			break;
		case CMCALL_PROOF_HITEI:
			setProofHiteiKind(packet, ax);
			break;
		case CMCALL_PROOF_INDEX_MARK:
			setProofCommentIndxMarkStr(packet, ax);
			break;
		case CMCALL_PROOF_GOYOU:
			setProofGoyouKind(packet, ax);
			break;
		case CMCALL_PROOF_SYOUHYOU:
			setProofSyouhyouKind(packet, ax);
			break;
		case CMCALL_PROOF_KANA:
			setProofKouseiKanaKind(packet, ax);
			break;
		case CMCALL_PROOF_CHAR_CODE:
			setProofKouseiCharCodeKind(packet, ax);
			break;
		case CMCALL_KUTOUTEN_HENKAN:
			setKutoutenTransMode(packet, ax);
			break;
		case CMCALL_KUTOUTEN_HENKAN_KINDS:
			setKutoutenTransKind(packet, ax);
			break;
		case CMCALL_AGAIN:
			setWideScopeTransMode(packet, ax);
			break;
		case CMCALL_KOUGO_MODE:
			setKougotaiTransMode(packet, ax);
			break;
		case CMCALL_FUKUGO_KIND:
			setFukugougoTransKind(packet, ax);
			break;
		case CMCALL_TEN_KEY_INPUT:
			setTenKeyInputMode(packet, ax);
			break;
		case CMCALL_KANALOCK:
			setAutoKanaLock(packet, ax);
			break;
		case CMCALL_BUNYA:
			setBunmyakuTransMode(packet, ax);
			break;
		case CMCALL_KOMAGIRE_MODE:
			setKomagireTransMode(packet, ax);
			break;
		case CMCALL_KAKKO_HENKAN:
			setKakkoTransMode(packet, ax);
			break;
		case CMCALL_SIJI:
			setSijiSyououMode(packet, ax);
			break;
		case CMCALL_SPACE_RESULT_KINDS:
			setSpaceResultMode(packet, ax);
			break;
		case CMCALL_KOTEI_RESULT_KINDS:
			setKoteiResultMode(packet, ax);
			break;
		case 115:
		case 116:
		case 117:
			/* Known, but there is only an error for them. */
			packet->ax = CMAX_ERROR;
			break;
		case CMCALL_CHAR_RULE:
			setZenkakuCodeRule(packet, ax);
			break;
		case CMCALL_KANALOCK_SUB:
			setAutoKanaLockSub(packet, ax);
			break;
		case CMCALL_KANALOCK_HAN:
			setAutoKanaLockHanMode(packet, ax);
			break;
		case CMCALL_ROMAN_SHIFT_EIJI:
			setRomanShiftAutoEijiMode(packet, ax);
			break;
		case CMCALL_ROMAN_EIJI_READ:
			setRomanEijiReadMode(packet, ax);
			break;
		case CMCALL_SUUJI_TO_HYOKI:
			SusiConvr(packet, ax);
			break;
		case CMCALL_USER_COMMENT:
			setWordCommentMode(packet, ax);
			break;
		case CMCALL_CUSTOM_DATA:
			setATOKCstmdata(packet, ax);
			break;
		case CMCALL_OPEN_PARM:
			setInifileRefrect(packet, ax);
			break;
		case CMCALL_ROMAJI_ONLY:
			setRomaTypeM(packet, ax);
			break;
		case CMCALL_UNITY:
			setZnhnHykMode(packet, ax);
			break;
		case CMCALL_UNITY_TYPE:
			setZnhnHykType(packet, ax);
			break;
		case CMCALL_UNITY_SYMBOLS:
			setZnhnHykKgoStr(packet, ax);
			break;
		case CMCALL_UNITY_EXTRA:
			setZnhnHykExtraflg(packet, ax);
			break;
		case CMCALL_KOHO_ABBREV:
			setKohoAbbrebAddMode(packet, ax);
			break;
		case CMCALL_KOHO_ATO_HENKAN:
			setKohoAthenAddMode(packet, ax);
			break;
		case CMCALL_KOHO_KEY_TOP:
			setKohoKeyrvsAddMode(packet, ax);
			break;
		case CMCALL_KOHO_ZEN_HAN:
			setKohoZnhnAddMode(packet, ax);
			break;
		default:
			packet->ax = ax;
			break;
		}
	} else if (no < 512) {
		/* Above all the conversions of strings, the keys of a function, the words of the user. */
		switch (no) {
		case 257:
		case 258:
		case 272:
		case 273:
		case 274:
			/* Known, but there is only an error for them. */
			packet->ax = CMAX_ERROR;
			break;
		case CMCALL_STR_TO_ZEN:
			StrToZenStrConvert(packet, ax);
			break;
		case CMCALL_STR_TO_HAN:
			StrToHanStrConvert(packet, ax);
			break;
		case CMCALL_READ_TO_ZEN2:
			ReadToZenStrConvert(packet, ax);
			break;
		case CMCALL_READ_TO_HAN:
			ReadToHanStrConvert(packet, ax);
			break;
		case CMCALL_STR_TO_ZEN_HAN:
			StrToZenHanStrConvert(packet, ax);
			break;
		case CMCALL_STR_TO_READ:
			StrToReadConvert(packet, ax);
			break;
		case CMCALL_STR_ATTRIBUTE:
			CheckCodeStr(packet, ax);
			break;
		case CMCALL_STR_TO_CAPS:
			StrToCapsConvert(packet, ax);
			break;
		case CMCALL_VERTICAL:
			setVerticalMode(packet, ax);
			break;
		case CMCALL_AMET:
			setAMETExecType(packet, ax);
			break;
		case CMCALL_GET_FKEY_KEYS:
			GetAAJFromFkey(packet, ax);
			break;
		case CMCALL_GET_FKEY_KEYS_MENU:
			GetMaybeAAJFromFkey(packet, ax);
			break;
		case CMCALL_GET_KANJI_KEYS:
			GetKanjiKeyAllTbl(packet);
			break;
		case CMCALL_IS_FKEY_ENABLED:
			IsEnableStateFkey(packet, ax);
			break;
		case CMCALL_APPEND_WORD:
			TanToroku(packet);
			break;
		case CMCALL_DELETE_WORD:
			TanDelete(packet);
			break;
		case CMCALL_GET_HINSI_NUM:
			getTanHinNum(packet);
			break;
		case CMCALL_GET_HINSI_NAMES:
			getTanHinSet(packet);
			break;
		case CMCALL_APPEND_WORD_W:
			TanTorokuEx(packet, ax);
			break;
		case CMCALL_DELETE_WORD_W:
			TanDeleteEx(packet, ax);
			break;
		default:
			packet->ax = ax;
			break;
		}
	} else if (no < 768) {
		packet->ax = ax; /* InputInt() has those that there are */
	} else if (no < 1024) {
		/* For a client that shows the symbols and the candidates by itself: extMl1 to extMl3. */
		switch (no) {
		case CMCALL_KIGOU_NO:
			SetKigoNoExtMlData(packet, ax);
			break;
		case CMCALL_KIGOU_CODE_NO:
			SetKigoCodeNoExtMlData(packet, ax);
			break;
		case CMCALL_FILE_NO:
			SetFileNoExtMlData(packet, ax);
			break;
		case CMCALL_AMET_NO:
			SetAmetNoExtMlData(packet, ax);
			break;
		case CMCALL_GET_WORD_INFO:
			GetWordInfMlData(packet);
			break;
		case CMCALL_KOHO_NO:
			SetKohoNoExtMlData(packet, ax);
			break;
		case CMCALL_GET_BUNSETU_INFO:
			GetSepClauseInfo(packet);
			break;
		case CMCALL_EXTML_TYPE1:
			SetApExtMlXchgType1(packet, ax);
			break;
		case CMCALL_EXTML_TYPE2:
			SetApExtMlXchgType2(packet, ax);
			break;
		case CMCALL_EXTML_TYPE3:
			SetApExtMlXchgType3(packet, ax);
			break;
		default:
			packet->ax = ax;
			break;
		}
	} else {
		switch (no) {
		case CMCALL_DISABLE_SHARED_MEM:
			DisableSharedMem(packet);
			break;
		case CMCALL_REPORT_16BIT:
			Process16Report(packet);
			break;
		case CMCALL_CURSOR_COLUMN:
			SetCsrData(packet, ax);
			break;
		case CMCALL_JS_APL_ON:
			JSAplOn(packet, ax);
			break;
		case CMCALL_JS_APL_OFF:
			JSAplOff(packet, ax);
			break;
		case CMCALL_GET_FUNCTION_KEYS:
			packet->ptr1 = mapMem->functionKeyNo;
			break;
		default:
			packet->ax = ax;
			break;
		}
	}
}

void CManager::IctPreProc()
{
	return;
}

void CManager::IctAfterProc()
{
	transOn = 1;
	if (status == STATUS_OFF)
		transOn = 0;
	return;
}
