/*
 * The software keyboard.
 */

// Kinds of skbStart: the keyboard it opens on
const SKB_KEYBOARD_DEFAULT = 0;      // hiragana
const SKB_KEYBOARD_HIRAGANA = 1;
const SKB_KEYBOARD_KATAKANA = 2;
const SKB_KEYBOARD_ABC = 3;          // ABC or QWERTY, as in the system settings
const SKB_KEYBOARD_QWERTY = 4;       // the same
const SKB_KEYBOARD_NUMBERS = 5;
const SKB_KEYBOARD_SYMBOLS = 6;
const SKB_KEYBOARD_ALPHANUMERIC = 7; // no kana
// Input modes of skbStart
const SKB_INPUT_DEFAULT = 0;              // unchanged
const SKB_INPUT_DIRECT = 1;               // no conversion
const SKB_INPUT_HIRAGANA = 2;
const SKB_INPUT_KATAKANA = 3;             // full-width
const SKB_INPUT_HALF_KATAKANA = 4;
const SKB_INPUT_ALNUM = 5;                // full-width letters and digits
const SKB_INPUT_HALF_ALNUM = 6;
const SKB_INPUT_HIRAGANA_FIXED = 7;       // from here without kanji
const SKB_INPUT_KATAKANA_FIXED = 8;
const SKB_INPUT_HALF_KATAKANA_FIXED = 9;
const SKB_INPUT_ALNUM_FIXED = 10;
const SKB_INPUT_HALF_ALNUM_FIXED = 11;
// Flags of skbStart; direct QWERTY with exactly 0x13 also disables the width and ABC/QWERTY keys
const SKB_LOCK_KEYBOARD = 0x01;   // no other keyboard
const SKB_LOCK_INPUT_MODE = 0x02; // no other input mode
const SKB_SHOW_KEYBOARD = 0x04;   // even when the system settings hide it
const SKB_KANA_LOCK = 0x08;       // USB keyboard: kana lock on
const SKB_KANA_LOCK_FIXED = 0x10; // and it stays as it is
const SKB_FIXED_INPUT = 0x20;     // no kanji conversion
const SKB_HALF_WIDTH = 0x40;      // only half-width characters
const SKB_FULL_WIDTH = 0x80;      // only full-width characters
// Units of max_length
const SKB_LENGTH_BYTES = 0; // UTF-8
const SKB_LENGTH_CHARS = 1; // UCS-2
// Results of skbSync
const SKB_BUSY = 0;       // open
const SKB_CONFIRMED = 1;  // text in skbGetString
const SKB_CANCELLED = -1;
const SKB_NONE = -2;      // none, or result already read

// Opens the software keyboard on obj until skbSync; chars are the only ones (allow_only) or forbidden
native skbStart(obj, kind, input_mode, flags, length_unit, max_length, const chars[] = "", allow_only);
native skbSync();
native skbGetString(str[], maxlength);

// SKB_CONFIRMED or SKB_CANCELLED
/* @line 71 */
stock wait_skb()
{
	new status;

	for(;;) {
		status = skbSync();
		if(SKB_BUSY != status) { return status; }
		sleep;
	}

	return 0;
}
