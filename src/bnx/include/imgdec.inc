// String window variables and the image decoder

stock get_wnd_var_str(name[], value[], maxlen)
{
	new vars = domFindTag(domRoot(), "__wndvar__", _, 0);

	if(!vars) { // the window has no variables
		return 0;
	}
	new node = domFindTag(vars, "__wndvar_str__", name, 0);
	if(!node) { // no such variable
		return 0;
	}
	domGetData(node, "value", value, maxlen);
	return 1;
}

stock get_wnd_var_str2(name[], value[], maxlen)
{
	new vars = domFindTag(domRoot(), "__wndvar__", _, 0);

	if(!vars) { // the window has no variables
		return 0;
	}
	new node = domFindTag(vars, "__wndvar_str__", name, 0);
	if(!node) { // no such variable
		return 0;
	}
	domGetData(node, "value", value, maxlen);
	return 1;
}

stock start_image_decode2(url[])
{
	return imgDecStart(url, 0, 0, -1, 100, 0); // the size and the format of the file
}

stock poll_image_decode()
{
	return imgDecSync();
}

stock finish_image_decode()
{
	return wait_image_decode();
}
