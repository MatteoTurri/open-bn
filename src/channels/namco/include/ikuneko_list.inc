// Lists of lines that scroll, which the scripts do not have, and the texts of the pages

#if defined _ikuneko_list_included
	#endinput
#endif
#define _ikuneko_list_included

const LIST_MAX = 4;
const LINE_MAX = 15;
const LINE_HEIGHT = 16;

new g_spare[1]; // not read
new g_list_lines[LIST_MAX]; // cell of its first line
new g_list_x[LIST_MAX]; // always 0, as the next
new g_list_y[LIST_MAX];
new g_list_rows[LIST_MAX]; // lines that are seen, always 0
new g_list_top[LIST_MAX]; // number of the first line, not read
new g_list_scroll[LIST_MAX]; // pixels done, below 0 to go back; 0 when it is still
new g_list_tag[LIST_MAX]; // not read
new g_line_label[LINE_MAX]; // of cell n at n - 1, always 0
new g_line_links[LINE_MAX + 1];

stock init_spare()
{
	new i;
	for(i = 0; i < 1; i++) {
		g_spare[i] = -1;
	}
}

stock init_lists()
{
	new i;
	for(i = 0; i < LIST_MAX; i++) {
		g_list_lines[i] = LINK_END;
		g_list_tag[i] = 0;
	}
	for(i = 0; i < LINE_MAX; i++) {
		g_line_label[i] = 0;
	}
	init_links(g_line_links, LINE_MAX + 1);
}

stock update_lists()
{
	new i, line, row;
	for(i = 0; i < LIST_MAX; i++) {
		if(g_list_lines[i] == LINK_END || 0 == g_list_scroll[i]) continue;
		if(g_list_scroll[i] > 0) {
			row = 0;
			for(line = g_list_lines[i]; LINK_END != line; line = next_link(line, g_line_links)) {
				SetPos(g_line_label[line - 1], float(g_list_x[i]),
						float(g_list_y[i] + row * LINE_HEIGHT - g_list_scroll[i] + 15), 0.0, 0);
				if(0 == row) {
					SetColor(g_line_label[line - 1], 0.0, 0.0, 0.0, 1.0 - float(g_list_scroll[i]) / LINE_HEIGHT);
				} else if(row >= g_list_rows[i]) {
					SetColor(g_line_label[line - 1], 0.0, 0.0, 0.0, float(g_list_scroll[i]) / LINE_HEIGHT);
				}
				row++;
			}
			g_list_scroll[i]++;
			if(g_list_scroll[i] > LINE_HEIGHT) {
				line = g_list_lines[i];
				remove_link(g_list_lines[i], line, g_line_links);
				add_link_last(g_list_lines[i], line, g_line_links);
				g_list_top[i]++;
				g_list_scroll[i] = 0;
			}
		} else {
			row = 0;
			for(line = g_list_lines[i]; LINK_END != line; line = next_link(line, g_line_links)) {
				SetPos(g_line_label[line - 1], float(g_list_x[i]),
						float(g_list_y[i] + (row - 1) * LINE_HEIGHT - g_list_scroll[i] + 15), 0.0, 0);
				if(0 == row) {
					SetColor(g_line_label[line - 1], 0.0, 0.0, 0.0, float(-g_list_scroll[i]) / LINE_HEIGHT);
				} else if(row >= g_list_rows[i]) {
					SetColor(g_line_label[line - 1], 0.0, 0.0, 0.0, 1.0 - float(-g_list_scroll[i]) / LINE_HEIGHT);
				}
				row++;
			}
			g_list_scroll[i]--;
			if(g_list_scroll[i] < -LINE_HEIGHT) {
				g_list_top[i]--;
				g_list_scroll[i] = 0;
			}
		}
	}
}

stock create_label(&label, parent, text[], size, x, y, color, order, halign, valign)
{
	label = CreateLabel(parent);
	SetOptionS(label, TAG("UTF8"), text);
	SetOptionI(label, TAG("FSIZ"), size);
	SetOptionI(label, TAG("HALN"), halign);
	SetOptionI(label, TAG("VALN"), valign);
	SetColor(label, float(color >>> 16 & 255) / 255.0, float(color >>> 8 & 255) / 255.0, float(color & 255) / 255.0,
			float(color >>> 24 & 255) / 255.0);
	SetPos(label, float(x), float(y), 0.0, 0);
	SetOptionF(label, TAG("ZOFS"), 1000.0 * order);
}
