// Strings, the focus, a caption, the dialog, the guide links, the disc type and memory card information

new Float:g_screen_width3;
new Float:g_screen_height3;
new Float:g_screen_depth3;
stock get_screen_size3(&Float:screen_w, &Float:screen_h)
{
	GetScreen(Camera(0), g_screen_width3, g_screen_height3, g_screen_depth3);
	screen_w = g_screen_width3;
	screen_h = g_screen_height3;
}

// The last sub in str, ignoring case, or -1
stock find_last_nocase(str[], sub[])
{
	new len = strlen(str);
	new sub_len = strlen(sub);
	new skip;
	new j;
	new matched;

	while(skip < len) { // skip counts from the end
		while(skip < len) { // to the last character of sub
			if(toupper(str{len - 1 - skip}) == toupper(sub{sub_len - 1})) {
				break;
			}
			skip++;
		}

		if(skip >= len) {
			return -1;
		}
		matched = 1;
		j = 0;
		while(skip + j < len && j < sub_len && matched) {
			if(toupper(str{len - 1 - skip - j}) != toupper(sub{sub_len - 1 - j})) {
				matched = 0;
				skip++;
				break;
			}
			j++;
		}

		if(matched) {
			return len - skip - j;
		}
	}

	return -1;
}

new Float:g_screen_width4;
new Float:g_screen_height4;
new Float:g_screen_depth4;
stock get_screen_size4(&Float:screen_w, &Float:screen_h)
{
	GetScreen(Camera(0), g_screen_width4, g_screen_height4, g_screen_depth4);
	screen_w = g_screen_width4;
	screen_h = g_screen_height4;
}

// Puts no terminator: dest must hold zeros
stock copy_tail(dest[], src[], start, maxlen)
{
	new i;
	new max_chars;
	new count = strlen(src) - start;
	max_chars = maxlen * 4;
	for(i = 0; i < count && i < max_chars; i++) {
		dest{i} = src{i + start};
	}
	return;
}

// From the last dot on, without a terminator
stock get_extension(dest[], path[], maxlen)
{
	new count;
	new i;
	new max_chars;
	new dot = find_last_nocase(path, "."); // NOTE: bug: -1 without a dot: copies from the byte before path

	count = strlen(path) - dot;
	max_chars = maxlen * 4;
	for(i = 0; i < count && i < max_chars; i++) {
		dest{i} = path{i + dot};
	}
	return;
}

// Doubles the single quotes; returns -1 if dest is full
stock escape_quotes(dest[], src[], maxlen)
{
	new len = strlen(src);
	new max_chars = maxlen * 4 - 2;
	new out;

	for(new i; i < len && out < max_chars; i++) {
		if(src{i} == '\'') {
			dest{out++} = '\'';
			dest{out++} = '\'';
		} else {
			dest{out++} = src{i};
		}
	}

	dest{out++} = 0;
	if(out >= max_chars) {
		return -1;
	}
	return 0;
}

// Puts the digit 0 in the place of each single quote
stock replace_quotes(text[])
{
	new len = strlen(text);

	for(new i; i < len; i++) {
		if(text{i} == '\'') {
			text{i} = '0';
		}
	}
	return;
}

stock ends_with_nocase(str[], suffix[])
{
	new len = strlen(str);
	new suffix_len = strlen(suffix);

	for(new i; i < suffix_len; i++) {
		if(toupper(str{len - 1 - i}) != toupper(suffix{suffix_len - 1 - i})) {
			return 0;
		}
	}
	return 1;
}

stock set_focus(obj, target, z_offset, Float:sharp, Float:extra_w, Float:extra_h, Float:move_time, smoothing, blinking)
{
	if(!obj) {
		return;
	}
	SetPubVar(obj, "focused", target);
	SetPubVar(obj, "class", TAG("")); // no class
	SetPubVar(obj, "zoffs", z_offset);
	SetPubVar(obj, "sharpness", sharp);
	SetPubVar(obj, "offs_width", extra_w);
	SetPubVar(obj, "offs_height", extra_h);
	SetPubVar(obj, "move_time", move_time);
	SetPubVar(obj, "smooth", smoothing);
	SetPubVar(obj, "blink", blinking);
}

stock create_button_label(parent, Float:x, Float:y)
{
	new label = CreateLabel(parent);

	SetPos(label, x, y, 0.0, 0);
	SetOptionI(label, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(label, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(label, TAG("FSIZ"), 15);
	SetOptionI(label, TAG("AP64"), 1 * 64); // pitch of ASCII
	SetOptionI(label, TAG("KP64"), 1 * 64); // pitch of kanji
	SetOptionI(label, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(label, TAG("ZOFS"), 2.0);
	return label;
}

new g_caption_index; // the pair of the next caption
#if !defined g_caption_labels
new g_caption_labels[2][2]; // two pairs of lines, shown in turn
#endif
#if !defined g_caption_x
new Float:g_caption_x;
#endif
#if !defined g_caption_y
new Float:g_caption_y;
#endif
stock show_caption(line1[] = "", line2[] = "", Float:target_a, Float:duration, Float:delay)
{
	new incoming = g_caption_index;

	g_caption_index = ++g_caption_index & 1;
	new outgoing = g_caption_index;
	SetOptionS(g_caption_labels[incoming][0], TAG("UTF8"), line1);
	SetOptionS(g_caption_labels[incoming][1], TAG("UTF8"), line2);
	if(strlen(line2) > 0) { // two lines, one above the other
		SetPos(g_caption_labels[incoming][0], g_caption_x, g_caption_y - 12.0, 0.0, 0);
		SetPos(g_caption_labels[incoming][1], g_caption_x, 12.0 + g_caption_y, 0.0, 0);
	} else {
		SetPos(g_caption_labels[incoming][0], g_caption_x, g_caption_y, 0.0, 0);
		SetPos(g_caption_labels[incoming][1], g_caption_x, g_caption_y, 0.0, 0);
	}
	AnimColor(g_caption_labels[incoming][0], 0.7843, 0.7843, 0.7843, target_a, duration, delay, ANIM_FUNC_LINEAR);
	AnimColor(g_caption_labels[incoming][1], 0.7843, 0.7843, 0.7843, target_a, duration, delay, ANIM_FUNC_LINEAR);
	AnimColor(g_caption_labels[outgoing][0], 0.7843, 0.7843, 0.7843, 0.0, 0.5 * duration, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_caption_labels[outgoing][1], 0.7843, 0.7843, 0.7843, 0.0, 0.5 * duration, 0.0, ANIM_FUNC_LINEAR);
}

stock open_dialog(args[])
{
	new screen_w;
	new screen_h;
	new screen_d;

	wndGetScreen(WND_SELF, screen_w, screen_h, screen_d);
	new dialog = CreateNull(Disp2D(0));
	SetPos(dialog, 0.5 * float(screen_w), 0.5 * float(screen_h), 0.0, 0); // the middle of the screen
	AttachScript(dialog, _, "dialog", args);
	SetPubVar(dialog, "manager", Self());
	return dialog;
}

// Units of get_size_units, in the order of their TEXT formats
const SIZE_MB_THOUSANDS = 1; // "%d,%03d MB"
const SIZE_MB = 2;           // not given by get_size_units
const SIZE_KB_THOUSANDS = 3;
const SIZE_KB = 4;

// Splits a size in bytes into SIZE_*, a whole part and a fraction
stock get_size_units(bytes, &unit, &whole, &fraction)
{
	new count;

	printf(".............size = %d\n", bytes);
	unit = 0;
	whole = 0;
	fraction = 0;
	count = bytes / 1048576000; // 1000 MB
	if(count > 0) {
		unit = SIZE_MB_THOUSANDS;
		whole = count;
		fraction = (bytes - count * 1048576000) / 1048576;
		return;
	}

	count = bytes / 1024000; // 1000 KB
	if(count > 0) {
		unit = SIZE_KB_THOUSANDS;
		whole = count;
		fraction = (bytes - count * 1024000) / 1024;
		return;
	}

	unit = SIZE_KB;
	whole = bytes / 1024;
	return;
}

new g_guide_links[54][64]; // not read

// The pages of the guide, by link number
stock init_guide_links()
{
	g_guide_links[1] = "ln_bnguide";
	g_guide_links[2] = "ln_back";
	g_guide_links[3] = "ln_whatsnew";
	g_guide_links[4] = "ln_guide";
	g_guide_links[5] = "ln_guide_beforeuse";
	g_guide_links[6] = "ln_guide_aboutfee";
	g_guide_links[7] = "ln_guide_aboutcertify";
	g_guide_links[8] = "ln_guide_aboutguide";
	g_guide_links[9] = "ln_guide_whatcan";
	g_guide_links[10] = "ln_guide_whatcan_guide";
	g_guide_links[11] = "ln_guide_whatcan_channel";
	g_guide_links[12] = "ln_guide_whatcan_isp";
	g_guide_links[13] = "ln_guide_whatcan_internet";
	g_guide_links[14] = "ln_guide_whatcan_setting";
	g_guide_links[15] = "ln_guide_operate";
	g_guide_links[19] = "ln_guide_navim";
	g_guide_links[20] = "ln_guide_operationm";
	g_guide_links[16] = "ln_guide_operationm_controler";
	g_guide_links[17] = "ln_guide_operationm_screenkey";
	g_guide_links[18] = "ln_guide_operationm_usbkey";
	g_guide_links[21] = "ln_guide_gamech";
	g_guide_links[22] = "ln_guide_gamech_play";
	g_guide_links[23] = "ln_guide_gamech_end";
	g_guide_links[24] = "ln_guide_gamech_delete";
	g_guide_links[25] = "ln_guide_musicch";
	g_guide_links[26] = "ln_guide_musicch_2";
	g_guide_links[27] = "ln_guide_musicch_record";
	g_guide_links[28] = "ln_guide_musicch_play";
	g_guide_links[29] = "ln_guide_musicch_info";
	g_guide_links[30] = "ln_guide_musicch_edit";
	g_guide_links[31] = "ln_guide_photoch";
	g_guide_links[32] = "ln_guide_photoch_save";
	g_guide_links[33] = "ln_guide_photoch_show";
	g_guide_links[34] = "ln_guide_photoch_info";
	g_guide_links[35] = "ln_guide_photoch_edit";
	g_guide_links[36] = "ln_guide_moviech";
	g_guide_links[37] = "ln_guide_moviech_play";
	g_guide_links[38] = "ln_guide_moviech_info";
	g_guide_links[39] = "ln_guide_setting";
	g_guide_links[40] = "ln_guide_setting_operateinfo";
	g_guide_links[41] = "ln_guide_setting_setting";
	g_guide_links[42] = "ln_guide_setting_netinfo";
	g_guide_links[43] = "ln_guide_setting_datainfo";
	g_guide_links[44] = "ln_support";
	g_guide_links[45] = "ln_support_faq";
	g_guide_links[46] = "ln_support_faq_a";
	g_guide_links[47] = "ln_support_map";
	g_guide_links[48] = "ln_support_map_a";
	g_guide_links[49] = "ln_support_term";
	g_guide_links[50] = "ln_support_term_a";
	g_guide_links[51] = "ln_support_question";
	g_guide_links[52] = "ln_support_question_a";
	g_guide_links[53] = "ln_readme";
}

stock get_cdvd_type()
{
	new type = GetSystemParam(SYS_CDVD_TYPE);

	switch(type) {
		case CDVD_NO_DISC: {
			return type;
		}
		case CDVD_DETECTING: {
			return type;
		}
		case CDVD_DETECTING_CD: {
			return CDVD_DETECTING; // not yet known, as the other CD and DVD ones
		}
		case CDVD_DETECTING_DVD: {
			return CDVD_DETECTING;
		}
		case CDVD_DETECTING_DVD_DL: {
			return CDVD_DETECTING;
		}
		case CDVD_PS1_CD: {
			return type;
		}
		case CDVD_PS1_CDDA: {
			return type;
		}
		case CDVD_PS2_CD: {
			return type;
		}
		case CDVD_PS2_CDDA: {
			return type;
		}
		case CDVD_PS2_DVD: {
			return type;
		}
	}

	return CDVD_ILLEGAL; // audio, DVD-Video and any other
}

new Float:g_screen_width5;
new Float:g_screen_height5;
new Float:g_screen_depth5;
stock get_screen_size5(&Float:screen_w, &Float:screen_h)
{
	GetScreen(Camera(0), g_screen_width5, g_screen_height5, g_screen_depth5);
	screen_w = g_screen_width5;
	screen_h = g_screen_height5;
}

stock has_extension(name[], ext[])
{
	new len = strlen(name);
	new ext_len = strlen(ext);

	for(new i; i < ext_len; i++) {
		if(toupper(name{len - 1 - i}) != toupper(ext{ext_len - 1 - i})) {
			return 0;
		}
	}
	if('.' != toupper(name{len - 1 - ext_len})) { // and the dot before it
		return 0;
	}
	return 1;
}

// Card types and status of get_card_info
const MC_TYPE_PS1 = 1;
const MC_TYPE_PS2 = 2;
const MC_TYPE_PDA = 3;             // a PocketStation
const MC_CHANGED = -1;             // another card, formatted
const MC_CHANGED_UNFORMATTED = -2; // another card, not formatted

stock get_card_info(port, slot, &type, &free_blocks, &formatted, &status)
{
	new ret = svdatGetMCInfo(port, slot, type, free_blocks, formatted, status);
	if(ret < 0) {
		return ret;
	}
	return 0;
}
