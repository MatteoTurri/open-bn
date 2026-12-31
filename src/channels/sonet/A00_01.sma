// A00_01.bnx: Small 1.8.4, sc -d0 -t0 -\ -C+ -P+ -;+ KIT=2
// The first page (A00_01.xml) and those of three sections (C00_01.xml, ...): items on a ring, with their colors

#include <bn>
#include "page.inc"
#include "plane.inc"
#include "image_manager.inc"
#include "misc.inc"
#include "header.inc"
#include "image_loader.inc"
#include "bg.inc"

const Float:RADIUS = 500.0; // of the ring
const SLOTS = 6; // places on the ring

new g_scene;
new g_camera;
new g_ring1; // solid
new g_ring2; // dashed
new g_ring3; // gray
new g_desc_image; // behind the text
new g_desc_text;
new g_active_images; // image_loader
new g_inactive_images;

main()
{
	// What is on the screen
	open_bg(0);
	g_scene = Self();
	g_camera = Camera(0);
	SetPos(g_camera, 0.0, 0.0, 100.0, 0); // the 3D view
	LookAt(g_camera, g_scene, 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);
	create_rings();
	create_desc();
	create_header();
	new active_count, inactive_count;

	// The images of the items
	g_active_images = create_image_loader(g_scene, "active", 0, -1);
	g_inactive_images = create_image_loader(g_scene, "inactive", 0, -1);
	new count = count_group_tags("IMG", "active");
	new menu = create_menu(count);
	new index, item, loaded;
	sleep;
	new color_index = -1;
	new focus = menu;
	new shown;
	for(;;) {
		new msg, a, b, c, d;
		while(RecvMessage(msg, a, b, c, d)) {
			// An image is loaded
			if(msg == TAG("DCDE")) {
				new loader = d;
				if(loader == g_active_images) { active_count++; }
				if(loader == g_inactive_images) { inactive_count++; }
				if(active_count >= count && inactive_count >= count) { // all of them: they go to the items
					for(new i; i < SLOTS; i++) {
						new item_obj;
						SendMessage(menu, TAG("GITM"), i, Self(), 0, 0); // the item in the slot
						wait_message(TAG("GITM"), item_obj);
						if(0 != item_obj) {
							new item_index = GetPubVar(item_obj, "itemindex");
							set_item_image(item_index, item_obj, 0);
						}
						loaded = 1;
					}
					SendMessage(menu, TAG("FOCS"), TAG("RTRN"), 0, 0, 0); // the menu starts
					focus = menu;
					SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
				}
			} else if(msg == TAG("ITEM")) { // the menu wants an item
				new list = a;
				new path = b;
				new new_index = c;
				if(list == menu) {
					new new_item = create_item(path, new_index);
					SendMessage(a, TAG("ITEM"), new_item, 0, 0, 0);
				}
			} else if(focus == menu) {
				if(msg == TAG("PUSH")) {
					new pushed = a; // number of the item
					new button = b;
					if(button == TAG("RRGT")) {
						new url[64]; // the item's page
						if(get_group_tag_attr("LINK", "url", pushed, "href", url, 64)) {
							// The item flies to the camera
							new Float:x, Float:y, Float:z;
							new plane = get_item_plane(item);
							GetOffPos(g_camera, x, y, z, 0.0, 0.0, 0.0, item);
							AnimMoveLine(plane, x, y, z, 500.0, 0.0, ANIM_FUNC_LINEAR);
							AnimColor(plane, 1.0, 1.0, 1.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
							wait_ms(500);
							xmlLoadStart(url, _, _, XMLLOAD_MAIN);
							wait_xml_load();
							wait_ms(500);
							goto end_page;
						}
					} else {
						if(b == TAG("RDWN")) {
							// Out of the channel
							sndSePlay(SE_CANCEL);
							if(can_go_back()) {
								go_back();
							} else {
								load_top_menu();
								wait_xml_load();
							}
							wait_ms(500);
							goto end_page;
						}
						if(b == TAG("RUP")) { // nothing to do
						}
						if(b == TAG("SLCT")) {
						}
					}
					SendMessage(menu, TAG("PUSH"), 0, 0, 0, 0);
				} else if(msg == TAG("FOCS")) { // the focus wants to go out: it comes back
					SendMessage(focus, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
					focus = menu;
				} else if(msg == TAG("SLCT")) { // another item
					index = a;
					item = b;
					select_item(c, d, 0);
				} else {
					printf("WARNING!!:: main may lost a message!\n");
				}
			}
		}

		// The rings take the color of the item once their images load
		if(count >= 0) { // redundant as written
			if(is_plane_ready(g_ring1) && is_plane_ready(g_ring2) && is_plane_ready(g_ring3)) {
				if(!shown) {
					set_bg(0);
					set_ring_color(g_ring1, "ring_color1", color_index, 1.0, 1000.0);
					set_ring_color(g_ring2, "ring_color2", color_index, 1.0, 1000.0);
					fade_ring(1.0, 1000.0);
					shown = 1;
				}
				new selected = GetPubVar(menu, "select");
				if(color_index != selected) {
					color_index = selected;
					set_bg_color(0, color_index);
					set_ring_color(g_ring1, "ring_color1", color_index, 1.0, 1000.0);
					set_ring_color(g_ring2, "ring_color2", color_index, 1.0, 1000.0);
				}
			}
		}

		// The menu is still: the item lights up
		if(loaded && GetPubVar(menu, "idle")) { select_item(index, item, 1); }
		show_header_footer();
		sleep;
	}
	end_page:
	Destroy(g_scene);
	return;
}

// The slots of the ring: the first and the last ones are out of the screen
Float:get_node_x(slot, count)
{
	new Float:step;
	new middle = count / 2 - 1; // the slot in front
	if(middle - slot >= 0) {
		step = 8.0;
	} else {
		step = 10.0;
	}
	new Float:angle = -45.0 + float(middle - slot) * step; // degrees
	if(0 == slot) { angle = 0.0; }
	if(slot == count - 1) { return -(RADIUS * 0.5); }
	return RADIUS * cos(angle * g_pi / 180.0);
}

Float:get_node_y(slot, count)
{
	new Float:step;
	new middle = count / 2 - 1; // the slot in front
	if(middle - slot >= 0) {
		step = 10.0;
	} else {
		step = 12.0;
	}
	new Float:angle = -45.0 + float(middle - slot) * step; // degrees
	if(0 == slot) { angle = 0.0; }
	if(slot == count - 1) { angle = 270.0; }
	return RADIUS * sin(angle * g_pi / 180.0);
}

Float:get_node_z(slot, count)
{
	new middle = count / 2 - 1; // the slot in front
	new Float:angle = 90.0 - 45.0 * float(middle - slot); // degrees
	return RADIUS * sin(angle * g_pi / 180.0);
}

create_menu(count)
{
	new Float:screen_w, Float:screen_h, Float:x, Float:y, Float:z;
	get_screen_size(screen_w, screen_h); // not read
	new menu = CreateNull(Self());
	get_screen_pos(x, y, z, -150.0, -150.0, -RADIUS);
	SetPos(menu, x, y, z, 0);
	SetScale(menu, 1.0, 1.0, 1.0);
	SetOptionI(menu, TAG("ZSRT"), ZSORT_OVERLAY);
	AttachScript(menu, _, "menu");
	SetPubVar(menu, "manager", Self());
	SetPubVar(menu, "loop", 1);
	SetPubVar(menu, "fade", 0);

	// Its settings
	SendMessage(menu, TAG("INUM"), count, 0, 0, 0);
	SendMessage(menu, TAG("CLRW"), 1, 1, 0, 0); // columns, rows
	SendMessage(menu, TAG("MGIN"), 2, 3, 0, 0); // slots before and after
	SendMessage(menu, TAG("MODE"), 0, 1, 0, 0); // along a line; the focus does not go out
	SendMessage(menu, TAG("ANIM"), 800.0, 0, ANIM_FUNC_EXPONENT, 0);
	SendMessage(menu, TAG("LOOK"), 0, 0, 0, 0);

	// Along the line of sight: depth moves no slot on screen
	for(new i; i < SLOTS; i++) {
		x = get_node_x(i, SLOTS);
		y = get_node_y(i, SLOTS);
		z = get_node_z(i, SLOTS);
		new Float:cam_x, Float:cam_y, Float:cam_z;
		GetOffPos(menu, cam_x, cam_y, cam_z, x, y, RADIUS, g_camera);
		new Float:slope_x = 0.0 == cam_z ? 0.0 : cam_x / cam_z;
		new Float:slope_y = 0.0 == cam_z ? 0.0 : cam_y / -cam_z;
		new Float:depth = z - RADIUS;
		x = x + depth * slope_x;
		y = y + depth * slope_y;
		SendMessage(menu, TAG("NPOS"), i, x, y, z);
	}
	return menu;
}

create_item(path, index)
{
	new item;
	item = CreateNull(path);
	SetOptionI(item, TAG("HALN"), ALIGN_CENTER); // no option of an empty object
	AttachScript(item, _, "menu_item");
	SetPubVar(item, "image_scale", 300.0);
	SetPubVar(item, "idle_alpha", 1.0);
	new plane = CreatePlane(item); // the image
	SendMessage(item, TAG("ACLD"), plane, 0, 0, 0); // its child 0
	SetColor(plane, 1.0, 1.0, 1.0, 0.0);
	set_item_image(index, item, plane);
	SetColor(item, 1.0, 1.0, 1.0, 0.0);
	sleep;
	return item;
}

get_item_plane(item)
{
	new plane;
	SendMessage(item, TAG("GCLD"), 0, Self(), 0, 0);
	wait_message(TAG("GCLD"), plane);
	return plane;
}

set_item_image(index, item, plane)
{
	new texture, width, height;
	SendMessage(g_inactive_images, TAG("GTTX"), index, Self(), 0, 0); // asks for its texture
	wait_message(TAG("GTTX"), texture, width, height);
	if(0 == plane) { plane = get_item_plane(item); }
	new Float:size = float(width);
	SetPos(plane, 0.5 * size, 0.0, 0.0, 0); // the left side stays in place
	if(plane && texture) {
		SetTexture(plane, texture, 0);
		new Float:aspect = float(width) / float(height);
		if(aspect > 1.0) {
			SetLocalScale(plane, size, size / aspect, size);
		} else {
			SetLocalScale(plane, size * aspect, size, size);
		}
	}
}

create_rings()
{
	g_ring1 = create_plane(Disp2D(0), "ring_image1", 300.0, 0, 0);
	g_ring2 = create_plane(Disp2D(0), "ring_image2", 300.0, 0, 0);
	g_ring3 = create_plane(Disp2D(0), "ring_image3", 300.0, 0, 0);
	SetPos(g_ring1, 180.0, 220.0, 0.0, 0);
	SetPos(g_ring2, 180.0, 220.0, 0.0, 0);
	SetPos(g_ring3, 180.0, 220.0, 0.0, 0);
	SetColor(g_ring1, 1.0, 1.0, 1.0, 0.0);
	SetColor(g_ring2, 1.0, 1.0, 1.0, 0.0);
	SetColor(g_ring3, 1.0, 1.0, 1.0, 0.0);
}

fade_ring(Float:alpha, Float:duration)
{
	if(is_plane_ready(g_ring3)) { AnimColor(g_ring3, 1.0, 1.0, 1.0, 1.0 * alpha, duration, 0.0, ANIM_FUNC_LINEAR); }
}

set_ring_color(ring, group[], index, Float:alpha, Float:duration)
{
	if(is_plane_ready(ring)) {
		new Float:r, Float:g, Float:b;
		new color[2] = "ffffff"; // when there is no element
		get_group_tag_attr("TEXT", group, index, "value", color, 2);
		unpack_color(parse_hex(color), r, g, b);
		AnimColor(ring, r, g, b, 1.0 * alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	}
}

// The line about the item, with its image
create_desc()
{
	new Float:screen_w, Float:screen_h;
	get_screen_size(screen_w, screen_h);
	g_desc_image = create_plane(Disp2D(0), "desc_image", 300.0, 0, 0);
	SetPos(g_desc_image, screen_w - 300.0 * 0.6, 0.53 * screen_h, 0.0, 0);
	g_desc_text = create_text(g_desc_image, 30, "", 0);
	SetPos(g_desc_text, 0.0, 0.0, 0.0, 0);
	SetScale(g_desc_text, 0.5, 0.5, 0.5);

	// Hidden
	new Float:r, Float:g, Float:b;
	AnimColor(g_desc_image, 1.0, 1.0, 1.0, 0.0, 0.0, 0.0, ANIM_FUNC_LINEAR);
	GetColor(g_desc_text, r, g, b);
	AnimColor(g_desc_text, r, g, b, 0.0, 0.0, 0.0, ANIM_FUNC_LINEAR);
}

select_item(index, item, active)
{
	new texture, loader;
	new Float:r, Float:g, Float:b, Float:alpha;

	// The text and the color of the item, if it lights up
	if(active) {
		loader = g_active_images;
		alpha = 1.0;
		new color[2] = "ffffff";
		new text[64] = {0};
		get_group_tag_attr("TEXT", "color", index, "value", color, 2);
		unpack_color(parse_hex(color), r, g, b);
		get_group_tag_attr("TEXT", "desc", index, "value", text, 64);
		set_text(g_desc_text, text);
	} else {
		loader = g_inactive_images;
		alpha = 0.0;
		if(item) { GetColor(item, r, g, b); }
	}

	// The image of the item
	SendMessage(loader, TAG("GTTX"), index, Self(), 0, 0);
	wait_message(TAG("GTTX"), texture);
	if(0 != item) {
		new plane;
		SendMessage(item, TAG("GCLD"), 0, Self(), 0, 0); // its plane
		wait_message(TAG("GCLD"), plane);
		if(plane && texture) { SetTexture(plane, texture, 0); }
	}

	// The line about it
	if(is_plane_ready(g_desc_image)) {
		AnimColor(g_desc_image, r, g, b, alpha, 300.0, 0.0, ANIM_FUNC_LINEAR);
		GetColor(g_desc_text, r, g, b);
		AnimColor(g_desc_text, r, g, b, alpha, 300.0, 0.0, ANIM_FUNC_LINEAR);
	}
}

create_text(parent, size, text[], rgb)
{
	new label;
	label = CreateLabel(parent);
	SetColor(label, 1.0, 1.0, 1.0, 1.0);
	SetOptionI(label, TAG("FONT"), FontID(0));
	SetOptionI(label, TAG("FSIZ"), size);
	SetOptionI(label, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(label, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(label, TAG("ZSRT"), ZSORT_OVERLAY);
	new Float:r, Float:g, Float:b;
	unpack_color(rgb, r, g, b);
	SetColor(label, r, g, b, 1.0);
	set_text(label, text);
	return label;
}

set_text(label, text[])
{
	SetOptionS(label, TAG("UTF8"), text);
}
