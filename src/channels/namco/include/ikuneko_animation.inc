// Animations written in the page: frames that change the parts of a figure. Nothing starts one here

#if defined _ikuneko_animation_included
	#endinput
#endif
#define _ikuneko_animation_included

const SHEET_MAX = 4;
const ANIMATION_MAX = 16;
const PART_MAX = 31;

// The images, and the elements with their cells
new g_sheet_tag[SHEET_MAX]; // always 0, as the next: no script loads them
new g_sheet_texture[SHEET_MAX];

// The animations
new g_animation_next; // the first to look at in the next frame
new g_animation_parts[ANIMATION_MAX]; // cell of its first part
new g_animation_slot[ANIMATION_MAX]; // -1 when it is free
new g_animation_parent[ANIMATION_MAX]; // always 0, as the next four: no script starts one
new g_animation_sheet[ANIMATION_MAX];
new g_animation_x[ANIMATION_MAX];
new g_animation_y[ANIMATION_MAX];
new g_animation_tag[ANIMATION_MAX];
new g_animation_frame[ANIMATION_MAX]; // element of the frame
new g_animation_wait[ANIMATION_MAX]; // frames to go

// Their parts; those of cell n are at n - 1
new g_part_links[PART_MAX + 1];
new g_part_id[PART_MAX][4];
new g_part_cell[PART_MAX]; // element of the cell of the image
new g_part_object[PART_MAX];

stock init_animations()
{
	new i;
	for(i = 0; i < SHEET_MAX; i++) {
		g_sheet_tag[i] = 0;
	}
	for(i = 0; i < ANIMATION_MAX; i++) {
		g_animation_slot[i] = -1;
	}
	g_animation_next = 0;
	init_links(g_part_links, PART_MAX + 1);
	for(i = 0; i < PART_MAX; i++) {
		g_part_object[i] = -1;
	}
}

stock find_part(first, id[])
{
	new part;
	for(part = first; LINK_END != part; part = next_link(part, g_part_links)) {
		if(0 == strcmp(id, g_part_id[part - 1])) break;
	}
	return part;
}

stock find_cell(&cell, sheet, id[])
{
	new cell_id[4];
	cell = 0;
	while(find_tag(g_sheet_tag[sheet], cell, "cell") == 1) {
		get_tag_data(cell_id, cell, "id", 4);
		if(0 == strcmp(cell_id, id)) return 1;
	}
	return 0;
}

stock get_cell(&w, &h, &center_x, &center_y, &u, &v, cell)
{
	new value[4];
	w = get_tag_data(value, cell, "width", 4) == 1 ? atoi(value) : 0;
	h = get_tag_data(value, cell, "height", 4) == 1 ? atoi(value) : 0;
	center_x = get_tag_data(value, cell, "ox", 4) == 1 ? atoi(value) : 0;
	center_y = get_tag_data(value, cell, "oy", 4) == 1 ? atoi(value) : 0;
	u = get_tag_data(value, cell, "u", 4) == 1 ? atoi(value) : 0;
	v = get_tag_data(value, cell, "v", 4) == 1 ? atoi(value) : 0;
}

stock place_parts(first)
{
	new part;
	for(part = first; LINK_END != part; part = next_link(part, g_part_links)) {
		place_object(g_part_object[part - 1]);
	}
}

// One step a frame, whatever is due
stock update_animations()
{
	new done, i, late, n;
	done = 0;
	i = g_animation_next;
	for(n = 0; n < ANIMATION_MAX; n++) {
		if(-1 != g_animation_slot[i] && 0 != g_animation_tag[i] &&
				is_texture_ready(g_sheet_texture[g_animation_sheet[i]]) == 1 &&
				(late = --g_animation_wait[i]) <= 0) {
			if(0 == done) {
				step_animation(i);
				g_animation_wait[i] += late;
				done = 1;
				g_animation_next = (i + 1) % ANIMATION_MAX;
			}
		}
		i = (i + 1) % ANIMATION_MAX;
	}
}

stock step_animation(animation)
{
	new tag, label, name[4], id[4], cell[4], value[4], value2[4], slot, x, y, angle, scale, alpha;
	new order, part, w, h, center_x, center_y, u, v, n;
	if(0 == find_tag(g_animation_tag[animation], g_animation_frame[animation], "frame")) {
		g_animation_tag[animation] = 0;
		return;
		printf("done\n"); // never reached
	}
	label = 0;
	tag = 0;
	slot = g_animation_slot[animation];

	// What the frame says
	while(next_tag(name, g_animation_frame[animation], tag, 4) == 1) {
		if(0 == strcmp(name, "put")) {
			get_tag_data(id, tag, "id", 4);
			get_tag_data(cell, tag, "cell", 4);
			x = get_tag_data(value, tag, "x", 4) == 1 ? atoi(value) : 0;
			y = get_tag_data(value, tag, "y", 4) == 1 ? atoi(value) : 0;
			angle = get_tag_data(value, tag, "rot", 4) == 1 ? atoi(value) : 0;
			scale = get_tag_data(value, tag, "scale", 4) == 1 ? atoi(value) : -1;
			alpha = get_tag_data(value, tag, "alpha", 4) == 1 ? atoi(value) : 100;
			order = get_tag_data(value, tag, "sort", 4) == 1 ? atoi(value) : 0;
			if((part = find_part(g_animation_parts[slot], id)) == LINK_END) {
				part = take_link(g_part_links);
				add_link_first(g_animation_parts[slot], part, g_part_links);
			}
			n = part - 1;
			copy_string(g_part_id[n], id, 4);
			if(0 == find_cell(g_part_cell[n], g_animation_sheet[slot], cell)) {
				printf("Error(animation): Not found cell '%s'.\n", cell);
				return;
			}
			get_cell(w, h, center_x, center_y, u, v, g_part_cell[n]);
			if(g_part_object[n] == -1) {
				g_part_object[n] = create_object(g_animation_parent[slot], w, h, 0xFFFFFFFF,
						g_sheet_texture[g_animation_sheet[slot]], u, v, w, h);
			} else {
				set_object_texture(g_part_object[n], w, h, 0xFFFFFFFF, 0, g_sheet_texture[g_animation_sheet[slot]],
						u, v, w, h);
			}
			set_object_center(g_part_object[n], float(center_x), float(center_y), 0);
			move_object(g_part_object[n], g_animation_x[slot] + x, g_animation_y[slot] + y, 0);
			rotate_object(g_part_object[n], float(angle), 0);
			if(-1 != scale) {
				scale_object(g_part_object[n], scale / 100.0, scale / 100.0, 0);
			}
			set_object_color(g_part_object[n], alpha * 255 / 100 << 24 | 0xFFFFFF);
			set_object_order(g_part_object[n], order + 5, 1);
			place_object(g_part_object[n]);
			show_object(g_part_object[n], 1);
		} else if(0 == strcmp(name, "set")) {
			get_tag_data(id, tag, "id", 4);
			if((part = find_part(g_animation_parts[slot], id)) == LINK_END) {
				printf("Error(animation): Not found cell object at set '%s'.\n", id);
				return;
			}
			n = part - 1;
			if(get_tag_data(cell, tag, "cell", 4) == 1) {
				if(0 == find_cell(g_part_cell[n], g_animation_sheet[slot], cell)) {
					printf("Error(animation): Not found cell '%s'.\n", cell);
					return;
				}
				get_cell(w, h, center_x, center_y, u, v, g_part_cell[n]);
				set_object_texture(g_part_object[n], w, h, 0xFFFFFFFF, 0, g_sheet_texture[g_animation_sheet[slot]],
						u, v, w, h);
				set_object_center(g_part_object[n], float(center_x), float(center_y), 0);
			}
			if(get_tag_data(value, tag, "x", 4) == 1 && get_tag_data(value2, tag, "y", 4) == 1) {
				x = atoi(value);
				y = atoi(value2);
				move_object(g_part_object[n], g_animation_x[slot] + x, g_animation_y[slot] + y, 0);
			}
			if(get_tag_data(value, tag, "rot", 4) == 1) {
				angle = atoi(value);
				rotate_object(g_part_object[n], float(angle), 0);
			}
			if(get_tag_data(value, tag, "scale", 4) == 1) {
				scale = atoi(value);
				scale_object(g_part_object[n], scale / 100.0, scale / 100.0, 0);
			}
			if(get_tag_data(value, tag, "alpha", 4) == 1) {
				alpha = atoi(value);
				set_object_color(g_part_object[n], alpha * 255 / 100 << 24 | 0xFFFFFF);
			}
		} else if(0 == strcmp(name, "show")) {
			get_tag_data(id, tag, "id", 4);
			if((part = find_part(g_animation_parts[slot], id)) == LINK_END) {
				printf("Error(animation): Not found cell object at show '%s'.\n", id);
				return;
			}
			show_object(g_part_object[part - 1], 1);
		} else if(0 == strcmp(name, "hide")) {
			get_tag_data(id, tag, "id", 4);
			if((part = find_part(g_animation_parts[slot], id)) == LINK_END) {
				printf("Error(animation): Not found cell object at hide '%s'.\n", id);
				return;
			}
			show_object(g_part_object[part - 1], 0);
		} else if(0 == strcmp(name, "del")) {
			get_tag_data(id, tag, "id", 4);
			if((part = find_part(g_animation_parts[slot], id)) == LINK_END) {
				printf("Error(animation): Not found cell object at del '%s'.\n", id);
				return;
			}
			destroy_object(g_part_object[part - 1]);
			g_part_object[part - 1] = -1;
			remove_link(g_animation_parts[slot], part, g_part_links);
			free_links(part, g_part_links);
		} else if(0 == strcmp(name, "jump")) {
			get_tag_data(value, tag, "label", 4);
			if(0 == find_tag(g_animation_tag[slot], label, "label", value)) {
				printf("Error(animaion): Not found label '%s'.\n", value);
				return;
			}
		} else {
			printf("Error(animation): unknown tag '%s'.\n", name);
		}
	}

	place_parts(g_animation_parts[slot]);
	if(get_tag_data(value, g_animation_frame[animation], "wait", 4) == 1) {
		g_animation_wait[animation] = atoi(value);
	} else {
		g_animation_wait[animation] = atoi(value);
		g_animation_slot[animation] = -1;
	}

	if(0 != label) {
		g_animation_frame[slot] = label;
	}
}
