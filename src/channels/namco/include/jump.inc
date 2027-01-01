// The links of the page, and the days when something is seen

#if defined _jump_included
	#endinput
#endif
#define _jump_included

// The page of a LINK element
/* @line 77 */
stock open_link(node)
{
	new href[256];
	new arg[256];

	if(domGetData(node, "href", href, 256)) {
		if(domGetData(node, "arg", arg, 256)) {
			xmlLoadStart(href, _, arg, XMLLOAD_MAIN);
		} else {
			xmlLoadStart(href, _, _, XMLLOAD_MAIN);
		}
		wait_xml_load();
	}
}

// Today is between "dateFrom" and "dateTo", as YYYYMMDD
/* @line 96 */
stock is_in_period(node)
{
	new year, month, day;
	new today[3];
	new from[3];
	new to[3];


	date(year, month, day);
	sprintf(today, "%04d%02d%02d", year, month, day);

	domGetData(node, "dateFrom", from, 3);
	domGetData(node, "dateTo", to, 3);
	// Both days too
	if((0 == strcmp(today, from) || 0 == strcmp(today, to)) || (strcmp(today, from) == 1 && strcmp(today, to) == -1))
	{
		return 1;
	}
	return 0;
}
