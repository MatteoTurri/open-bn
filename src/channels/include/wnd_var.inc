// Variables of the page, kept in its elements: every script of the window can read them

#if defined _wnd_var_included
	#endinput
#endif
#define _wnd_var_included

#include "strutil.inc"

/* @line 19 */
stock set_wnd_var_int(name[], value)
{
	new vars = domFindTag(domRoot(), "__wndvar__", _, 0);
	if(!vars)
	{
		vars = domInsertTag(domFirstChild(domRoot()), "__wndvar__");
	}


	new node = domFindTag(vars, "__wndvar_int__", name, 0);

	if(!node)
	{
		node = domAddTag(vars, "__wndvar_int__");
		domSetData(node, "id", name);
	}

	new text[8];
	sprintf(text, "%d", value);
	domSetData(node, "value", text);
}

// 0 when there is no such variable
/* @line 43 */
stock get_wnd_var_int(name[], &value)
{
	new vars = domFindTag(domRoot(), "__wndvar__", _, 0);
	if(!vars) { return 0; }

	new node = domFindTag(vars, "__wndvar_int__", name, 0);
	if(!node) { return 0; }

	new text[8];
	domGetData(node, "value", text, 8);
	value = atoi(text);

	return 1;
}
