// motogp/moto_main_menu.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=6
// The menu of MotoGP: items one under the other

#include <bn>
#include "motogp_sound.inc"
/* @files 1 */
#include "motogp.inc"

const PART_MAX = 4; // of a wide image
const ITEM_MAX = 10;

new g_item_count;
new g_items[ITEM_MAX];
new g_scalers[ITEM_MAX]; // the left side of each one
new g_centers[ITEM_MAX];
new g_bases[ITEM_MAX]; // behind the text
new g_texts[ITEM_MAX];

// Circle and cross
/* @line 27 */
show_pad_help()
{
	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
}

/* @line 37 */
create_page(parent, planes[])
{
	new url[256];


	if(get_tag_attr("IMG", "page", "src", url, 256)) {
		imgDecStart(url, 0, 0, -1, 100, 1);
		wait_image_decode();

		for(new i; i < PART_MAX; i++) {
			imgTrimStart(i * 160 + 0, 0, 160, 328);
			planes[i] = CreatePlane(parent);

			if(wait_image_trim() == IMG_DONE) {
				SetColor(planes[i], 0.75, 0.75, 0.75, 1.0);
				SetTexture(planes[i], imgTexID(), 0);
				SetPos(planes[i], float(i * 160 + 80), 224.0, 0.0, 0);
				SetScale(planes[i], float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
				SetOptionF(planes[i], TAG("ZOFS"), 0.0);
			}
		}
	}
}

/* @line 66 */
read_item_count()
{
	new text[256];
	new count;


	if(get_tag_attr("DATA", "menunum", "data", text, 256)) {
		count = atoi(text);
		if(count < 0) { count = 0; }
		if(count > ITEM_MAX) { count = ITEM_MAX; }
	} else {
		count = 0;
	}

	return count;
}

// Out of the screen, on the right
/* @line 88 */
create_items(parent)
{
	new url[256];
	new id[2];


	for(new i; i < g_item_count; i++) {
		g_items[i] = CreateNull(parent);
		g_scalers[i] = CreateNull(g_items[i]);
		g_centers[i] = CreateNull(g_scalers[i]);
		// Each one grows from its left side
		SetPos(g_items[i], 800.0, 100.0 + 50.0 * i, 0.0, 0);

		SetPos(g_scalers[i], -160.0, -16.0, 0.0, 0);
		SetPos(g_centers[i], 160.0, 16.0, 0.0, 0);
	}

	if(get_tag_attr("IMG", "menubase", "src", url, 256)) {
		imgDecStart(url, 0, 0, -1, 100, 0);
		wait_image_decode();

		for(new i; i < g_item_count; i++) {
			g_bases[i] = CreatePlane(g_centers[i]);
			SetPos(g_bases[i], 0.0, 0.0, 0.0, 0);
			SetColor(g_bases[i], 0.4, 0.4, 0.4, 0.5);
			SetOptionF(g_bases[i], TAG("ZOFS"), 1.0);
			SetTexture(g_bases[i], imgTexID(), 0);
			SetScale(g_bases[i], float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
		}
	}

	for(new i; i < g_item_count; i++) {
		sprintf(id, "%d", i + 1);
		if(get_tag_attr("LINK", id, "src", url, 256)) {
			imgDecStart(url, 0, 0, -1, 100, 0);
			wait_image_decode();

			g_texts[i] = CreatePlane(g_centers[i]);
			SetPos(g_texts[i], 0.0, 0.0, 0.0, 0);
			SetColor(g_texts[i], 1.0, 1.0, 1.0, 1.0);
			SetOptionF(g_texts[i], TAG("ZOFS"), 1.1);
			SetTexture(g_texts[i], imgTexID(), 0);
			SetScale(g_texts[i], float(imgTexOrgWidth()), float(imgTexOrgHeight()), 2.0);
		}
	}
}

// They come one after the other, as a stair
/* @line 140 */
slide_items()
{
	new Float:delay = 100.0;


	for(new i; i < g_item_count; i++) {
		AnimMoveLine(g_items[i], 190.0 + i * 20, 100.0 + i * 50, 0.0, 500.0, delay * i, ANIM_FUNC_SLOWER);
	}
}

// All of them, or all but one
/* @line 155 */
close_items(chosen)
{
	for(new i; i < g_item_count; i++) {
		if(i != chosen) {
			AnimScale(g_items[i], 1.0, 0.0, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}
}

/* @line 168 */
light_item(item)
{
	AnimColor(g_bases[item], 0.75, 0.75, 0.75, 0.5, 100.0, 0.0, ANIM_FUNC_LINEAR);
	AnimScale(g_scalers[item], 1.2, 1.2, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 178 */
dim_item(item)
{
	AnimColor(g_bases[item], 0.4, 0.4, 0.4, 0.5, 100.0, 0.0, ANIM_FUNC_LINEAR);
	AnimScale(g_scalers[item], 1.0, 1.0, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 189 */
blink_item(item)
{
	static lit;


	if(ANIM_RUN != AnimGetState(g_bases[item], ANIM_COLOR)) {
		if(lit) {
			AnimColor(g_bases[item], 0.4, 0.4, 0.4, 0.5, 600.0, 0.0, ANIM_FUNC_LINEAR);
			lit = 0;
		} else {
			AnimColor(g_bases[item], 0.75, 0.75, 0.75, 0.5, 600.0, 0.0, ANIM_FUNC_LINEAR);
			lit = 1;
		}
	}
}

// Where the user comes back from
/* @line 210 */
read_first_item()
{
	new text[256];
	new item;


	if(GetArg("from", text, 256)) {
		item = atoi(text);
	} else {
		item = 0;
	}

	return item;
}

/* @line 230 */
main()
{
	new node;
	new page[PART_MAX];
	new item;
	new link;


	load_sounds();
	hide_pad_help();



	node = CreateNull(Disp2D(0));
	SetPos(node, 0.0, 0.0, 0.0, 0);
	SetScale(node, 1.0, 1.0, 1.0);


	create_curtain();
	create_background(node);
	create_page(node, page);

	g_item_count = read_item_count();
	create_items(node);

	item = read_first_item();
	open_curtain();
	slide_items();
	wait_ms(1000);
	light_item(item);

	show_pad_help();
	wait_ms(200);


	for(;;) {
		new held, pressed;
		PadState(held, pressed);

		// Next
		if(pressed & PAD_DOWN || pressed & PAD_RIGHT) {
			if(item < g_item_count - 1) {
				play_se(SE_ITEM_MOVE);
				hide_pad_help();
				dim_item(item);
				item++;
				light_item(item);
				show_pad_help();
			} else {
				play_se(SE_ITEM_LIMIT);
			}
		}

		// Previous
		if(pressed & PAD_UP || pressed & PAD_LEFT) {
			if(item > 0) {
				play_se(SE_ITEM_MOVE);
				hide_pad_help();
				dim_item(item);
				item--;
				light_item(item);
				show_pad_help();
			} else {
				play_se(SE_ITEM_LIMIT);
			}
		}


		if(pressed & PAD_CIRCLE) {
			play_se(SE_ITEM_DECIDE);
			hide_pad_help();
			close_items(item);
			wait_ms(500);
			link = item + 1;
			break;
		}


		if(pressed & PAD_CROSS) {
			play_se(SE_ITEM_CANCEL);
			hide_pad_help();
			close_items(-1);
			wait_ms(500);
			link = 0; // to the first page
			break;
		}

		blink_item(item);
		clear_messages();
		sleep;
	}



	close_curtain();
	Destroy(node);
	open_link(link);
}
