// The strings of the URLs

#if defined _escape_included
	#endinput
#endif
#define _escape_included

#include "strutil.inc"

// Spaces to +, and to %xx what is not a letter, a digit or one of *-.@_
/* @line 16 */
stock escape_url(src[], dest[], maxlen)
{
	new dest_pos;

	for(new i; src{i}; i++) {

		new piece[2];
		new piece_len;
		new c = src{i};

		if(c == ' ') {

			piece = "+";
			piece_len = 1;

		} else if('a' <= c <= 'z' || 'A' <= c <= 'Z' || '0' <= c <= '9' || c == '*' || c == '-' || c == '.' || c == '@'
				|| c == '_') {

			piece{0} = c;
			piece_len = 1;
		} else {


			snprintf(piece, 2, "%%%02x", src{i}); // %xx
			piece_len = 3;
		}

		copy_substring(dest, dest_pos, piece, 0, -1, maxlen);
		dest_pos = dest_pos + piece_len;
	}

	if(dest_pos < maxlen * 4) {
		dest{dest_pos} = 0;
	}
}
