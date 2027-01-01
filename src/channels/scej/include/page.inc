// What a page of the channel reads from its elements

#if defined _page_included
	#endinput
#endif
#define _page_included

// The window behind the page, unless it is there already
/* @line 17 */
stock load_bg(element)
{
	new name[64];
	new url[64];
	new ok;

	ok = domGetData(element, "name", name, 64);
	if(!ok) {
		printf("ERROR: load_bg() failed\n");
		return;
	}
	ok = domGetData(element, "href", url, 64);
	if(!ok) {
		printf("ERROR: load_bg() failed\n");
		return;
	}

	new force[1];
	new loaded_name[256];
	if(!domGetData(element, "force", force, 1) && wndGetName(WND_BG, loaded_name, 256) &&
			0 == strcmp(loaded_name, name)) {
		// Already there

		return;
	}
	printf("load bg: %s (name=%s)\n", url, name);

	xmlLoadStart(url, name, "", XMLLOAD_BG);
	wait_xml_load();
}

// "1,2,3"
/* @line 53 */
stock read_numbers(text[], values[], count)
{
	new number[64];
	new pos;
	new length;
	new last;
	new index;

	for(;;) {
		if(0 == text{pos}) {
			last = 1;
		}
		if(text{pos} == ',' || last) {
			number{length} = 0;
			values[index] = atoi(number);
			length = 0;

			if(++index == count) { break; }
			if(last) { break; }
		} else {
			number{length} = text{pos};
			length++;
		}
		pos++;
	}
}
