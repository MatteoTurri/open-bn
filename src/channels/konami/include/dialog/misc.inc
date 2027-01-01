// Sounds and hexadecimal numbers

#if defined _dialog_misc_included
	#endinput
#endif
#define _dialog_misc_included

#include <bn>

// A NOTE of an SE element
stock play_note(se_id[], note_id[])
{
	new root = domRoot();
	new se = domFindTag(root, "SE", se_id, 1);
	new note = domFindTag(se, "NOTE", note_id, 1);
	new num[32];
	new volume[32];
	domGetData(note, "num", num, 32);
	domGetData(note, "vol", volume, 32);
	soundSePlay(atoi(num), atoi(volume));
}

stock parse_hex(str[])
{
	new i;
	new letter[1];
	new value;
	new len = strlen(str);

	// Packed, as copy_substring leaves the character
	new digits[16] = {'0' << 24, '1' << 24, '2' << 24, '3' << 24, '4' << 24, '5' << 24, '6' << 24, '7' << 24,
			'8' << 24, '9' << 24, 'a' << 24, 'b' << 24, 'c' << 24, 'd' << 24, 'e' << 24, 'f' << 24};
	new digit;
	while(i < len) {
		copy_substring(letter, 0, str, i, 1, 1);
		for(digit = 0; digit < 16; digit++) {
			if(letter[0] == digits[digit]) { break; }
		}
		value = value + power(16, len - i - 1) * digit;
		i++;
	}
	return value;
}

stock power(base, exponent)
{
	new result = base;
	if(exponent < 0) { // an error
		result = -1;
	} else if(0 == exponent) {
		result = 1;
	}
	while(exponent > 1) {
		result = result * base;
		exponent--;
	}
	return result;
}
