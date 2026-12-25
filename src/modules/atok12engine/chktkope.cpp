/*
 * CManager: the letters with an accent and the phonetic signs of the half-width mode. An accent is typed first
 * (CManager::tkState) and waits for its letter.
 */

#include "consthin.h"
#include "cmanager.h"
#include "kana.h"

/* A phonetic sign, by its number in the font of the signs. */
#define TKCODE_SIGN 0x8000

/* The codes of the signs that take an accent, and two that are letters of UCS-2 too. */
#define TKCODE_SIGN_BB (TKCODE_SIGN | 0xBB)
#define TKCODE_SIGN_A4 (TKCODE_SIGN | 0xA4)
#define TKCODE_SIGN_B4 (TKCODE_SIGN | 0xB4)
#define TKCODE_SIGN_A7 (TKCODE_SIGN | 0xA7)
#define TKCODE_SIGN_AB (TKCODE_SIGN | 0xAB)
#define TKCODE_SIGN_B0 (TKCODE_SIGN | 0xB0)
#define TKCODE_SIGN_OE (TKCODE_SIGN | 0x9C)
#define TKCODE_SIGN_OE_CAPITAL (TKCODE_SIGN | 0x8C)

#define UCS2_AE 0x00E6
#define UCS2_OE_CAPITAL 0x0152
#define UCS2_OE 0x0153

/* The bits of CManager::key: a character that is not a control code has one of these. */
#define KEY_PRINTABLE 0x00E0
/* All those of KEYCODE_*, but for the shift key. */
#define KEY_MODIFIERS (0xFF00 & ~KEYCODE_SHIFT)

/*
 * Whether the key is for GetTKcode(): an accent, a sign, a character, or any key while an accent waits. The ten-key pad
 * is not, nor are the characters while the accents are switched off.
 */
int CManager::ChkTKOpe()
{
	if ((key & KEYCODE_MASK) == VKEY_ACCENT || (key & KEYCODE_MASK) == VKEY_ACCENT_2)
		return 1;
	if ((key & KEYCODE_SIGN) == KEYCODE_SIGN)
		return 1;
	if (tkState & TKSTATE_THROUGH && key & KEY_PRINTABLE)
		return 0;
	if (key & KEYCODE_TENKEY)
		return 0;
	if (key & KEY_PRINTABLE && !(key & KEY_MODIFIERS))
		return 1;
	if (tkState && tkState <= TKSTATE_UMLAUT)
		return 1;
	return 0;
}

/* Returns the character that the key gives, with the accent that waits, or 0 if it gives none: tkState can change. */
int CManager::GetTKcode()
{
	unsigned short code = 0;

	if ((key & KEYCODE_MASK) == VKEY_ACCENT || (key & KEYCODE_MASK) == VKEY_ACCENT_2) {
		if (key & KEYCODE_CONTROL) {
			tkState ^= TKSTATE_THROUGH;
			tkState &= TKSTATE_THROUGH;
		} else if (key & KEYCODE_SHIFT) {
			if (hanMode == HANMODE_FRENCH) {
				if (tkState == TKSTATE_CIRCUMFLEX)
					tkState = TKSTATE_UMLAUT;
				else if (tkState == TKSTATE_UMLAUT)
					tkState = TKSTATE_NONE;
				else
					tkState = TKSTATE_CIRCUMFLEX;
			}
		} else if (hanMode == HANMODE_GERMAN) {
			if (tkState == TKSTATE_UMLAUT)
				tkState = TKSTATE_NONE;
			else
				tkState = TKSTATE_UMLAUT;
		} else {
			if (tkState == TKSTATE_ACUTE)
				tkState = TKSTATE_GRAVE;
			else if (tkState == TKSTATE_GRAVE)
				tkState = TKSTATE_NONE;
			else
				tkState = TKSTATE_ACUTE;
		}
		return 0;
	}
	if (tkState & TKSTATE_THROUGH)
		return 0;

	if ((key & KEYCODE_SIGN) == KEYCODE_SIGN) {
		unsigned char c = key;

		if (c <= TKSTATE_UMLAUT)
			code = c;
		else
			code = c | TKCODE_SIGN;
		if (code == TKCODE_SIGN_OE)
			code = UCS2_OE;
		else if (code == TKCODE_SIGN_OE_CAPITAL)
			code = UCS2_OE_CAPITAL;
	} else if (key & KEY_MODIFIERS) {
		tkState &= TKSTATE_THROUGH;
		return 0;
	} else {
		code = key & 0xFF;
	}

	if (tkState) {
		if (code == 'a')
			code = mapMem->tuduri[TUDURI_A][tkState - 1] + SMALL_LETTER;
		else if (code == 'A')
			code = mapMem->tuduri[TUDURI_A][tkState - 1];
		else if (code == 'i')
			code = mapMem->tuduri[TUDURI_I][tkState - 1] + SMALL_LETTER;
		else if (code == 'I')
			code = mapMem->tuduri[TUDURI_I][tkState - 1];
		else if (code == 'u')
			code = mapMem->tuduri[TUDURI_U][tkState - 1] + SMALL_LETTER;
		else if (code == 'U')
			code = mapMem->tuduri[TUDURI_U][tkState - 1];
		else if (code == 'e')
			code = mapMem->tuduri[TUDURI_E][tkState - 1] + SMALL_LETTER;
		else if (code == 'E')
			code = mapMem->tuduri[TUDURI_E][tkState - 1];
		else if (code == 'o')
			code = mapMem->tuduri[TUDURI_O][tkState - 1] + SMALL_LETTER;
		else if (code == 'O')
			code = mapMem->tuduri[TUDURI_O][tkState - 1];
		else if (hanMode == HANMODE_PHONETIC) {
			if (code == UCS2_AE)
				code = mapMem->tuduri[TUDURI_AE][tkState - 1];
			else if (code == TKCODE_SIGN_BB)
				code = mapMem->tuduri[TUDURI_SIGN_BB][tkState - 1];
			else if (code == TKCODE_SIGN_A4)
				code = mapMem->tuduri[TUDURI_SIGN_A4][tkState - 1];
			else if (code == TKCODE_SIGN_B4)
				code = mapMem->tuduri[TUDURI_SIGN_B4][tkState - 1];
			else if (code == TKCODE_SIGN_A7)
				code = mapMem->tuduri[TUDURI_SIGN_A7][tkState - 1];
			else if (code == TKCODE_SIGN_AB)
				code = mapMem->tuduri[TUDURI_SIGN_AB][tkState - 1];
			else if (code == TKCODE_SIGN_B0)
				code = mapMem->tuduri[TUDURI_SIGN_B0][tkState - 1];
		}
	}

	if (code && code <= TKSTATE_UMLAUT) {
		if (tkState == code)
			tkState = TKSTATE_NONE;
		else
			tkState = code;
		code = 0;
	} else {
		tkState = TKSTATE_NONE;
		if (code < ' ')
			code = 0;
	}
	if (code & TKCODE_SIGN) {
		signOn = 1;
		code &= ~TKCODE_SIGN;
	}
	return code;
}

void CManager::TKInit(unsigned short mode)
{}
