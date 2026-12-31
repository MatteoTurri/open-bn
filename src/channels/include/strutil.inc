// Parts of packed strings

#if defined _substring_included
	#endinput
#endif
#define _substring_included

// Index of sub in str, or -1
/* @line 14 */
stock find_substring(str[], sub[], start)
{
	new len = strlen(str);
	new sub_len = strlen(sub);
	for(new i = start; i < len; i++)
	{
		for(new j; j < sub_len; j++)
		{
			if(str{i + j} != sub{j})
			{
				break;
			}
			else if(j == sub_len - 1) // all of it
			{
				return i;
			}
		}
	}

	return -1;
}

// Index of the first one of chars in str, or -1
/* @line 36 */
stock find_any_char(str[], chars[], start)
{
	new len = strlen(str);
	new count = strlen(chars);
	for(new i = start; i < len; i++)
	{
		for(new j; j < count; j++)
		{
			if(str{i} == chars{j}) {
				return i; }
		}
	}
	return -1;
}

// Copies count characters, -1 for the rest
/* @line 7:120 8:108 */
stock copy_substring(dest[], dest_pos, src[], src_pos, count, maxlen)
{
	new src_len = strlen(src);

	// What there is, and what fits: maxlen is in cells
	if(count == -1) count = src_len - src_pos;

	if(count + src_pos > src_len) count = src_len - src_pos;
	if(count + dest_pos > maxlen * 4 - 1) count = maxlen * 4 - 1 - dest_pos;

	for(new i; i < count; i++) dest{dest_pos + i} = src{src_pos + i};
	// Zeros to the end of the cell
	new pad = 4 - (dest_pos + count) % 4;
	for(new i; i < pad; i++) dest{dest_pos + count + i} = 0;
}

// Replaces every from with to
/* @line 8:124 */
stock replace_all(dest[], src[], from[], to[], maxlen)
{
	new count; // never counted: the result is always 0
	new from_len = strlen(from);
	new to_len = strlen(to);

	new src_pos;
	new dest_pos;
	for(;;)
	{
		new found = find_substring(src, from, src_pos);
		if(found < 0) // no more
		{
			copy_substring(dest, dest_pos, src, src_pos, -1, maxlen);
			return count;
		}

		// What is before it, then to
		copy_substring(dest, dest_pos, src, src_pos, found - src_pos, maxlen);
		dest_pos = dest_pos + (found - src_pos);

		append_string(dest, to, maxlen);

		dest_pos = dest_pos + to_len;
		src_pos = found + from_len;
	}


	return 0;
}
