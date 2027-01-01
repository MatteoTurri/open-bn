// The tree of the items of the menu and their layouts, all on the external heap

#if defined _menu_included
	#endinput
#endif
#define _menu_included

// The types of the items
const TYPE_CHANNEL = 0;
const TYPE_LINK = 1;

// The record of an item
const ITEM_TYPE = 0; // TYPE_*
const ITEM_CHANNEL = 1; // its record
const ITEM_PARENT = 2;
const ITEM_NEXT = 3; // sibling
const ITEM_CHILD = 4; // the first one
const ITEM_UNUSED = 5; // set to 0, not read
const ITEM_NAME = 6; // "id", on the external heap
const ITEM_COLOR = 7; // when it is the current one
const ITEM_PASSIVE = 11; // when it is not
const ITEM_NK_COLOR = 15; // the same, without an image
const ITEM_NK_PASSIVE = 19;
const ITEM_OBJECT = 23;
const ITEM_NODE = 24; // parent of the text and of the signs
const ITEM_UNUSED2 = 25; // the same
const ITEM_TEXTURE = 26;
const ITEM_WIDTH = 27;
const ITEM_HEIGHT = 28;
const ITEM_HREF = 29; // on the external heap
const ITEM_OLD_COLOR = 30; // an animation goes from here
const ITEM_NEW_COLOR = 34; // to here
const ITEM_OLD_POS = 38;
const ITEM_NEW_POS = 40;
const ITEM_OLD_SIZE = 42;
const ITEM_NEW_SIZE = 44;
const ITEM_TICKER = 46; // on the external heap
const ITEM_MAX = 47;

// The one of a channel
const CHANNEL_SIGN = 0; // the image over it
const CHANNEL_PUSH = 1;
const CHANNEL_TEXT = 2;
const CHANNEL_OLD_CROP = 3;
const CHANNEL_NEW_CROP = 5;
const CHANNEL_MAX = 7;

// The one of a layout, and of the place of an item in it
const LAYOUT_ITEM = 0; // the current one
const LAYOUT_DECIDE = 1; // where each button goes from it
const LAYOUT_CANCEL = 2;
const LAYOUT_UP = 3;
const LAYOUT_DOWN = 4;
const LAYOUT_LEFT = 5;
const LAYOUT_RIGHT = 6;
const LAYOUT_SHAPE_COUNT = 7;
const LAYOUT_SHAPES = 8;
const LAYOUT_MAX = 9;

const SHAPE_ITEM = 0;
const SHAPE_X = 1;
const SHAPE_Y = 2;
const SHAPE_W = 3;
const SHAPE_H = 4;
const SHAPE_MAX = 5;

new g_first_item;
new g_item_count;
new g_item_table;
new g_layouts; // how many there are, then the records

/* @line 98 */
stock init_items()
{
	exheap_init();

	g_first_item = 0;
	g_item_count = 0;
}

/* @line 108 */
stock first_item()
{
	return g_first_item;
}

/* @line 115 */
stock count_items()
{
	return g_item_count;
}

// The table of all the items, by number
/* @line 122 */
stock index_items()
{
	g_item_table = exheap_alloc(g_item_count); // one cell each
	assert 0 != g_item_table;

	new place = g_item_table;
	new left = g_item_count;

	new count = fill_item_table(place, g_first_item, left); // not read
}

// The item, its children, the ones after it
/* @line 136 */
stock fill_item_table(&place, item, &left)
{
	assert 0 != place;
	assert 0 != item;

	new count;


	while(0 != item) {
		exheap_set(item, place, 0);
		++place, --left, ++count;
		if(left <= 0) { return count; } // the table is full


		new child = exheap_get(item, ITEM_CHILD); // then its children

		if(0 != child) {
			count = count + fill_item_table(place, child, left);
		}


		item = exheap_get(item, ITEM_NEXT);
	}


	return count;
}

/* @line 166 */
stock get_item(index)
{
	assert index < g_item_count;

	return exheap_get(g_item_table, index);
}

/* @line 175 */
stock read_item(record[], item)
{
	assert item > 0;

	exheap_read(record, item, ITEM_MAX);
}

/* @line 184 */
stock get_item_name(name[], item, maxlen)
{
	assert item > 0;

	new record[ITEM_MAX];
	read_item(record, item);
	exheap_read_string(name, record[ITEM_NAME], maxlen);
}

/* @line 195 */
stock add_child(parent, item)
{
	if(0 == parent) { return; }

	new child = exheap_get(parent, ITEM_CHILD);
	if(0 == child) {
		exheap_set(item, parent, ITEM_CHILD);
	} else {
		add_sibling(child, item);
	}
}

// After the last one
/* @line 209 */
stock add_sibling(item, sibling)
{
	assert 0 != item;

	new place = item;
	for(;;) {
		new next = exheap_get(place, ITEM_NEXT);

		if(0 == next) {
			exheap_set(sibling, place, ITEM_NEXT);
			break;
		} else {
			place = next;
		}
	}
}

/* @line 228 */
stock create_item(name[], parent, object, type)
{
	new packed[64];
	assert strlen(name) < 64;
	strpack(packed, name); // only for the length
	new cells = (strlen(packed) + 1 + 3) / 4;
	new name_ptr = exheap_alloc(cells);
	exheap_write(name, name_ptr, cells);

	new record[ITEM_MAX];
	record[ITEM_TYPE] = type;
	record[ITEM_PARENT] = parent;
	record[ITEM_NEXT] = 0;
	record[ITEM_CHILD] = 0;
	record[ITEM_UNUSED] = 0;
	record[ITEM_NAME] = name_ptr;
	record[ITEM_OBJECT] = object;
	record[ITEM_UNUSED2] = 0;

	new item = exheap_alloc(sizeof record);
	assert 0 != item;
	exheap_write(record, item, sizeof record);

	if(0 == parent) {
		if(0 == g_first_item) { g_first_item = item; } // a root
		else { add_sibling(g_first_item, item); }
	} else {
		add_child(parent, item);
	}

	g_item_count++;
	return item;
}

/* @line 286 */
stock has_parent(item)
{
	assert item > 0;

	return 0 != exheap_get(item, ITEM_PARENT);
}

/* @line 294 */
stock are_siblings(item1, item2)
{
	if(item1 == item2) { return 1; }

	assert item1 > 0 && item2 > 0;

	new place = item1;
	while(0 != place) {
		if(place == item2) { return 1; }
		place = exheap_get(place, ITEM_NEXT);
	}

	place = item2;
	while(0 != place) {
		if(place == item1) { return 1; }
		place = exheap_get(place, ITEM_NEXT);
	}

	return 0;
}

// The item itself, or one of its parents
/* @line 317 */
stock is_inside(item, parent)
{
	if(item == parent) { return 1; }

	assert item > 0 && parent > 0;

	new place;

	place = exheap_get(item, ITEM_PARENT);
	while(0 != place) {
		if(place == parent) { return 1; }
		place = exheap_get(place, ITEM_PARENT);
	}

	return 0;
}

/* @line 335 */
stock same_root(item1, item2)
{
	if(item1 == item2) { return 1; }

	assert item1 > 0 && item2 > 0;
	new root1 = item1, root2 = item2;

	for(;;) {
		new parent = exheap_get(root1, ITEM_PARENT);

		if(0 == parent) { break; }
		root1 = parent;
	}
	for(;;) {
		new parent = exheap_get(root2, ITEM_PARENT);

		if(0 == parent) { break; }
		root2 = parent;
	}

	return root1 == root2;
}

/* @line 359 */
stock create_channel(item)
{
	new record[CHANNEL_MAX];
	new channel = exheap_alloc(sizeof record);
	exheap_set(channel, item, ITEM_CHANNEL);
	return channel;
}

/* @line 369 */
stock get_item_type(item)
{
	assert item > 0;

	return exheap_get(item, ITEM_TYPE);
}

// 0 for a TYPE_LINK
/* @line 378 */
stock get_channel(item)
{
	if(TYPE_CHANNEL != get_item_type(item)) { return 0; }

	return exheap_get(item, ITEM_CHANNEL);
}

/* @line 386 */
stock get_item_object(item)
{
	assert item > 0;

	return exheap_get(item, ITEM_OBJECT);
}

/* @line 394 */
stock set_item_node(item, node)
{
	assert item > 0;

	exheap_set(node, item, ITEM_NODE);
}

/* @line 402 */
stock get_item_node(item)
{
	assert item > 0;

	return exheap_get(item, ITEM_NODE);
}

// The colors are the ones of the four corners, a byte for each part
/* @line 449 */
stock set_item_color(item, color[])
{
	assert item > 0;

	exheap_write(color, item + ITEM_COLOR, 4);
}

/* @line 457 */
stock get_item_color(item, color[])
{
	assert item > 0;

	return exheap_read(color, item + ITEM_COLOR, 4);
}

/* @line 465 */
stock set_item_passive(item, color[])
{
	assert item > 0;

	exheap_write(color, item + ITEM_PASSIVE, 4);
}

/* @line 473 */
stock get_item_passive(item, color[])
{
	assert item > 0;

	return exheap_read(color, item + ITEM_PASSIVE, 4);
}

/* @line 481 */
stock set_item_nk_color(item, color[])
{
	assert item > 0;

	exheap_write(color, item + ITEM_NK_COLOR, 4);
}

/* @line 489 */
stock get_item_nk_color(item, color[])
{
	assert item > 0;

	return exheap_read(color, item + ITEM_NK_COLOR, 4);
}

/* @line 497 */
stock set_item_nk_passive(item, color[])
{
	assert item > 0;

	exheap_write(color, item + ITEM_NK_PASSIVE, 4);
}

/* @line 505 */
stock get_item_nk_passive(item, color[])
{
	assert item > 0;

	return exheap_read(color, item + ITEM_NK_PASSIVE, 4);
}

/* @line 529 */
stock set_item_image(item, texture, width, height)
{
	assert item > 0;




	exheap_set(texture, item, ITEM_TEXTURE);
	exheap_set(width, item, ITEM_WIDTH);
	exheap_set(height, item, ITEM_HEIGHT);
}

/* @line 542 */
stock get_item_image(item, &width=0, &height=0)
{
	assert item > 0;

	width = exheap_get(item, ITEM_WIDTH);
	height = exheap_get(item, ITEM_HEIGHT);
	return exheap_get(item, ITEM_TEXTURE);
}

/* @line 552 */
stock set_item_href(item, url[], size)
{
	assert item > 0;

	new url_ptr = exheap_alloc(size);
	exheap_write(url, url_ptr, size);
	exheap_set(url_ptr, item, ITEM_HREF);
}

/* @line 562 */
stock get_item_href(item, url[], maxlen)
{
	assert item > 0;

	new url_ptr = exheap_get(item, ITEM_HREF);
	if(0 == url_ptr) { return 0; }
	exheap_read_string(url, url_ptr, maxlen);
	return 1;
}

/* @line 573 */
stock has_item_href(item)
{
	return 0 != exheap_get(item, ITEM_HREF);
}

// Where an animation starts and ends
/* @line 579 */
stock set_old_color(item, color[])
{
	assert item > 0;

	exheap_write(color, item + ITEM_OLD_COLOR, 4);
}

/* @line 587 */
stock get_old_color(item, color[])
{
	assert item > 0;

	return exheap_read(color, item + ITEM_OLD_COLOR, 4);
}

/* @line 595 */
stock set_new_color(item, color[])
{
	assert item > 0;

	exheap_write(color, item + ITEM_NEW_COLOR, 4);
}

/* @line 603 */
stock get_new_color(item, color[])
{
	assert item > 0;

	return exheap_read(color, item + ITEM_NEW_COLOR, 4);
}

/* @line 612 */
stock set_old_pos(item, pos[])
{
	assert item > 0;

	exheap_write(pos, item + ITEM_OLD_POS, 2);
}

/* @line 620 */
stock get_old_pos(item, pos[])
{
	assert item > 0;

	return exheap_read(pos, item + ITEM_OLD_POS, 2);
}

/* @line 628 */
stock set_new_pos(item, pos[])
{
	assert item > 0;

	exheap_write(pos, item + ITEM_NEW_POS, 2);
}

/* @line 636 */
stock get_new_pos(item, pos[])
{
	assert item > 0;

	return exheap_read(pos, item + ITEM_NEW_POS, 2);
}

/* @line 646 */
stock set_old_size(item, size[])
{
	assert item > 0;

	exheap_write(size, item + ITEM_OLD_SIZE, 2);
}

/* @line 654 */
stock get_old_size(item, size[])
{
	assert item > 0;

	return exheap_read(size, item + ITEM_OLD_SIZE, 2);
}

/* @line 662 */
stock set_new_size(item, size[])
{
	assert item > 0;

	exheap_write(size, item + ITEM_NEW_SIZE, 2);
}

/* @line 670 */
stock get_new_size(item, size[])
{
	assert item > 0;

	return exheap_read(size, item + ITEM_NEW_SIZE, 2);
}

/* @line 679 */
stock set_item_ticker(item, text[])
{
	new cells = (strlen(text) + 1 + 3) / 4;
	new text_ptr = exheap_alloc(cells);
	exheap_write(text, text_ptr, cells);

	exheap_set(text_ptr, item + ITEM_TICKER, 0);
}

/* @line 689 */
stock get_item_ticker(item)
{
	return exheap_get(item, ITEM_TICKER);
}

// Among the item and the ones after it; deep: in their children too
/* @line 705 */
stock find_item(name[], item, deep)
{
	assert 0 != item;

	new child;
	new next;
	{
		new record[ITEM_MAX];
		read_item(record, item);
		new item_name[64];
		exheap_read_string(item_name, record[ITEM_NAME], 64);
		if(0 == strcmp(item_name, name)) { return item; }

		child = record[ITEM_CHILD];
		next = record[ITEM_NEXT];
	}

	if(deep && 0 != child) {
		new found = find_item(name, child, deep);
		if(0 != found) { return found; }
	}
	if(0 != next) {
		return find_item(name, next, deep);
	}
	return 0;
}

/* @line 733 */
stock set_channel_sign(channel, object)
{
	assert channel > 0;

	exheap_set(object, channel, CHANNEL_SIGN);
}

/* @line 748 */
stock get_channel_sign(channel)
{
	assert channel > 0;

	return exheap_get(channel, CHANNEL_SIGN);
}

/* @line 764 */
stock set_channel_push(channel, object)
{
	assert channel > 0;

	exheap_set(object, channel, CHANNEL_PUSH);
}

/* @line 779 */
stock get_channel_push(channel)
{
	assert channel > 0;

	return exheap_get(channel, CHANNEL_PUSH);
}

/* @line 795 */
stock set_channel_text(channel, object)
{
	assert channel > 0;

	exheap_set(object, channel, CHANNEL_TEXT);
}

/* @line 810 */
stock get_channel_text(channel)
{
	assert channel > 0;

	return exheap_get(channel, CHANNEL_TEXT);
}

/* @line 828 */
stock set_old_crop(channel, crop[])
{
	assert channel > 0;

	exheap_write(crop, channel + CHANNEL_OLD_CROP, 2);
}

/* @line 833 */
stock set_item_old_crop(item, crop[]) {
	assert item > 0;
	assert TYPE_CHANNEL == exheap_get(item, ITEM_TYPE);

	new channel = exheap_get(item, ITEM_CHANNEL);
	set_old_crop(channel, crop);
}

/* @line 843 */
stock get_old_crop(channel, crop[])
{
	assert channel > 0;

	exheap_read(crop, channel + CHANNEL_OLD_CROP, 2);
}

/* @line 860 */
stock set_new_crop(channel, crop[])
{
	assert channel > 0;

	exheap_write(crop, channel + CHANNEL_NEW_CROP, 2);
}

/* @line 875 */
stock get_new_crop(channel, crop[])
{
	assert channel > 0;

	exheap_read(crop, channel + CHANNEL_NEW_CROP, 2);
}

/* @line 880 */
stock get_item_new_crop(item, crop[]) {
	assert item > 0;

	assert TYPE_CHANNEL == exheap_get(item, ITEM_TYPE);

	new channel = exheap_get(item, ITEM_CHANNEL);
	return get_new_crop(channel, crop);
}

// Not used
/* @line 894 */
stock dump_items(item, depth)
{
	if(0 == item) {
		if(0 == g_first_item) { return; }
		item = g_first_item;
	}
	if(depth > 0) {
		for(new i; i < depth - 1; i++) { printf("  "); }
		printf("+ ");
	}

	new record[ITEM_MAX];
	exheap_read(record, item, sizeof record);

	new name[64];
	exheap_read_string(name, record[ITEM_NAME], 64);

	new object = record[ITEM_OBJECT];
	new Float:x, Float:y, Float:z;
	new Float:w, Float:h;
	new Float:r, Float:g, Float:b, Float:a;
	GetPos(object, x, y, z, 0);
	GetColor(object, r, g, b, a);
	GetLocalScale(object, w, h);

	printf("[%s] obj=%d, pos=(%.2f,%.2f,%.2f) size=(%f,%f), col=(%f,%f,%f,%f)\n", name, object, x, y, z, w, h, r,
			g, b, a);

	if(0 != record[ITEM_CHILD]) {
		dump_items(record[ITEM_CHILD], depth + 1);
	}
	if(0 != record[ITEM_NEXT]) {
		dump_items(record[ITEM_NEXT], depth);
	}
}

// One for each item, at most
/* @line 960 */
stock create_layouts()
{
	assert 0 == g_layouts;

	new count[1];
	count[0] = 0;

	new record[LAYOUT_MAX];
	new cells = g_item_count * sizeof record + 1; // the count comes first
	printf("tablesize = %d\n", cells);
	g_layouts = exheap_alloc(cells);
	exheap_write(count, g_layouts, 1);

	assert g_layouts > 0;
}

/* @line 980 */
stock find_layout(item)
{
	assert g_layouts > 0;

	new count[1];

	exheap_read(count, g_layouts, 1);

	new record[LAYOUT_MAX];
	for(new i; i < count[0]; i++) {
		new place = i * sizeof record + 1;
		new owner = exheap_get(g_layouts, place + LAYOUT_ITEM);
		if(owner == item) {
			return g_layouts + place;
		}
	}

	return 0;
}

/* @line 1004 */
stock add_layout(item)
{
	new record[LAYOUT_MAX];
	new shape[SHAPE_MAX];

	assert g_layouts > 0;

	new count[1];

	exheap_read(count, g_layouts, 1);
	new number = count[0];
	if(number >= g_item_count) {
		printf("too many layouts\n");
		exit 1;
	}
	new layout = g_layouts + (number * sizeof record + 1);


	++count[0];
	exheap_write(count, g_layouts, 1);
	new shapes = exheap_alloc(g_item_count * sizeof shape); // room for all the items


	record[LAYOUT_ITEM] = item;
	record[LAYOUT_DECIDE] = 0;
	record[LAYOUT_CANCEL] = 0;
	record[LAYOUT_UP] = 0;
	record[LAYOUT_DOWN] = 0;
	record[LAYOUT_LEFT] = 0;
	record[LAYOUT_RIGHT] = 0;
	record[LAYOUT_SHAPE_COUNT] = 0;
	record[LAYOUT_SHAPES] = shapes;

	exheap_write(record, layout, sizeof record);
	return layout;
}

// Where the buttons go from the item of the layout, 0 for nowhere
/* @line 1042 */
stock set_layout_decide(layout, item)
{
	assert g_layouts > 0;

	exheap_set(item, layout, LAYOUT_DECIDE);
}

/* @line 1050 */
stock get_layout_decide(layout)
{
	assert g_layouts > 0;

	return exheap_get(layout, LAYOUT_DECIDE);
}

/* @line 1059 */
stock set_layout_cancel(layout, item)
{
	assert g_layouts > 0;

	exheap_set(item, layout, LAYOUT_CANCEL);
}

/* @line 1067 */
stock get_layout_cancel(layout)
{
	assert g_layouts > 0;

	return exheap_get(layout, LAYOUT_CANCEL);
}

/* @line 1075 */
stock set_layout_up(layout, item)
{
	assert g_layouts > 0;

	exheap_set(item, layout, LAYOUT_UP);
}

/* @line 1083 */
stock get_layout_up(layout)
{
	assert g_layouts > 0;

	return exheap_get(layout, LAYOUT_UP);
}

/* @line 1091 */
stock set_layout_down(layout, item)
{
	assert g_layouts > 0;

	exheap_set(item, layout, LAYOUT_DOWN);
}

/* @line 1099 */
stock get_layout_down(layout)
{
	assert g_layouts > 0;

	return exheap_get(layout, LAYOUT_DOWN);
}

/* @line 1107 */
stock set_layout_left(layout, item)
{
	assert g_layouts > 0;

	exheap_set(item, layout, LAYOUT_LEFT);
}

/* @line 1115 */
stock get_layout_left(layout)
{
	assert g_layouts > 0;

	return exheap_get(layout, LAYOUT_LEFT);
}

/* @line 1124 */
stock set_layout_right(layout, item)
{
	assert g_layouts > 0;

	exheap_set(item, layout, LAYOUT_RIGHT);
}

/* @line 1132 */
stock get_layout_right(layout)
{
	assert g_layouts > 0;

	return exheap_get(layout, LAYOUT_RIGHT);
}

/* @line 1141 */
stock count_shapes(layout)
{
	new record[LAYOUT_MAX];

	exheap_read(record, layout, sizeof record);
	return record[LAYOUT_SHAPE_COUNT];
}

/* @line 1150 */
stock get_shape(layout, index)
{
	new record[LAYOUT_MAX];

	exheap_read(record, layout, sizeof record);

	new shape[SHAPE_MAX];
	assert index < record[LAYOUT_SHAPE_COUNT];
	return record[LAYOUT_SHAPES] + index * sizeof shape;
}

/* @line 1165 */
stock add_shape(layout, item, x, y, w, h)
{
	new shapes = exheap_get(layout, LAYOUT_SHAPES);

	new shape[SHAPE_MAX];
	shape[SHAPE_ITEM] = item;
	shape[SHAPE_X] = x;
	shape[SHAPE_Y] = y;
	shape[SHAPE_W] = w;
	shape[SHAPE_H] = h;

	new count = exheap_get(layout, LAYOUT_SHAPE_COUNT);
	if(count >= g_item_count) {
		printf("too many shapes\n");
		exit 1;
	}
	shapes = shapes + count * sizeof shape;
	exheap_write(shape, shapes, sizeof shape);
	count++;
	exheap_set(count, layout, LAYOUT_SHAPE_COUNT);
}

/* @line 1191 */
stock read_shape(shape, &item, &x, &y, &w, &h)
{
	new record[SHAPE_MAX];

	exheap_read(record, shape, sizeof record);
	item = record[SHAPE_ITEM];
	x = record[SHAPE_X];
	y = record[SHAPE_Y];
	w = record[SHAPE_W];
	h = record[SHAPE_H];
}
