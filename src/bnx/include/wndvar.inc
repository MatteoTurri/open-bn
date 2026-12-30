// Window variables, kept as elements of the document

// Returns 0 if there is no such variable
stock get_wnd_var_int(name[], &value)
{
	new vars = domFindTag(domRoot(), "__wndvar__", _, 0);

	if(!vars) { // the window has no variables
		return 0;
	}
	new node = domFindTag(vars, "__wndvar_int__", name, 0);
	if(!node) { // no such variable
		return 0;
	}
	new text[8];
	domGetData(node, "value", text, 8);
	value = atoi(text);
	return 1;
}

stock get_wnd_var_int2(name[], &value)
{
	new vars = domFindTag(domRoot(), "__wndvar__", _, 0);

	if(!vars) { // the window has no variables
		return 0;
	}
	new node = domFindTag(vars, "__wndvar_int__", name, 0);
	if(!node) { // no such variable
		return 0;
	}
	new text[8];
	domGetData(node, "value", text, 8);
	value = atoi(text);
	return 1;
}

stock set_wnd_var_str(name[], value[])
{
	new vars = domFindTag(domRoot(), "__wndvar__", _, 0);

	if(!vars) { // the first variable of the window
		vars = domInsertTag(domFirstChild(domRoot()), "__wndvar__");
	}
	new node = domFindTag(vars, "__wndvar_str__", name, 0);
	if(!node) { // a new one
		node = domAddTag(vars, "__wndvar_str__");
		domSetData(node, "id", name);
	}
	domSetData(node, "value", value);
}
