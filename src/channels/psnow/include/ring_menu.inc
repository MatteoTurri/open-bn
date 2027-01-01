// The ring of the menus, on a circle that turns: RingMenuScript has it, the page sends orders

#if defined _ring_menu_included
	#endinput
#endif
#define _ring_menu_included

#include "ring_effect.inc"
#include "particle.inc"
#include "ring_menu_tex.inc"
#include "effect.inc"
#include "refraction.inc"
#include "info_bar.inc"
#include "bullet.inc"

// The record of an item, in the list of the script
const CELL_ROOT = 0; // turns around the center of the ring
const CELL_ARM = 1; // child of the root, at the radius: the place of the item
const CELL_X = 2; // from there
const CELL_Y = 3;
const CELL_Z = 4;
const CELL_SX = 5; // size
const CELL_SY = 6;
const CELL_SZ = 7;
const CELL_TEXTURE = 8;
const CELL_OBJECT = 9; // what is seen
const CELL_SHADOW = 10; // 0 without shadows
const CELL_VIBRATION = 11; // how far the item floats around its place
const CELL_PHASE_X = 12;
const CELL_PHASE_Y = 13;
const CELL_RX = 14; // rotation
const CELL_RY = 15;
const CELL_RZ = 16;
const CELL_R = 17; // color
const CELL_G = 18;
const CELL_B = 19;
const CELL_A = 20;
const CELL_PARTICLE = 21; // the plane that flashes when the ring turns
const CELL_ANGLE = 22; // of the root
const CELL_TYPE = 23; // ITEM_*
const CELL_CRYSTAL = 24; // of ITEM_CUBE
const CELL_CRYSTAL_X = 25; // from the item
const CELL_CRYSTAL_Y = 26;
const CELL_CRYSTAL_Z = 27;
const CELL_CRYSTAL_RX = 28; // rotation
const CELL_CRYSTAL_RY = 29;
const CELL_CRYSTAL_RZ = 30;
const CELL_CRYSTAL_DRX = 31; // and how fast it changes
const CELL_CRYSTAL_DRY = 32;
const CELL_CRYSTAL_DRZ = 33;
const CELL_SPIN = 34; // times so much
const CELL_RFF0 = 35; // refraction
const CELL_RFF1 = 36;
const CELL_CRYSTAL_ON = 37; // is it seen at this place?
const CELL_HALF_TURN = 38; // finish_turns does the other half
const CELL_INFO = 39; // an image or a text about the item
const CELL_INFO_TEXTURE = 40;
const CELL_INFO_INDEX = 41; // which of its two texts the info bar has
const CELL_MAX = 42;

const ITEM_LABEL = 0;
const ITEM_IMAGE = 1;
const ITEM_CUBE = 2; // a text in a crystal

const PLACE1_MAX = 9;
const PLACE1_BACK = 6; // for the items that are too many
const PLACE2_MAX = 6;
const PLACE2_BACK = 3;
const INFO_MAX = 2;

public objParent; // not read
public self; // this script
public iMaxMenuSize; // items of the group
public iMenuSize; // the ones that are there already
public iFontSize; // of the items
public g_unused[512]; // not used
public iSelectIndex; // the item at the front
public Float:flRadius;
public flStartAngle; // not used
public objRing;
public bInitialized; // the items are in their places
public bActive; // it takes orders
public bSetup; // all the items are there
public bLoadError;
public texIdRing;
public texIdParticle;
public texIdWaku; // not read
public texIdRWaku; // not read
public Float:flRingScaleX;
public Float:flRingScaleY;
public Float:flParticleScale;
public iMenuMoveType;
public iFadeInType;
public iFadeOutType;
new g_group_name[256]; // of the MENU and HEAD elements
public bRingEffect;
public bFadeIn;
public bFadeOut;
public bMove;
public Float:flRingAngle; // how fast the ring swings
public Float:flFadeOutRingRx;
public Float:flFadeOutRingRy;
public Float:flFadeOutRingRz;
public bRotationEnabled; // not read
public bRotationDirection; // 0: clockwise, 1: the other way
public objInfoBar;
public Float:flInfoBarX;
public Float:flInfoBarY;
public Float:flInfoBarZ;
public iInfoBarWidth;
public iInfoBarFontSize;
public Float:flInfoBarR;
public Float:flInfoBarG;
public Float:flInfoBarB;
public flInfoBarSX;
public flInfoBarSY;
new Float:g_shadow_r; // always 0, as the next
new Float:g_shadow_g;
new Float:g_shadow_b = 1.0;
new Float:g_shadow_a = 0.15;
new Float:g_shadow_x = 30.0;
new Float:g_shadow_y = 5.0;
new Float:g_shadow_z = -40.0;
public bShadow;
new g_bullet;

/* @line 172 */
stock create_ring_menu(parent)
{
	new menu = CreateNull(parent);
	AttachScript(menu, "RingMenuScript");
	SetPubVar(menu, "objParent", parent);
	return menu;
}

/* @line 186 */
stock is_ring_menu_moving(menu)
{
	return GetPubVar(menu, "bMove");
}

/* @line 197 */
stock is_ring_menu_fading_in(menu)
{
	return GetPubVar(menu, "bFadeIn");
}

/* @line 208 */
stock is_ring_menu_fading_out(menu)
{
	return GetPubVar(menu, "bFadeOut");
}

// Has the selected item another group or a page?
/* @line 233 */
stock can_open_item(menu, group[])
{
	new index = GetPubVar(menu, "iSelectIndex");
	new next[256];
	new link[256];
	get_group_tag_attr("MENU", group, index, "next", next, 256);
	get_group_tag_attr("MENU", group, index, "link", link, 256);

	if(0 != strlen(next) || 0 != strlen(link)) {
		return 1; }
	return 0;
}

/* @line 254 */
stock can_go_back(group[])
{
	new preview_group[256];
	new preview_link[256];
	get_group_tag_attr("HEAD", group, 0, "preview_group", preview_group, 256);
	get_group_tag_attr("HEAD", group, 0, "preview_link", preview_link, 256);

	if(0 != strlen(preview_group) || 0 != strlen(preview_link)) {
		return 1; }
	return 0;
}

/* @line 274 */
stock set_ring_radius(menu, Float:radius)
{
	SetPubVar(menu, "flRadius", radius);
}

/* @line 286 */
stock set_ring_effect(menu, on)
{
	SetPubVar(menu, "bRingEffect", on);
}

/* @line 313 */
stock set_ring_fade_out_rot(menu, Float:x, Float:y, Float:z)
{
	SetPubVar(menu, "flFadeOutRingRx", x);
	SetPubVar(menu, "flFadeOutRingRy", y);
	SetPubVar(menu, "flFadeOutRingRz", z);
}

/* @line 333 */
stock set_ring_info_bar(menu, Float:x, Float:y, Float:z, width, font_size, Float:sx, Float:sy)
{
	SetPubVar(menu, "flInfoBarX", x);
	SetPubVar(menu, "flInfoBarY", y);
	SetPubVar(menu, "flInfoBarZ", z);
	SetPubVar(menu, "iInfoBarWidth", width);
	SetPubVar(menu, "iInfoBarFontSize", font_size);
	SetPubVar(menu, "flInfoBarSX", sx);
	SetPubVar(menu, "flInfoBarSY", sy);
}

/* @line 353 */
stock set_ring_info_bar_color(menu, Float:r, Float:g, Float:b)
{
	SetPubVar(menu, "flInfoBarR", r);
	SetPubVar(menu, "flInfoBarG", g);
	SetPubVar(menu, "flInfoBarB", b);
}

/* @line 367 */
stock set_ring_shadow(menu, on)
{
	SetPubVar(menu, "bShadow", on);
}

// With labels, if an image does not load
/* @line 378 */
stock wait_ring_menu(menu)
{
	while(!GetPubVar(menu, "bSetup")) {
		sleep;
	}

	if(GetPubVar(menu, "bLoadError"))
	{

		SetPubVar(menu, "bSetup", 0);
		SendMessage(menu, TAG("CHGL"), 0, 0, 0, 0);


		while(!GetPubVar(menu, "bSetup")) {
			sleep;
		}
	}
}

// The HEAD of the group is about the ring, its MENU elements are the items
/* @line 409 */
stock load_ring_menu(menu, group[])
{
	SendMessageStr(menu, TAG("XMLG"), group);


	init_ring_menu(menu);

	new value[256];


	get_group_tag_attr("HEAD", group, 0, "radius", value, 256);
	set_ring_radius(menu, atof(value));


	get_group_tag_attr("HEAD", group, 0, "ring_effect", value, 256);
	if(0 == strcmp(value, "1")) {
		set_ring_effect(menu, 1);
	} else {
		set_ring_effect(menu, 0);
	}

	get_group_tag_attr("HEAD", group, 0, "rot_enabled", value, 256);
	if(0 == strcmp(value, "off")) {
		set_ring_rotation(menu, 0);
	} else {
		set_ring_rotation(menu, 1);
	}

	new scale_x[256];
	new scale_y[256];
	get_group_tag_attr("HEAD", group, 0, "ring_scale_x", scale_x, 256);
	get_group_tag_attr("HEAD", group, 0, "ring_scale_y", scale_y, 256);
	set_ring_scale(menu, atof(scale_x), atof(scale_y));


	get_group_tag_attr("HEAD", group, 0, "particle_scale", value, 256);
	set_ring_particle_scale(menu, atof(value));


	new font_size = 15; // the info bar, unless HEAD says otherwise
	new bar_width = 100;
	new Float:bar_x;
	new Float:bar_y;
	new Float:bar_z;
	new Float:bar_sx = 10.0;
	new Float:bar_sy = 10.0;
	get_group_tag_attr("HEAD", group, 0, "infobar_x", value, 256);
	if(0 != strlen(value)) {
		bar_x = atof(value); }
	get_group_tag_attr("HEAD", group, 0, "infobar_y", value, 256);
	if(0 != strlen(value)) {
		bar_y = atof(value); }
	get_group_tag_attr("HEAD", group, 0, "infobar_z", value, 256);
	if(0 != strlen(value)) {
		bar_z = atof(value); }
	get_group_tag_attr("HEAD", group, 0, "infobar_width", value, 256);
	if(0 != strlen(value)) {
		bar_width = atoi(value); }
	get_group_tag_attr("HEAD", group, 0, "infobar_font", value, 256);
	if(0 != strlen(value)) {
		font_size = atoi(value); }
	get_group_tag_attr("HEAD", group, 0, "infobar_sx", value, 256);
	if(0 != strlen(value)) {
		bar_sx = atof(value); }
	get_group_tag_attr("HEAD", group, 0, "infobar_sy", value, 256);
	if(0 != strlen(value)) {
		bar_sy = atof(value);
	}
	set_ring_info_bar(menu, bar_x, bar_y, bar_z, bar_width, font_size, bar_sx, bar_sy);


	new Float:bar_r = 0.7;
	new Float:bar_g = 0.7;
	new Float:bar_b = 0.7;
	get_group_tag_attr("HEAD", group, 0, "infobar_r", value, 256);
	if(0 != strlen(value)) {
		bar_r = atof(value); }
	get_group_tag_attr("HEAD", group, 0, "infobar_g", value, 256);
	if(0 != strlen(value)) {
		bar_g = atof(value); }
	get_group_tag_attr("HEAD", group, 0, "infobar_b", value, 256);
	if(0 != strlen(value)) {
		bar_b = atof(value); }
	set_ring_info_bar_color(menu, bar_r, bar_g, bar_b);



	get_group_tag_attr("HEAD", group, 0, "font_size", value, 256);
	set_ring_font_size(menu, atoi(value));


	get_group_tag_attr("HEAD", group, 0, "fin_type", value, 256);
	set_ring_fade_in_type(menu, atoi(value));


	get_group_tag_attr("HEAD", group, 0, "fout_type", value, 256);
	set_ring_fade_out_type(menu, atoi(value));


	get_group_tag_attr("HEAD", group, 0, "move_type", value, 256);
	set_ring_move_type(menu, atoi(value));

	new i;
	while(get_group_tag_attr("MENU", group, i, "type", value, 256)) // the items
	{

		if(0 == strcmp(value, "label"))
		{

			get_group_tag_attr("MENU", group, i, "id", value, 256);

			add_label_item(menu, value);
		}
		else if(0 == strcmp(value, "image"))
		{

			get_group_tag_attr("MENU", group, i, "id", value, 256);
			add_image_item(menu, value);
		} else if(0 == strcmp(value, "image2"))
		{

			get_group_tag_attr("MENU", group, i, "id", value, 256);
			add_late_image_item(menu, value);
		} else if(0 == strcmp(value, "cube"))
		{

			get_group_tag_attr("MENU", group, i, "id", value, 256);
			add_cube_item(menu, value);
		}
		i++;
	}


	setup_ring_menu(menu);


	new Float:pos[3]; // the place of the ring
	get_group_tag_attr("HEAD", group, 0, "px", value, 256);
	pos[0] = atof(value);
	get_group_tag_attr("HEAD", group, 0, "py", value, 256);
	pos[1] = atof(value);
	get_group_tag_attr("HEAD", group, 0, "pz", value, 256);
	pos[2] = atof(value);
	SetPos(menu, pos[0], pos[1], pos[2], 0);


	new Float:rot[3];
	get_group_tag_attr("HEAD", group, 0, "rx", value, 256);
	rot[0] = atof(value);
	get_group_tag_attr("HEAD", group, 0, "ry", value, 256);
	rot[1] = atof(value);
	get_group_tag_attr("HEAD", group, 0, "rz", value, 256);
	rot[2] = atof(value);
	SetRot(menu, rot[0], rot[1], rot[2], 0, 0);


	get_group_tag_attr("HEAD", group, 0, "ring_rx", value, 256);
	rot[0] = atof(value);
	get_group_tag_attr("HEAD", group, 0, "ring_ry", value, 256);
	rot[1] = atof(value);
	get_group_tag_attr("HEAD", group, 0, "ring_rz", value, 256);
	rot[2] = atof(value);
	set_ring_fade_out_rot(menu, rot[0], rot[1], rot[2]);



	get_group_tag_attr("HEAD", group, 0, "shadow", value, 256);
	if(0 == strcmp(value, "on")) {
		set_ring_shadow(menu, 1);
	} else {
		set_ring_shadow(menu, 0);
	}
}

// The script of a ring menu
/* @line 588 */
public RingMenuScript()
{
	new msg, a, b;
	new text[256];
	self = Self();

	for(;;)
	{

		while(RecvMessage(msg, a, b))
		{
			// The bullet is at an item: it leaves again from there
			if(msg == TAG("HIT"))
			{
				new item = find_item(a);
				new obj = get_cell(CELL_OBJECT, item);
				new next = get_other_object(item);
				launch_bullet(g_bullet, obj, next);
				next_info(item);
			} else if(msg == TAG("HIT2")) // it only changes its target
			{
				new item2 = find_item(a);
				new next2 = get_other_object(item2);
				change_bullet_target(g_bullet, next2);
				next_info(item2);
			} else if(msg == TAG("LDT4")) { // the images of the items at the front
				do_load_images();
			} else if(msg == TAG("CHGL")) { // an image did not load
				change_to_labels();
			}
		}
		// The orders of the page
		while(RecvMessageStr(msg, text, 256))
		{

			if(msg == TAG("INIT")) {
				do_init();
			}

			if(msg == TAG("XMLG"))
			{

				copy_string(g_group_name, text, strlen(text));
			}


			if(msg == TAG("SETUP")) {
				do_setup();
			}

			if(msg == TAG("ADDL")) {
				do_add_label(text);
			}

			if(msg == TAG("ADDI")) {
				do_add_image(text);
			}

			if(msg == TAG("ADI2")) {
				do_add_late_image(text);
			}

			if(msg == TAG("ADDC")) {
				do_add_cube(text);
			}
			if(msg == TAG("FOUT") && bActive) {
				do_fade_out();
			}
			if(msg == TAG("FON") && bActive) {
				do_open_item();
			}
			if(msg == TAG("FOP") && bActive) {
				do_close();
			}
			if(msg == TAG("NEXT") && bActive) {
				do_next();
			}
			if(msg == TAG("PREVIEW") && bActive) {
				do_prev();
			}
			if(msg == TAG("FIN") && !bActive) {
				do_fade_in();
			}
		}
		update_items();
		sleep;
	}
}

/* @line 683 */
stock get_ring_index(menu)
{
	return GetPubVar(menu, "iSelectIndex");
}

/* @line 694 */
stock set_ring_index(menu, index)
{
	SetPubVar(menu, "iSelectIndex", index);
}

/* @line 706 */
stock set_ring_fade_in_type(menu, type)
{
	SetPubVar(menu, "iFadeInType", type);
}

/* @line 718 */
stock set_ring_fade_out_type(menu, type)
{
	SetPubVar(menu, "iFadeOutType", type);
}

/* @line 730 */
stock set_ring_move_type(menu, type)
{
	SetPubVar(menu, "iMenuMoveType", type);
}

/* @line 742 */
stock set_ring_font_size(menu, size)
{
	SetPubVar(menu, "iFontSize", size);
}

/* @line 755 */
stock set_ring_scale(menu, Float:x, Float:y)
{
	SetPubVar(menu, "flRingScaleX", x);
	SetPubVar(menu, "flRingScaleY", y);
}

/* @line 768 */
stock set_ring_particle_scale(menu, Float:scale)
{
	SetPubVar(menu, "flParticleScale", scale);
}

/* @line 780 */
stock set_ring_texture(menu, texture)
{
	SetPubVar(menu, "texIdRing", texture);
}

/* @line 792 */
stock set_ring_particle_texture(menu, texture)
{
	SetPubVar(menu, "texIdParticle", texture);
}

/* @line 804 */
stock set_ring_rotation(menu, on)
{
	SetPubVar(menu, "bRotationEnabled", on);
}

/* @line 817 */
stock set_ring_waku_textures(menu, left, right)
{
	SetPubVar(menu, "texIdWaku", left);
	SetPubVar(menu, "texIdRWaku", right);
}

/* @line 868 */
stock add_label_item(menu, id[])
{
	SendMessageStr(menu, TAG("ADDL"), id);
}

/* @line 881 */
stock add_image_item(menu, id[])
{
	SendMessageStr(menu, TAG("ADDI"), id);
}

// Its image is read only when it is near the front
/* @line 893 */
stock add_late_image_item(menu, id[])
{
	SendMessageStr(menu, TAG("ADI2"), id);
}

/* @line 905 */
stock add_cube_item(menu, id[])
{
	SendMessageStr(menu, TAG("ADDC"), id);
}

/* @line 916 */
stock init_ring_menu(menu)
{
	SendMessageStr(menu, TAG("INIT"), "");
}

// "INIT"
/* @line 928 */
stock do_init()
{
	bSetup = 0;


	bLoadError = 0;


	iMaxMenuSize = count_group_tags("MENU", g_group_name);

	destroy_items();
	listRemoveAll();
	iMenuSize = 0;
	bInitialized = 0;
	bActive = 0;


	if(IsValidObject(objRing)) {
		Destroy(objRing); }
	objRing = CreatePlane(Self());


	objInfoBar = create_info_bar(Scene(0), bg_waku_r(), bg_waku_l(), flInfoBarSX, flInfoBarSY);

	g_bullet = create_bullet(Self());

	hide_info_bar(objInfoBar);

	Hide(objRing);
	SetOptionI(objRing, TAG("ALPH"), BLEND_ADD);
	SetColor(objRing, 1.0, 1.0, 1.0, 1.0);

	bFadeIn = 0;
	bFadeOut = 0;
	flRingAngle = 0.0;
}

/* @line 974 */
stock destroy_items()
{
	for(new i; i < iMenuSize; i++)
	{
		Destroy(get_cell(CELL_ROOT, i));

		Destroy(get_cell(CELL_OBJECT, i));
		Destroy(get_cell(CELL_PARTICLE, i));
		Destroy(get_cell(CELL_CRYSTAL, i));

		new info = get_cell(CELL_INFO, i);
		if(IsValidObject(info)) {
			Destroy(info);
		}
	}
}

/* @line 996 */
stock release_textures()
{
	printf("ReleaseTexture\n");
	for(new i; i < iMenuSize; i++)
	{

		new texture = get_cell(CELL_TEXTURE, i);
		if(0 != texture)
		{
			printf("Release Texture\n");
			imgReleaseTex(texture);
		}


		texture = get_cell(CELL_INFO_TEXTURE, i);
		if(0 != texture)
		{
			printf("Release Texture\n");
			imgReleaseTex(texture);
		}
	}
}

/* @line 1028 */
stock read_pos(id[], &Float:x, &Float:y, &Float:z)
{
	x = 0.0;
	y = 0.0;
	z = 0.0;
	new px[64];
	new py[64];
	new pz[64];
	get_tag_attr("MENU", id, "px", px, 64);
	get_tag_attr("MENU", id, "py", py, 64);
	get_tag_attr("MENU", id, "pz", pz, 64);

	if(0 != strlen(px)) {
		x = atof(px); }
	if(0 != strlen(py)) {
		y = atof(py); }
	if(0 != strlen(pz)) {
		z = atof(pz);
	}
}

/* @line 1057 */
stock read_rot(id[], &Float:x, &Float:y, &Float:z)
{
	x = 0.0;
	y = 0.0;
	z = 0.0;
	new rx[64];
	new ry[64];
	new rz[64];
	get_tag_attr("MENU", id, "rx", rx, 64);
	get_tag_attr("MENU", id, "ry", ry, 64);
	get_tag_attr("MENU", id, "rz", rz, 64);

	if(0 != strlen(rx)) {
		x = atof(rx); }
	if(0 != strlen(ry)) {
		y = atof(ry); }
	if(0 != strlen(rz)) {
		z = atof(rz);
	}
}

/* @line 1086 */
stock read_scale(id[], &Float:x, &Float:y, &Float:z)
{
	x = 1.0;
	y = 1.0;
	z = 1.0;
	new sx[64];
	new sy[64];
	new sz[64];
	get_tag_attr("MENU", id, "sx", sx, 64);
	get_tag_attr("MENU", id, "sy", sy, 64);
	get_tag_attr("MENU", id, "sz", sz, 64);

	if(0 != strlen(sx)) {
		x = atof(sx); }
	if(0 != strlen(sy)) {
		y = atof(sy); }
	if(0 != strlen(sz)) {
		z = atof(sz);
	}
}

/* @line 1114 */
stock read_angle(id[], &Float:angle)
{
	angle = 0.0;
	new value[64];
	get_tag_attr("MENU", id, "angle", value, 64);
	if(0 != strlen(value)) {
		angle = atof(value);
	}
}

/* @line 1133 */
stock read_color(id[], &Float:r, &Float:g, &Float:b, &Float:a)
{
	r = 1.0;
	g = 1.0;
	b = 1.0;
	a = 1.0;
	new vr[64];
	new vg[64];
	new vb[64];
	new va[64];
	get_tag_attr("MENU", id, "r", vr, 64);
	get_tag_attr("MENU", id, "g", vg, 64);
	get_tag_attr("MENU", id, "b", vb, 64);
	get_tag_attr("MENU", id, "a", va, 64);

	if(0 != strlen(vr)) {
		r = atof(vr); }
	if(0 != strlen(vg)) {
		g = atof(vg); }
	if(0 != strlen(vb)) {
		b = atof(vb); }
	if(0 != strlen(va)) {
		a = atof(va);
	}
}

/* @line 1164 */
stock Float:read_vibration(id[])
{
	new value[256];
	get_tag_attr("MENU", id, "vibrate", value, 256);
	if(0 != strlen(value)) {
		return atof(value); }
	return 0.0;
}

// "ADDL"
/* @line 1180 */
stock do_add_label(id[])
{
	new text[256];
	get_tag_attr("MENU", id, "value", text, 256);



	new root = CreateNull(Self());
	new arm = CreateNull(root);
	new Float:x;
	new Float:y;
	new Float:z;
	new Float:sx;
	new Float:sy;
	new Float:sz;
	new texture;
	new object = CreateLabel(Scene(0));
	new shadow = CreateLabel(object);
	new Float:vibration;
	new Float:phase_x = 2.0 * g_pi / 360.0 * random(360);
	new Float:phase_y = 2.0 * g_pi / 360.0 * random(360);
	new Float:rx;
	new Float:ry;
	new Float:rz;
	new Float:r;
	new Float:g;
	new Float:b;
	new Float:a;
	new particle = CreatePlane(Scene(0));
	new Float:angle;
	new type;

	new crystal;
	new crystal_x;
	new crystal_y;
	new crystal_z;
	new crystal_rx;
	new crystal_ry;
	new crystal_rz;
	new crystal_drx;
	new crystal_dry;
	new crystal_drz;
	new Float:spin = 1.0;
	new rff0;
	new rff1;
	new crystal_on;
	new half_turn;
	new info;
	new info_texture;
	new info_index;

	Hide(root);
	Hide(arm);
	Hide(object);
	Hide(shadow);
	Hide(particle);



	read_pos(id, x, y, z);
	read_rot(id, rx, ry, rz);
	read_scale(id, sx, sy, sz);
	read_angle(id, angle);
	read_color(id, r, g, b, a);

	vibration = read_vibration(id);


	SetPos(shadow, g_shadow_x, g_shadow_y, g_shadow_z, 0);


	if(!bShadow)
	{
		Destroy(shadow);
		shadow = 0;
	}
	// One cell for each CELL_*
	listAddLast(root);
	listAddLast(arm);
	listAddLast(x);
	listAddLast(y);
	listAddLast(z);
	listAddLast(sx);
	listAddLast(sy);
	listAddLast(sz);
	listAddLast(texture);
	listAddLast(object);
	listAddLast(shadow);
	listAddLast(vibration);
	listAddLast(phase_x);
	listAddLast(phase_y);
	listAddLast(rx);
	listAddLast(ry);
	listAddLast(rz);
	listAddLast(r);
	listAddLast(g);
	listAddLast(b);
	listAddLast(a);
	listAddLast(particle);
	listAddLast(angle);
	listAddLast(type);
	listAddLast(crystal);
	listAddLast(crystal_x);
	listAddLast(crystal_y);
	listAddLast(crystal_z);
	listAddLast(crystal_rx);
	listAddLast(crystal_ry);
	listAddLast(crystal_rz);
	listAddLast(crystal_drx);
	listAddLast(crystal_dry);
	listAddLast(crystal_drz);
	listAddLast(spin);
	listAddLast(rff0);
	listAddLast(rff1);
	listAddLast(crystal_on);
	listAddLast(half_turn);
	listAddLast(info);
	listAddLast(info_texture);
	listAddLast(info_index);



	SetOptionI(object, TAG("FONT"), FontID(0));
	SetOptionS(object, TAG("UTF8"), text);
	SetOptionI(object, TAG("FSIZ"), iFontSize);
	SetOptionI(object, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(object, TAG("HALN"), ALIGN_CENTER);
	SetColor(object, 1.0, 1.0, 1.0, 0.0);


	SetOptionI(shadow, TAG("FONT"), FontID(0));
	SetOptionS(shadow, TAG("UTF8"), text);
	SetOptionI(shadow, TAG("FSIZ"), iFontSize);
	SetOptionI(shadow, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(shadow, TAG("HALN"), ALIGN_CENTER);
	SetColor(shadow, 1.0, 1.0, 1.0, 1.0);


	SetLocalScale(particle, flParticleScale, flParticleScale, flParticleScale);
	SetColor(particle, 1.0, 1.0, 1.0, 1.0);
	SetOptionI(particle, TAG("ALPH"), BLEND_ADD);

	iMenuSize++;


	if(iMaxMenuSize == iMenuSize) {
		bSetup = 1;
	}
}

// "CHGL"
/* @line 1337 */
stock change_to_labels()
{
	printf("CHANGE LABEL MENU\n");
	new label;
	new shadow;
	new texture;
	new text[256];

	for(new i; i < iMenuSize; i++)
	{

		texture = get_cell(CELL_TEXTURE, i);
		imgReleaseTex(texture);

		label = get_cell(CELL_OBJECT, i);
		shadow = get_cell(CELL_SHADOW, i);

		if(IsValidObject(label)) { Destroy(label); }
		if(IsValidObject(shadow)) { Destroy(shadow); }


		get_group_tag_attr("MENU", g_group_name, i, "value", text, 256);
		label = CreateLabel(Scene(0));
		SetOptionI(label, TAG("FONT"), FontID(0));
		SetOptionS(label, TAG("UTF8"), text);
		SetOptionI(label, TAG("FSIZ"), iFontSize);
		SetOptionI(label, TAG("VALN"), ALIGN_CENTER);
		SetOptionI(label, TAG("HALN"), ALIGN_CENTER);
		SetColor(label, 1.0, 1.0, 1.0, 0.0);


		if(bShadow)
		{
			shadow = CreateLabel(label);
			SetOptionI(shadow, TAG("FONT"), FontID(0));
			SetOptionS(shadow, TAG("UTF8"), text);
			SetOptionI(shadow, TAG("FSIZ"), iFontSize);
			SetOptionI(shadow, TAG("VALN"), ALIGN_CENTER);
			SetOptionI(shadow, TAG("HALN"), ALIGN_CENTER);

			SetPos(shadow, g_shadow_x, g_shadow_y, g_shadow_z, 0);
			SetColor(shadow, 1.0, 1.0, 1.0, 0.0);
		}
		else {
			shadow = 0;
		}
		set_cell(CELL_OBJECT, i, label);
		set_cell(CELL_SHADOW, i, shadow);
	}


	bSetup = 1;
}

// "ADDI"
/* @line 1397 */
stock do_add_image(id[])
{
	printf("AddImageMenu()\n");

	new root = CreateNull(Self());
	new arm = CreateNull(root);
	new Float:x;
	new Float:y;
	new Float:z;
	new Float:sx;
	new Float:sy;
	new Float:sz;
	new texture;
	new object = CreatePlane(Scene(0));
	new shadow = CreatePlane(object);
	new Float:vibration;
	new Float:phase_x = 2.0 * g_pi / 360.0 * random(360);
	new Float:phase_y = 2.0 * g_pi / 360.0 * random(360);
	new Float:rx;
	new Float:ry;
	new Float:rz;
	new Float:r;
	new Float:g;
	new Float:b;
	new Float:a;
	new particle = CreatePlane(Scene(0));
	new Float:angle;
	new type = ITEM_IMAGE;

	new crystal;
	new crystal_x;
	new crystal_y;
	new crystal_z;
	new crystal_rx;
	new crystal_ry;
	new crystal_rz;
	new crystal_drx;
	new crystal_dry;
	new crystal_drz;
	new Float:spin = 1.0;
	new rff0;
	new rff1;
	new crystal_on;
	new half_turn;
	new info = CreatePlane(Scene(0));
	new info_texture;
	new info_index;

	Hide(root);
	Hide(arm);
	Hide(object);
	Hide(shadow);
	Hide(particle);

	Hide(info);


	SetPos(shadow, g_shadow_x, g_shadow_y, g_shadow_z, 0);



	new url[256];
	get_tag_attr("MENU", id, "src", url, 256);

	texture = load_kept_texture(url, 256, 256);
	if(0 != texture)
	{

		SetLocalScale(object, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
		SetTexture(object, texture, 0);
		SetColor(object, 1.0, 1.0, 1.0, 0.0);


		SetLocalScale(shadow, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
		SetTexture(shadow, texture, 0);
	}
	else {
		bLoadError = 1;
	}


	if(!bShadow)
	{
		if(IsValidObject(shadow)) {
			Destroy(shadow); }
		shadow = 0;
	}


	new info_url[256]; // a second image, about the item
	get_tag_attr("MENU", id, "info_img", info_url, 256);
	if(0 != strlen(info_url))
	{

		new value[256];
		new Float:info_x;
		new Float:info_y;
		new Float:info_z;


		get_tag_attr("MENU", id, "info_img_x", value, 256);
		if(0 != strlen(value)) {
			info_x = atof(value);
		}
		get_tag_attr("MENU", id, "info_img_y", value, 256);
		if(0 != strlen(value)) {
			info_y = atof(value);
		}
		get_tag_attr("MENU", id, "info_img_z", value, 256);
		if(0 != strlen(value)) {
			info_z = atof(value);
		}
		info_texture = load_kept_texture(info_url, 256, 256);
		if(0 != info_texture)
		{

			SetLocalScale(info, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
			SetTexture(info, info_texture, 0);
			SetPos(info, info_x, info_y, info_z, 0);
			SetColor(info, 1.0, 1.0, 1.0, 0.0);
		}
		else {
			Destroy(info);

			new info_text[256]; // or a text
			get_tag_attr("MENU", id, "info_label", info_text, 256);
			info = CreateLabel(Scene(0));
			SetOptionI(info, TAG("FONT"), FontID(0));
			SetOptionS(info, TAG("UTF8"), info_text);
			SetOptionI(info, TAG("FSIZ"), 16);
			SetOptionI(info, TAG("VALN"), ALIGN_CENTER);
			SetOptionI(info, TAG("HALN"), ALIGN_CENTER);
			SetPos(info, info_x, info_y, info_z, 0);
			SetColor(info, 1.0, 1.0, 1.0, 0.0);
			Hide(info);
		}
	} else {
		Destroy(info);
		info = 0;
	}


	read_pos(id, x, y, z);
	read_rot(id, rx, ry, rz);
	read_scale(id, sx, sy, sz);
	read_angle(id, angle);
	read_color(id, r, g, b, a);

	vibration = read_vibration(id);
	// One cell for each CELL_*
	listAddLast(root);
	listAddLast(arm);
	listAddLast(x);
	listAddLast(y);
	listAddLast(z);
	listAddLast(sx);
	listAddLast(sy);
	listAddLast(sz);
	listAddLast(texture);
	listAddLast(object);
	listAddLast(shadow);
	listAddLast(vibration);
	listAddLast(phase_x);
	listAddLast(phase_y);
	listAddLast(rx);
	listAddLast(ry);
	listAddLast(rz);
	listAddLast(r);
	listAddLast(g);
	listAddLast(b);
	listAddLast(a);
	listAddLast(particle);
	listAddLast(angle);
	listAddLast(type);
	listAddLast(crystal);
	listAddLast(crystal_x);
	listAddLast(crystal_y);
	listAddLast(crystal_z);
	listAddLast(crystal_rx);
	listAddLast(crystal_ry);
	listAddLast(crystal_rz);
	listAddLast(crystal_drx);
	listAddLast(crystal_dry);
	listAddLast(crystal_drz);
	listAddLast(spin);
	listAddLast(rff0);
	listAddLast(rff1);
	listAddLast(crystal_on);
	listAddLast(half_turn);
	listAddLast(info);
	listAddLast(info_texture);
	listAddLast(info_index);












	new width[256];
	new height[256];
	new Float:w; // not read, as h
	new Float:h;
	get_tag_attr("MENU", id, "width", width, 256);
	get_tag_attr("MENU", id, "height", height, 256);

	if(0 != strlen(width)) {
		w = atof(width); }
	if(0 != strlen(height)) {
		h = atof(height);
	}




	SetLocalScale(particle, flParticleScale, flParticleScale, flParticleScale);
	SetColor(particle, 1.0, 1.0, 1.0, 1.0);
	SetOptionI(particle, TAG("ALPH"), BLEND_ADD);

	iMenuSize++;


	if(iMaxMenuSize == iMenuSize) {
		bSetup = 1;
	}
}

// Until they are loaded
/* @line 1634 */
stock load_near_images(menu)
{
	SetPubVar(menu, "bSetup", 0);

	SendMessage(menu, TAG("LDT4"), 0, 0, 0, 0);
	while(!GetPubVar(menu, "bSetup")) {
		sleep;
	}
}

// "LDT4": for the items up to four steps away; takes the others off
/* @line 1649 */
stock do_load_images()
{
	new url[256];
	new object;
	new texture;

	for(new i; i < iMenuSize; i++)
	{

		if(get_item_distance(i) <= 4)
		{
			object = get_cell(CELL_OBJECT, i);
			texture = get_cell(CELL_TEXTURE, i);
			if(0 == texture)
			{
				Destroy(object);

				get_group_tag_attr("MENU", g_group_name, i, "src", url, 256);
				if(load_image(object, Scene(0), url))
				{

					set_cell(CELL_OBJECT, i, object);
					texture = 1; // there is one
					set_cell_texture(CELL_TEXTURE, i, texture);
				}
				else {
					Destroy(object);
					new title[256];
					get_group_tag_attr("MENU", g_group_name, i, "title1", title, 256);
					object = CreateLabel(Scene(0));
					SetColor(object, 1.0, 1.0, 1.0, 0.0);
					SetOptionI(object, TAG("FONT"), FontID(0));
					SetOptionS(object, TAG("UTF8"), title);
					SetOptionI(object, TAG("FSIZ"), 20);
					SetOptionI(object, TAG("VALN"), ALIGN_CENTER);
					SetOptionI(object, TAG("HALN"), ALIGN_CENTER);
					set_cell(CELL_OBJECT, i, object);
					texture = 1;
					set_cell_texture(CELL_TEXTURE, i, texture); }
			}
		}
		else
		{
			object = get_cell(CELL_OBJECT, i);
			texture = get_cell(CELL_TEXTURE, i);
			if(0 != texture) // too far
			{
				Destroy(object);
				object = CreateNull(Scene(0));
				texture = 0;
				set_cell(CELL_OBJECT, i, object);
				set_cell_texture(CELL_TEXTURE, i, texture);
			}
		}
	}
	bSetup = 1;
}

// Steps from the selected item, on the shorter side
/* @line 1714 */
stock get_item_distance(item)
{
	new up;
	new down;


	new index = iSelectIndex;
	for(new i; i < iMenuSize; i++)
	{
		if(item == index)
		{
			up = i;
			break;
		}

		index++;
		if(index >= iMenuSize) {
			index = 0;
		}
	}

	index = iSelectIndex;
	for(new j; j < iMenuSize; j++)
	{
		if(item == index)
		{
			down = j;
			break;
		}

		index--;
		if(index < 0) {
			index = iMenuSize - 1;
		}
	}
	if(up > down) {
		return down; }
	return up;
}

// "ADI2"
/* @line 1760 */
stock do_add_late_image(id[])
{
	printf("AddImageMenu()\n");

	new root = CreateNull(Self());
	new arm = CreateNull(root);
	new Float:x;
	new Float:y;
	new Float:z;
	new Float:sx;
	new Float:sy;
	new Float:sz;
	new texture;
	new object = CreateNull(Scene(0));
	new shadow;
	new Float:vibration;
	new Float:phase_x = 2.0 * g_pi / 360.0 * random(360);
	new Float:phase_y = 2.0 * g_pi / 360.0 * random(360);
	new Float:rx;
	new Float:ry;
	new Float:rz;
	new Float:r;
	new Float:g;
	new Float:b;
	new Float:a;
	new particle;
	new Float:angle;
	new type = ITEM_IMAGE;
	new crystal;
	new crystal_x;
	new crystal_y;
	new crystal_z;
	new crystal_rx;
	new crystal_ry;
	new crystal_rz;
	new crystal_drx;
	new crystal_dry;
	new crystal_drz;
	new Float:spin = 1.0;
	new rff0;
	new rff1;
	new crystal_on;
	new half_turn;
	new info;
	new info_texture;
	new info_index;

	Hide(root);
	Hide(arm);






	read_pos(id, x, y, z);
	read_rot(id, rx, ry, rz);
	read_scale(id, sx, sy, sz);
	read_angle(id, angle);
	read_color(id, r, g, b, a);

	vibration = read_vibration(id);
	// One cell for each CELL_*
	listAddLast(root);
	listAddLast(arm);
	listAddLast(x);
	listAddLast(y);
	listAddLast(z);
	listAddLast(sx);
	listAddLast(sy);
	listAddLast(sz);
	listAddLast(texture);
	listAddLast(object);
	listAddLast(shadow);
	listAddLast(vibration);
	listAddLast(phase_x);
	listAddLast(phase_y);
	listAddLast(rx);
	listAddLast(ry);
	listAddLast(rz);
	listAddLast(r);
	listAddLast(g);
	listAddLast(b);
	listAddLast(a);
	listAddLast(particle);
	listAddLast(angle);
	listAddLast(type);
	listAddLast(crystal);
	listAddLast(crystal_x);
	listAddLast(crystal_y);
	listAddLast(crystal_z);
	listAddLast(crystal_rx);
	listAddLast(crystal_ry);
	listAddLast(crystal_rz);
	listAddLast(crystal_drx);
	listAddLast(crystal_dry);
	listAddLast(crystal_drz);
	listAddLast(spin);
	listAddLast(rff0);
	listAddLast(rff1);
	listAddLast(crystal_on);
	listAddLast(half_turn);
	listAddLast(info);
	listAddLast(info_texture);
	listAddLast(info_index);












	new width[256];
	new height[256];
	new Float:w; // not read, as h
	new Float:h;
	get_tag_attr("MENU", id, "width", width, 256);
	get_tag_attr("MENU", id, "height", height, 256);

	if(0 != strlen(width)) {
		w = atof(width); }
	if(0 != strlen(height)) {
		h = atof(height);
	}


	iMenuSize++;


	if(iMaxMenuSize == iMenuSize) {
		bSetup = 1;
	}
}

// "ADDC"
/* @line 1904 */
stock do_add_cube(id[])
{
	printf("AddCubeMenu()\n");


	new text[256];
	get_tag_attr("MENU", id, "value", text, 256);


	new root = CreateNull(Self());
	new arm = CreateNull(root);
	new Float:x;
	new Float:y;
	new Float:z;
	new Float:sx;
	new Float:sy;
	new Float:sz;
	new texture;
	new object = CreateLabel(Scene(0));

	new shadow;
	new Float:vibration;
	new Float:phase_x = 2.0 * g_pi / 360.0 * random(360);
	new Float:phase_y = 2.0 * g_pi / 360.0 * random(360);
	new Float:rx;
	new Float:ry;
	new Float:rz;
	new Float:r;
	new Float:g;
	new Float:b;
	new Float:a;

	new particle;
	new Float:angle;
	new type = ITEM_CUBE;
	new crystal = CreateCrystal(Scene(0));




	new crystal_x;
	new Float:crystal_y = 100.0;
	new crystal_z;
	new Float:crystal_rx = 0.001 * random(1000);
	new Float:crystal_ry = 0.001 * random(1000);
	new Float:crystal_rz = 0.001 * random(1000);
	new Float:crystal_drx = 0.00001 * random(1000);
	new Float:crystal_dry = 0.00001 * random(1000);
	new Float:crystal_drz = 0.00001 * random(1000);
	new Float:spin = 1.0;
	new Float:rff0 = 1.0;
	new Float:rff1 = 1.0;
	new crystal_on = 1;
	new half_turn;
	new info;
	new info_texture;
	new info_index;

	Hide(root);
	Hide(arm);
	Hide(object);

	Hide(crystal);

	read_pos(id, x, y, z);
	read_rot(id, rx, ry, rz);
	read_scale(id, sx, sy, sz);
	read_angle(id, angle);
	read_color(id, r, g, b, a);

	vibration = read_vibration(id);
	// One cell for each CELL_*
	listAddLast(root);
	listAddLast(arm);
	listAddLast(x);
	listAddLast(y);
	listAddLast(z);
	listAddLast(sx);
	listAddLast(sy);
	listAddLast(sz);
	listAddLast(texture);
	listAddLast(object);
	listAddLast(shadow);
	listAddLast(vibration);
	listAddLast(phase_x);
	listAddLast(phase_y);
	listAddLast(rx);
	listAddLast(ry);
	listAddLast(rz);
	listAddLast(r);
	listAddLast(g);
	listAddLast(b);
	listAddLast(a);
	listAddLast(particle);
	listAddLast(angle);
	listAddLast(type);
	listAddLast(crystal);
	listAddLast(crystal_x);
	listAddLast(crystal_y);
	listAddLast(crystal_z);
	listAddLast(crystal_rx);
	listAddLast(crystal_ry);
	listAddLast(crystal_rz);
	listAddLast(crystal_drx);
	listAddLast(crystal_dry);
	listAddLast(crystal_drz);
	listAddLast(spin);
	listAddLast(rff0);
	listAddLast(rff1);
	listAddLast(crystal_on);
	listAddLast(half_turn);
	listAddLast(info);
	listAddLast(info_texture);
	listAddLast(info_index);


	SetOptionI(object, TAG("FONT"), FontID(0));
	SetOptionS(object, TAG("UTF8"), text);
	SetOptionI(object, TAG("FSIZ"), iFontSize);
	SetOptionI(object, TAG("VALN"), ALIGN_CENTER);

	SetOptionI(object, TAG("HALN"), ALIGN_CENTER);


	SetLocalScale(crystal, 70.0, 70.0, 70.0);

	SetOptionF(crystal, TAG("RFF0"), 0.0);
	SetOptionF(crystal, TAG("RFF1"), 0.0);

	SetRot(crystal, 0.0, 0.0, 0.0, 0, 0);

	SetColor(object, 1.0, 1.0, 1.0, 0.0);
	SetColor(crystal, 1.0, 1.0, 1.0, 0.0);



	iMenuSize++;


	if(iMaxMenuSize == iMenuSize) {
		bSetup = 1;
	}
}

/* @line 2053 */
stock setup_ring_menu(menu)
{
	SendMessageStr(menu, TAG("SETUP"), "");
}

// "SETUP"
/* @line 2066 */
stock do_setup()
{
	set_ring_size();
	place_items();
	set_ring_textures();
	bInitialized = 1;
}

/* @line 2081 */
stock set_item_rots()
{
	new object;
	for(new i; i < iMenuSize; i++)
	{
		new place = i - iSelectIndex;
		if(place < 0) {
			place = iMenuSize + place;
		}
		object = get_cell(CELL_OBJECT, i);
		SetRot(object, Float:get_cell(CELL_RX, place), Float:get_cell(CELL_RY, place), Float:get_cell(CELL_RZ,
				place), 0, 0);
	}
}

/* @line 2104 */
stock set_item_scales()
{
	new object;
	for(new i; i < iMenuSize; i++)
	{
		new place = i - iSelectIndex;
		if(place < 0) {
			place = iMenuSize + place;
		}
		object = get_cell(CELL_OBJECT, i);
		SetScale(object, Float:get_cell(CELL_SX, place), Float:get_cell(CELL_SY, place), Float:get_cell(CELL_SZ,
				place));
	}
}

/* @line 2127 */
stock set_item_colors()
{
	new object;
	for(new i; i < iMenuSize; i++)
	{
		new place = i - iSelectIndex;
		if(place < 0) {
			place = iMenuSize + place;
		}
		object = get_cell(CELL_OBJECT, i);
		SetColor(object, Float:get_cell(CELL_R, place), Float:get_cell(CELL_G, place), Float:get_cell(CELL_B,
				place), Float:get_cell(CELL_A, place));
	}
}

/* @line 2152 */
stock set_ring_size()
{
	SetLocalScale(objRing, flRingScaleX, flRingScaleY, 1.0);
	update_ring(1);
}

// The items turn: each one takes the cells of its place
/* @line 2171 */
stock place_items()
{
	for(new i; i < iMenuSize; i++)
	{
		new place = i - iSelectIndex;
		if(place < 0) {
			place = iMenuSize + place;
		}
		new object = get_cell(CELL_OBJECT, i);
		new arm = get_cell(CELL_ARM, i);
		new root = get_cell(CELL_ROOT, i);


		SetRot(root, 0.0, 0.0, Float:get_cell(CELL_ANGLE, place), 0, 0);


		new Float:x = Float:get_cell(CELL_X, place);
		new Float:y = Float:get_cell(CELL_Y, place);
		new Float:z = Float:get_cell(CELL_Z, place);
		SetPos(arm, x, flRadius + y, z, root);


		new Float:pos[3];
		GetPos(arm, pos[0], pos[1], pos[2], Scene(0));
		SetPos(object, pos[0], pos[1], pos[2], Scene(0));


		new Float:vibration = Float:get_cell(CELL_VIBRATION, place);
		new Float:phase_x = Float:get_cell(CELL_PHASE_X, place);
		new Float:phase_y = Float:get_cell(CELL_PHASE_Y, place);
		SetPos(object, pos[0] + sin(phase_x) * vibration, pos[1] + 0.5 * (cos(phase_y) * vibration), pos[2],
				Scene(0));
	}
}

/* @line 2212 */
stock set_ring_textures()
{
	SetTexture(objRing, texIdRing, 0);

	for(new i; i < iMenuSize; i++)
	{
		new particle = get_cell(CELL_PARTICLE, i);
		if(IsValidObject(particle)) {
			SetTexture(particle, texIdParticle, 0);
		}
	}
}

/* @line 2232 */
stock get_cell(cell, item)
{
	new index = item * CELL_MAX + cell;

	return listGetAt(index);
}

/* @line 2266 */
stock set_cell(cell, item, value)
{
	new index = item * CELL_MAX + cell;
	listRemoveAt(index);
	if(index < listSize())
	{
		listInsert(index, value);
	} else {
		listAddLast(value);
	}
}

/* @line 2286 */
stock set_cell_float(cell, item, value)
{
	new index = item * CELL_MAX + cell;
	listRemoveAt(index);
	if(index < listSize())
	{
		listInsert(index, value);
	} else {
		listAddLast(value);
	}
}

/* @line 2306 */
stock set_cell_flag(cell, item, value)
{
	new index = item * CELL_MAX + cell;
	listRemoveAt(index);
	if(index < listSize())
	{
		listInsert(index, value);
	} else {
		listAddLast(value);
	}
}

/* @line 2326 */
stock set_cell_texture(cell, item, value)
{
	new index = item * CELL_MAX + cell;
	listRemoveAt(index);
	if(index < listSize())
	{
		listInsert(index, value);
	} else {
		listAddLast(value);
	}
}

// At each frame
/* @line 2348 */
stock update_items()
{
	new Float:vibration;
	new Float:phase_x;
	new Float:phase_y;


	new Float:pos[3];
	for(new i; i < iMenuSize; i++)
	{
		new place = i - iSelectIndex;
		if(place < 0) {
			place = iMenuSize + place;
		}
		new arm = get_cell(CELL_ARM, i);
		new object = get_cell(CELL_OBJECT, i);
		new particle = get_cell(CELL_PARTICLE, i);

		GetPos(arm, pos[0], pos[1], pos[2], Scene(0));
		SetPos(object, pos[0], pos[1], pos[2], Scene(0));

		if(IsValidObject(particle)) {
			SetPos(particle, pos[0], pos[1], pos[2], Scene(0));
		}


		vibration = Float:get_cell(CELL_VIBRATION, place);
		phase_x = Float:get_cell(CELL_PHASE_X, place);
		phase_y = Float:get_cell(CELL_PHASE_Y, place);
		SetPos(object, pos[0] + sin(phase_x) * vibration, pos[1] + 0.5 * (cos(phase_y) * vibration), pos[2], Scene(0)); // they float around their places
		phase_x = 0.02 + phase_x;
		phase_y = 0.01 + phase_y;
		set_cell_float(CELL_PHASE_X, place, phase_x);
		set_cell_float(CELL_PHASE_Y, place, phase_y);


		// The crystal follows, and turns
		if(get_cell(CELL_TYPE, i) == ITEM_CUBE)
		{
			GetPos(object, pos[0], pos[1], pos[2], Scene(0));
			new crystal = get_cell(CELL_CRYSTAL, i);

			new Float:x = Float:get_cell(CELL_CRYSTAL_X, i);
			new Float:y = Float:get_cell(CELL_CRYSTAL_Y, i);
			new Float:z = Float:get_cell(CELL_CRYSTAL_Z, i);
			SetPos(crystal, pos[0] + x, pos[1] + y, pos[2] + z, Scene(0));

			new Float:rx = Float:get_cell(CELL_CRYSTAL_RX, i);
			new Float:ry = Float:get_cell(CELL_CRYSTAL_RY, i);
			new Float:rz = Float:get_cell(CELL_CRYSTAL_RZ, i);
			new Float:drx = Float:get_cell(CELL_CRYSTAL_DRX, i);
			new Float:dry = Float:get_cell(CELL_CRYSTAL_DRY, i);
			new Float:drz = Float:get_cell(CELL_CRYSTAL_DRZ, i);
			new Float:spin = Float:get_cell(CELL_SPIN, i);
			rx = rx + drx * spin;
			ry = ry + dry * spin;
			rz = rz + drz * spin;
			spin = spin - 0.1; // it slows down after a move
			if(spin < 1.0) {
				spin = 1.0; }
			set_cell_float(CELL_SPIN, i, spin);
			set_cell_float(CELL_CRYSTAL_RX, i, rx);
			set_cell_float(CELL_CRYSTAL_RY, i, ry);
			set_cell_float(CELL_CRYSTAL_RZ, i, rz);
			SetRot(crystal, rx, ry, rz, 0, 0);
		}
	}



	finish_turns();


	update_ring(0);


	hide_transparent_items();
}

/* @line 2428 */
stock hide_transparent_items()
{
	new Float:color[4];
	new object;
	for(new i; i < iMenuSize; i++)
	{
		object = get_cell(CELL_OBJECT, i);
		GetColor(object, color[0], color[1], color[2], color[3]);
		if(color[3] < 0.01) {
			Hide(object);
		} else {
			Show(object);
		}
	}
}

// The second half of the turns of 180 degrees or more
/* @line 2443 */
stock finish_turns()
{
	new root;
	for(new i; i < iMenuSize; i++)
	{
		new half = get_cell(CELL_HALF_TURN, i);
		if(half)
		{
			root = get_cell(CELL_ROOT, i);
			if(ANIM_DONE == AnimGetState(root, ANIM_ROTATE))
			{

				new place = i - iSelectIndex;
				if(place < 0) {
					place = iMenuSize + place;
				}
				new Float:angle = Float:get_cell(CELL_ANGLE, place);
				AnimRotate(root, 0.0, 0.0, angle, 200.0, 0.0, ANIM_FUNC_EXPONENT, 0);
				set_cell_flag(CELL_HALF_TURN, i, 0);
			}
		}
	}
}

// The ring swings a little
/* @line 2468 */
stock update_ring(still)
{
	static Float:phase;
	if(!bFadeOut && !bFadeIn && !still)
	{
		phase = phase + flRingAngle;
		flRingAngle = 0.001 + flRingAngle;
		if(flRingAngle >= 0.02) { // the swing starts slowly
			flRingAngle = 0.02;
		}
		if(0 == random(100) && bRingEffect) // now and then a ring of light
		{
			new Float:unused = 1.0 + random(1000) / 1000.0;
			add_ring_effect(Self(), texIdRing, flRingScaleX, flRingScaleY, 1.1, 1.1, 1000.0, 0.0);
			bg_play_se(PSE_RING_LIGHT, 10);
		}
	}


	SetRot(objRing, 0.04 * cos(phase), 0.02 * sin(phase), 0.0, 0, 0);
}

/* @line 2524 */
stock show_items()
{
	Show(objRing);
	for(new i; i < iMenuSize; i++)
	{
		new object = get_cell(CELL_OBJECT, i);
		Show(object);

		new shadow = get_cell(CELL_SHADOW, i);
		if(IsValidObject(shadow)) {
			Show(shadow);
		}
		new particle = get_cell(CELL_PARTICLE, i);





		if(IsValidObject(shadow) && bShadow) { // redundant as written
			Show(shadow);
		}
		if(IsValidObject(particle)) {
			Show(particle);
		}
	}
}

/* @line 2556 */
stock hide_crystals()
{
	for(new i; i < iMenuSize; i++)
	{
		new crystal = get_cell(CELL_CRYSTAL, i);
		if(IsValidObject(crystal)) {
			Hide(crystal);
		}
	}
}

/* @line 2572 */
stock show_crystals()
{
	for(new i; i < iMenuSize; i++)
	{
		new crystal = get_cell(CELL_CRYSTAL, i);
		if(IsValidObject(crystal)) {
			Show(crystal);
		}
	}
}

/* @line 2588 */
stock set_items_transparent()
{
	new Float:color[4];
	GetColor(objRing, color[0], color[1], color[2], color[3]);
	SetColor(objRing, color[0], color[1], color[2], 0.0);

	for(new i; i < iMenuSize; i++)
	{
		new object = get_cell(CELL_OBJECT, i);
		GetColor(object, color[0], color[1], color[2], color[3]);
		SetColor(object, color[0], color[1], color[2], 0.0);

		new shadow = get_cell(CELL_SHADOW, i);
		if(IsValidObject(shadow)) {
			SetColor(shadow, g_shadow_r, g_shadow_g, g_shadow_b, 0.0);
		}

		new particle = get_cell(CELL_PARTICLE, i);
		if(IsValidObject(particle))
		{
			GetColor(particle, color[0], color[1], color[2], color[3]);
			SetColor(particle, color[0], color[1], color[2], 0.0);
		}

		new crystal = get_cell(CELL_CRYSTAL, i);
		if(IsValidObject(crystal))
		{
			GetColor(crystal, color[0], color[1], color[2], color[3]);
			SetColor(crystal, color[0], color[1], color[2], 0.0);
		}
	}
}

/* @line 2656 */
stock fade_in_ring_menu(menu)
{
	SendMessageStr(menu, TAG("FIN"), "");
}

// "FIN"
/* @line 2668 */
stock do_fade_in()
{
	bFadeIn = 1;

	switch(iFadeInType) {

		case 0: { fade_in_type0(); }
		case 1: { fade_in_type1(); }
		case 2: { fade_in_type2(); }
	}
	bFadeIn = 0;
}

// Lights first, then three rings from each item
/* @line 2687 */
stock fade_in_items()
{
	new root;
	for(new i; i < iMenuSize; i++)
	{
		root = get_cell(CELL_ROOT, i);
		add_lights_effect(root, flRadius);
	}

	anim_item_colors(1000.0, 1500.0);

	wait_ms(1250);

	bg_play_se(PSE_ITEMS, 96);


	new arm;
	for(new j; j < iMenuSize; j++)
	{
		arm = get_cell(CELL_ARM, j);
		add_ring_along(arm, bg_small_ring_texture(), 100.0, 100.0, 5.0, 5.0, 2000.0, 0.0);
	}
	wait_ms(100);
	for(new k; k < iMenuSize; k++)
	{
		arm = get_cell(CELL_ARM, k);
		add_ring_along(arm, bg_small_ring_texture(), 100.0, 100.0, 5.0, 5.0, 2000.0, 0.0);
	}
	wait_ms(200);
	for(new n; n < iMenuSize; n++)
	{
		arm = get_cell(CELL_ARM, n);
		add_ring_along(arm, bg_small_ring_texture(), 100.0, 100.0, 5.0, 5.0, 2000.0, 0.0);
	}
}

// The text about the selected item, in the info bar
/* @line 2730 */
stock open_info(delay)
{
	if(IsValidObject(objInfoBar)) {
		Destroy(objInfoBar);
	}

	objInfoBar = create_info_bar(Scene(0), bg_waku_r(), bg_waku_l(), flInfoBarSX, flInfoBarSY); hide_info_bar(objInfoBar);


	SetColor(objInfoBar, flInfoBarR, flInfoBarG, flInfoBarB, 1.0);
	SetPos(objInfoBar, flInfoBarX, flInfoBarY, flInfoBarZ, 0);


	new which = get_cell(CELL_INFO_INDEX, iSelectIndex);

	new text[256];

	switch(which) {


		case 0: { get_group_tag_attr("MENU", g_group_name, iSelectIndex, "info1", text, 256); }

		case 1: { get_group_tag_attr("MENU", g_group_name, iSelectIndex, "info2", text, 256); }
	}

	if(0 == strlen(text))
	{
		hide_info_bar(objInfoBar);
		return;
	}



	set_info_bar_text(objInfoBar, text);
	set_info_bar_font_size(objInfoBar, iInfoBarFontSize);
	set_info_bar_width(objInfoBar, iInfoBarWidth);
	open_info_bar(objInfoBar, delay);
}

// The same, without the brackets that open; delay is not read
/* @line 2775 */
stock fade_in_info(delay)
{
	if(IsValidObject(objInfoBar)) {
		Destroy(objInfoBar);
	}

	objInfoBar = create_info_bar(Scene(0), bg_waku_r(), bg_waku_l(), flInfoBarSX, flInfoBarSY); hide_info_bar(objInfoBar);


	SetColor(objInfoBar, flInfoBarR, flInfoBarG, flInfoBarB, 1.0);
	SetPos(objInfoBar, flInfoBarX, flInfoBarY, flInfoBarZ, 0);


	new which = get_cell(CELL_INFO_INDEX, iSelectIndex);

	new text[256];

	switch(which) {


		case 0: { get_group_tag_attr("MENU", g_group_name, iSelectIndex, "info1", text, 256); }

		case 1: { get_group_tag_attr("MENU", g_group_name, iSelectIndex, "info2", text, 256); }
	}

	if(0 == strlen(text))
	{
		hide_info_bar(objInfoBar);
		return;
	}

	show_info_bar(objInfoBar);

	set_info_bar_text(objInfoBar, text);
	set_info_bar_font_size(objInfoBar, iInfoBarFontSize);
	set_info_bar_width(objInfoBar, iInfoBarWidth);
	fade_in_info_bar(objInfoBar);
}

// The other text of the item, if it has one
/* @line 2820 */
stock next_info(item)
{
	new which = get_cell(CELL_INFO_INDEX, item);


	which++;
	if(which >= INFO_MAX) {
		which = 0;
	}
	new text[256];

	switch(which)
	{
		case 0:
		{
			get_group_tag_attr("MENU", g_group_name, item, "info1", text, 256);
		}
		case 1:
		{

			get_group_tag_attr("MENU", g_group_name, item, "info2", text, 256);
		}
	}


	if(0 == strlen(text)) {
		return;
	}
	set_cell(CELL_INFO_INDEX, item, which);


	if(item == iSelectIndex) {
		open_info(0);
	}
}

// Fade in type 1: where each place is, and its color
new Float:g_angles1[PLACE1_MAX] = {-3.05, -2.65, -2.0, -1.0, 0.0, 1.7, 1.9, 2.0, 2.8};
new g_x1[PLACE1_MAX]; // always 0
new Float:g_y1[PLACE1_MAX] = {520.0, 350.0, 500.0, 500.0, 300.0, 600.0, 600.0, 600.0, 300.0};
new Float:g_z1[PLACE1_MAX] = {100.0, -90.0, -90.0, -90.0, -90.0, -90.0, -90.0, -90.0, -90.0};
new Float:g_r1[PLACE1_MAX] = {1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0};
new Float:g_g1[PLACE1_MAX] = {1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0};
new Float:g_b1[PLACE1_MAX] = {0.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0};
new Float:g_a1[PLACE1_MAX] = {1.0, 1.0, 1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0};

// The same for type 2
new Float:g_angles2[PLACE2_MAX] = {-3.14, -2.7, -2.4, 0.0, 2.4, 2.7};
new g_x2[8]; // always 0
new Float:g_y2[PLACE2_MAX] = {0.0, -300.0, -200.0, 500.0, -200.0, -300.0};
new Float:g_z2[PLACE2_MAX] = {80.0, 50.0, 50.0, 0.0, -50.0};
new Float:g_r2[PLACE2_MAX] = {1.0, 0.5, 0.2, 0.0, 0.2, 0.5};
new Float:g_g2[PLACE2_MAX] = {1.0, 0.5, 0.2, 0.0, 0.2, 0.5};
new Float:g_b2[PLACE2_MAX] = {1.0, 0.5, 0.2, 0.0, 0.2, 0.5};
new Float:g_a2[PLACE2_MAX] = {1.0, 1.0, 1.0, 0.0, 1.0, 1.0};

/* @line 2863 */
stock fade_in_type0()
{
	if(bActive) {
		return;
	}
	place_items();
	set_item_scales();
	set_item_colors();
	set_item_rots();
	set_items_transparent();
	show_items();

	new Float:color[4];
	GetColor(objRing, color[0], color[1], color[2], color[3]);
	AnimColor(objRing, color[0], color[1], color[2], 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);

	fade_in_items();
	wait_ms(1000);

	fade_in_info_image(1000.0, 0);


	open_info(0);


	new object = get_cell(CELL_OBJECT, iSelectIndex);
	launch_bullet(g_bullet, object, get_other_object(iSelectIndex)); // from the selected item to any other one

	clear_messages();
	bActive = 1;
}

// From 8 items on, those at the back share the seventh place, a little apart
/* @line 2910 */
stock set_places_type1()
{
	switch(iMenuSize)
	{
		case 1:
		{
			set_place_type1(0, 0);
			return;
		}
		case 2:
		{

			set_place_type1(0, 0);
			set_place_type1(1, 1);
			return;
		}
		case 3:
		{

			set_place_type1(0, 0);
			set_place_type1(1, 1);
			set_place_type1(2, 2);
			return;
		}
		case 4:
		{

			set_place_type1(0, 0);
			set_place_type1(1, 1);
			set_place_type1(2, 2);
			set_place_type1(3, 4);
			return;
		}
		case 5:
		{

			set_place_type1(0, 0);
			set_place_type1(1, 1);
			set_place_type1(2, 2);
			set_place_type1(3, 4);
			set_place_type1(4, 5);
			return;
		}
		case 6:
		{

			set_place_type1(0, 0);
			set_place_type1(1, 1);
			set_place_type1(2, 2);
			set_place_type1(3, 3);
			set_place_type1(4, 4);
			set_place_type1(5, 5);
			return;
		}
		case 7:
		{

			set_place_type1(0, 0);
			set_place_type1(1, 1);
			set_place_type1(2, 2);
			set_place_type1(3, 3);
			set_place_type1(4, 4);
			set_place_type1(5, 5);
			set_place_type1(6, 6);
			return;
		}
	}


	if(iMenuSize >= 8)
	{
		set_place_type1(0, 0);
		set_place_type1(1, 1);
		set_place_type1(2, 2);
		set_place_type1(3, 3);
		set_place_type1(4, 4);
		set_place_type1(5, 5);
		for(new i; i < iMenuSize - 7; i++) {
			set_place_type1_back(i + PLACE1_BACK, i); }
		set_place_type1(iMenuSize - 2, 7);
		set_place_type1(iMenuSize - 1, 8);
	}
}

/* @line 2994 */
stock set_place_type1_back(item, n)
{
	set_cell_float(CELL_X, item, g_x1[PLACE1_BACK]);
	set_cell_float(CELL_Y, item, g_y1[PLACE1_BACK]);
	set_cell_float(CELL_Z, item, g_z1[PLACE1_BACK]);
	set_cell_float(CELL_ANGLE, item, g_angles1[PLACE1_BACK] + 0.01 * n);

	set_cell_float(CELL_R, item, g_r1[PLACE1_BACK]);
	set_cell_float(CELL_G, item, g_g1[PLACE1_BACK]);
	set_cell_float(CELL_B, item, g_b1[PLACE1_BACK]);
	set_cell_float(CELL_A, item, g_a1[PLACE1_BACK]);
	set_cell_flag(CELL_CRYSTAL_ON, item, 0);
}

/* @line 3008 */
stock set_place_type1(item, place)
{
	set_cell_float(CELL_X, item, g_x1[place]);
	set_cell_float(CELL_Y, item, g_y1[place]);
	set_cell_float(CELL_Z, item, g_z1[place]);
	set_cell_float(CELL_ANGLE, item, g_angles1[place]);
	set_cell_float(CELL_R, item, g_r1[place]);
	set_cell_float(CELL_G, item, g_g1[place]);
	set_cell_float(CELL_B, item, g_b1[place]);
	set_cell_float(CELL_A, item, g_a1[place]);
	set_cell_flag(CELL_CRYSTAL_ON, item, 1);
}

/* @line 3021 */
stock fade_in_type1()
{
	if(bActive) {
		return;
	}
	set_places_type1();
	place_items();
	set_item_scales();
	set_item_colors();
	set_item_rots();
	set_items_transparent();
	show_items();


	new Float:color[4];
	GetColor(objRing, color[0], color[1], color[2], color[3]);
	AnimColor(objRing, color[0], color[1], color[2], 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);


	new Float:pos[3];
	new Float:rot[3];
	GetPos(Self(), pos[0], pos[1], pos[2], 0);
	GetRot(Self(), rot[0], rot[1], rot[2], 0, 0);
	// The ring comes from far away
	SetPos(Self(), 3000.0 + pos[0], pos[1], pos[2] - 6000.0, Scene(0));
	SetRot(Self(), rot[0] + g_pi, rot[0] + g_pi, rot[2] + g_pi, 0, 0);

	AnimMoveLine(Self(), pos[0], pos[1], pos[2], 1000.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimRotate(Self(), rot[0], rot[1], rot[2], 1000.0, 0.0, ANIM_FUNC_EXPONENT, 0);
	// And leaves a trail
	for(new i; i < 100; i++)
	{
		add_particle_plane(objRing, bg_ring_texture(), flRingScaleX, flRingScaleY);
		sleep;
	}

	wait_ms(1000);

	anim_item_colors(1000.0, 0.0);


	fade_in_info(0);

	show_crystals();


	new crystal;
	new Float:rff0;
	new Float:rff1;

	for(new j; j < iMenuSize; j++)
	{
		crystal = get_cell(CELL_CRYSTAL, j);

		rff0 = Float:get_cell(CELL_RFF0, j);
		rff1 = Float:get_cell(CELL_RFF0, j); // CELL_RFF0 again, the two are equal
		anim_refraction(crystal, rff0, rff1, 2000.0, 0);


		if(j == iSelectIndex) {
			AnimColor(crystal, 0.0, 0.0, 1.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
		} else {
			AnimColor(crystal, 0.0, 0.0, 0.1, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}

	new timer = CreateNull(Scene(0));
	AnimTimerManager(timer, 2000.0, 0.0, ANIM_FUNC_LINEAR);

	while(AnimDoTimer(timer, ANIM_TIMER) < 0.9)
	{
		update_items();
		sleep;
	}
	Destroy(timer);

	clear_messages();
	bActive = 1;
}

// From 6 items on, those at the back are all at the fourth place
/* @line 3115 */
stock set_places_type2()
{
	switch(iMenuSize)
	{
		case 1:
		{

			set_place_type2(0, 0);
			return;
		}
		case 2:
		{


			set_place_type2(0, 0);
			set_place_type2(1, 1);
			return;
		}
		case 3:
		{


			set_place_type2(0, 0);
			set_place_type2(1, 1);
			set_place_type2(2, 5);
			return;
		}
		case 4:
		{


			set_place_type2(0, 0);
			set_place_type2(1, 1);
			set_place_type2(2, 2);
			set_place_type2(3, 5);
			return;
		}
		case 5:
		{


			set_place_type2(0, 0);
			set_place_type2(1, 1);
			set_place_type2(2, 2);
			set_place_type2(3, 4);
			set_place_type2(4, 5);
			return;
		}
	}


	set_place_type2(0, 0);
	set_place_type2(1, 1);
	set_place_type2(2, 2);
	for(new i; i < iMenuSize - 5; i++) {
		set_place_type2(i + PLACE2_BACK, PLACE2_BACK); }
	set_place_type2(iMenuSize - 2, 4);
	set_place_type2(iMenuSize - 1, 5);
}

/* @line 3182 */
stock set_place_type2(item, place)
{
	set_cell_float(CELL_X, item, g_x2[place]);
	set_cell_float(CELL_Y, item, g_y2[place]);
	set_cell_float(CELL_Z, item, g_z2[place]);
	set_cell_float(CELL_ANGLE, item, g_angles2[place]);
	set_cell_float(CELL_R, item, g_r2[place]);
	set_cell_float(CELL_G, item, g_g2[place]);
	set_cell_float(CELL_B, item, g_b2[place]);
	set_cell_float(CELL_A, item, g_a2[place]);
}

/* @line 3200 */
stock fade_in_type2()
{
	if(bActive) {
		return;
	}
	set_places_type2();
	place_items();
	set_item_scales();
	set_item_colors();
	set_item_rots();
	set_items_transparent();
	show_items();

	new Float:color[4];
	GetColor(objRing, color[0], color[1], color[2], color[3]);
	AnimColor(objRing, color[0], color[1], color[2], 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);


	new Float:pos[3];
	new Float:rot[3];
	GetPos(Self(), pos[0], pos[1], pos[2], 0);
	GetRot(Self(), rot[0], rot[1], rot[2], 0, 0);
	// The ring comes from above
	SetPos(Self(), -100.0, 1000.0, -2500.0, Scene(0));
	SetRot(Self(), 0.5 + rot[0], rot[0], rot[2], 0, 0);

	AnimMoveLine(Self(), pos[0], pos[1], pos[2], 1000.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimRotate(Self(), rot[0], rot[1], rot[2], 1000.0, 500.0, ANIM_FUNC_EXPONENT, 0);
	// And leaves a trail
	for(new i; i < 100; i++)
	{
		add_particle_plane(objRing, bg_ring_texture(), flRingScaleX, flRingScaleY);
		sleep;
	}
	wait_ms(1000);

	update_titles();
	anim_item_colors(1000.0, 0.0);
	clear_messages();
	bActive = 1;
}

/* @line 3264 */
stock fade_out_ring_menu(menu)
{
	SendMessageStr(menu, TAG("FOUT"), "");
}

/* @line 3269 */
stock open_ring_item(menu)
{
	SendMessageStr(menu, TAG("FON"), "");
}

/* @line 3274 */
stock close_ring_menu(menu)
{
	SendMessageStr(menu, TAG("FOP"), "");
}

// "FOUT"
/* @line 3285 */
stock do_fade_out()
{
	if(bMove) {
		return; }
	bFadeOut = 1;
	bActive = 0;

	switch(iFadeOutType) {

		case 0: { fade_out_type0(); }
		case 1: { fade_out_type1(); }
		case 2: { fade_out_type2(); }
	}
	release_textures();
	clear_messages();
	bFadeOut = 0;
}

// "FON": the page of the selected item
/* @line 3310 */
stock do_open_item()
{
	printf("FadeOutNextMenu()\n");
	if(bMove)
	{
		clear_messages();
		return;
	}

	bFadeOut = 1;


	new link[256];
	get_group_tag_attr("MENU", g_group_name, iSelectIndex, "link", link, 256);

	if(0 == strlen(link)) { // NOTE: bug: bFadeOut stays 1, the ring is stuck
		return;
	}
	bActive = 0;
	switch(iFadeOutType) {

		case 0: { fade_out_type0(); }
		case 1: { fade_out_type1(); }
		case 2: { fade_out_type2(); }
	}

	iSelectIndex = 0;

	release_textures();
	SendMessageStr(Scene(0), TAG("LINK"), link);

	clear_messages();
	bFadeOut = 0;
}

// "FOP": to the page before
/* @line 3351 */
stock do_close()
{
	if(bMove)
	{
		clear_messages();
		return;
	}

	bFadeOut = 1;


	new preview_link[256];
	get_group_tag_attr("HEAD", g_group_name, 0, "preview_link", preview_link, 256);

	if(0 == strlen(preview_link)) { // NOTE: bug: bFadeOut stays 1, the ring is stuck
		return;
	}
	bActive = 0;
	switch(iFadeOutType) {

		case 0: { fade_out_type0(); }
		case 1: { fade_out_type1(); }
		case 2: { fade_out_type2_back(); }
	}

	release_textures();
	SendMessageStr(Scene(0), TAG("LINK"), preview_link);
	bFadeOut = 0;
}

// To the camera, with a trail
/* @line 3388 */
stock move_ring_away()
{
	SetColor(objRing, 1.0, 1.0, 1.0, 1.0);
	AnimRotate(Self(), flFadeOutRingRx, flFadeOutRingRy, flFadeOutRingRz, 1000.0, 0.0, ANIM_FUNC_EXPONENT, 0);

	for(new i; i < 50; i++)
	{
		add_particle_plane(objRing, bg_ring_texture(), flRingScaleX, flRingScaleY);
		sleep;
	}



	new Float:pos[3];
	GetPos(Camera(0), pos[0], pos[1], pos[2], 0);
	AnimMoveLine(Self(), pos[0], pos[1], pos[2], 1000.0, 0.0, ANIM_FUNC_LINEAR);


	bg_play_se(PSE_RING_AWAY, 96);

	for(new j; j < 50; j++)
	{
		add_particle_plane(objRing, bg_ring_texture(), flRingScaleX, flRingScaleY);
		sleep;
	}

	release_particles();
}

/* @line 3424 */
stock fade_out_type0()
{
	fade_out_info_bar2(objInfoBar);
	fade_out_items(600.0, 0.0);


	fade_out_bullet(g_bullet);

	new object;
	new Float:pos[3];


	for(new i; i < iMenuSize; i++)
	{
		object = get_cell(CELL_OBJECT, i);
		GetPos(object, pos[0], pos[1], pos[2], 0);
		AnimMoveLine(object, pos[0], pos[1], 300.0 + pos[2], 600.0, 0.0, ANIM_FUNC_LINEAR); // towards the camera
	}


	for(new j; j < iMenuSize; j++)
	{
		if(j == iSelectIndex)
		{
			new info = get_cell(CELL_INFO, j);
			if(IsValidObject(info))
			{
				GetPos(info, pos[0], pos[1], pos[2], 0);
				AnimMoveLine(info, pos[0], pos[1], 300.0 + pos[2], 600.0, 0.0, ANIM_FUNC_LINEAR);
				new Float:color[4];
				GetColor(info, color[0], color[1], color[2], color[3]);
				AnimColor(info, color[0], color[1], color[2], 0.0, 600.0, 0.0, ANIM_FUNC_LINEAR);
			}
		}
	}
	move_ring_away();
	wait_ms(2000);
}

/* @line 3469 */
stock fade_out_type1()
{
	fade_out_items(600.0, 0.0);

	fade_out_info_bar2(objInfoBar);

	new object;
	new crystal;
	new Float:pos[3];


	for(new i; i < iMenuSize; i++)
	{

		object = get_cell(CELL_OBJECT, i);
		GetPos(object, pos[0], pos[1], pos[2], 0);
		AnimMoveLine(object, pos[0], pos[1], 600.0 + pos[2], 600.0, 0.0, ANIM_FUNC_LINEAR); // towards the camera

		crystal = get_cell(CELL_CRYSTAL, i);
		GetPos(crystal, pos[0], pos[1], pos[2], 0);
		AnimMoveLine(crystal, pos[0], pos[1], 2000.0 + pos[2], 2000.0, 0.0, ANIM_FUNC_LINEAR);
	}


	GetPos(Camera(0), pos[0], pos[1], pos[2], 0);
	AnimMoveLine(Self(), pos[0], pos[1], 5000.0 + pos[2], 1000.0, 0.0, ANIM_FUNC_LINEAR);


	bg_play_se(PSE_RING_AWAY, 96);


	new Float:rff0;
	new Float:rff1;
	for(new j; j < 50; j++) // the crystals become clear
	{
		for(new k; k < iMenuSize; k++)
		{
			crystal = get_cell(CELL_CRYSTAL, k);
			rff0 = Float:get_cell(CELL_RFF0, k);
			rff1 = Float:get_cell(CELL_RFF1, k);
			rff0 = rff0 - 0.02;
			rff1 = rff1 - 0.02;
			set_cell_float(CELL_RFF0, k, rff0);
			set_cell_float(CELL_RFF1, k, rff1);
			SetOptionF(crystal, TAG("RFF0"), rff0);
			SetOptionF(crystal, TAG("RFF1"), rff1);
		}


		add_particle_plane(objRing, bg_ring_texture(), flRingScaleX, flRingScaleY);
		sleep;
	}
	hide_crystals();
	wait_ms(1000);
	release_particles();
}

// To the page of a title, through a white light
/* @line 3532 */
stock fade_out_type2()
{
	fade_out_items(600.0, 0.0);
	fade_out_titles();

	new object;
	new Float:pos[3];










	for(new i; i < iMenuSize; i++)
	{
		object = get_cell(CELL_OBJECT, i);
		GetPos(object, pos[0], pos[1], pos[2], 0);
		AnimMoveLine(object, pos[0], pos[1], 300.0 + pos[2], 600.0, 0.0, ANIM_FUNC_LINEAR); // towards the camera
	}

	bg_white_out();
	move_ring_away();
	wait_ms(2000);
}

/* @line 3561 */
stock fade_out_type2_back()
{
	fade_out_items(600.0, 0.0);
	fade_out_titles();

	new object;
	new Float:pos[3];


	for(new i; i < iMenuSize; i++)
	{
		object = get_cell(CELL_OBJECT, i);
		GetPos(object, pos[0], pos[1], pos[2], 0);
		AnimMoveLine(object, pos[0], pos[1], 300.0 + pos[2], 600.0, 0.0, ANIM_FUNC_LINEAR); // towards the camera
	}

	move_ring_away();

	wait_ms(2000);
}

/* @line 3590 */
stock next_ring_item(menu)
{
	SendMessageStr(menu, TAG("NEXT"), "");
}

/* @line 3601 */
stock prev_ring_item(menu)
{
	SendMessageStr(menu, TAG("PREVIEW"), "");
}

// "NEXT"
/* @line 3612 */
stock do_next()
{
	printf("Next()\n");

	if(bFadeOut || bFadeIn) {
		return;
	}
	if(bRingEffect) {
		add_ring_on(Self(), texIdRing, flRingScaleX, flRingScaleY, 300.0, 0.0);
	}
	bRotationDirection = 0;


	next_index();
	move_items();
	clear_messages();
}

// "PREVIEW"
/* @line 3636 */
stock do_prev()
{
	printf("Preview()\n");
	if(bFadeOut || bFadeIn) {
		return;
	}
	if(bRingEffect) {
		add_ring_on(Self(), texIdRing, flRingScaleX, flRingScaleY, 300.0, 0.0);
	}

	bRotationDirection = 1;

	prev_index();
	move_items();
	clear_messages();
}

/* @line 3659 */
stock next_index()
{
	iSelectIndex++;
	if(iSelectIndex >= iMenuSize) {
		iSelectIndex = 0;
	}
}

/* @line 3672 */
stock prev_index()
{
	iSelectIndex--;
	if(iSelectIndex < 0) {
		iSelectIndex = iMenuSize - 1;
	}
}

/* @line 3686 */
stock move_items()
{
	if(iMenuSize <= 1) {
		return;
	}
	bMove = 1;
	switch(iMenuMoveType) {

		case 0: { move_type0(); }
		case 1: { move_type1(); }
		case 2: { move_type2(); }
	}
	bMove = 0;
}

/* @line 3708 */
stock anim_item_places(Float:time, Float:delay, curve)
{
	new arm;
	new Float:x;
	new Float:y;
	new Float:z;

	for(new i; i < iMenuSize; i++)
	{
		new place = i - iSelectIndex;
		if(place < 0) {
			place = iMenuSize + place;
		}
		arm = get_cell(CELL_ARM, i);

		x = Float:get_cell(CELL_X, place);
		y = Float:get_cell(CELL_Y, place);
		z = Float:get_cell(CELL_Z, place);

		AnimMoveLine(arm, x, y + flRadius, z, time, delay, curve);
	}
}

/* @line 3762 */
stock anim_item_rots(Float:time, Float:delay, curve)
{
	new object;
	new Float:x;
	new Float:y;
	new Float:z;
	for(new i; i < iMenuSize; i++)
	{
		new place = i - iSelectIndex;
		if(place < 0) {
			place = iMenuSize + place;
		}
		object = get_cell(CELL_OBJECT, i);
		x = Float:get_cell(CELL_RX, place);
		y = Float:get_cell(CELL_RY, place);
		z = Float:get_cell(CELL_RZ, place);
		AnimRotate(object, x, y, z, time, delay, curve, 0);
	}
}

/* @line 3788 */
stock anim_item_angles(Float:time, Float:delay, curve)
{
	new root;
	new Float:angle;
	new Float:turn;



	new Float:rot[3];
	for(new i; i < iMenuSize; i++)
	{
		new place = i - iSelectIndex;
		if(place < 0) {
			place = iMenuSize + place;
		}
		root = get_cell(CELL_ROOT, i);
		angle = Float:get_cell(CELL_ANGLE, place);

		if(bRotationDirection)
		{

			turn = get_turn_left(root, angle);
		}
		else {
			turn = get_turn_right(root, angle);
		}
		// Only a half, finish_turns does the other one
		if(turn >= g_pi || turn <= -g_pi)
		{

			set_cell_flag(CELL_HALF_TURN, i, 1);
			GetRot(root, rot[0], rot[1], rot[2], 0, 0);
			AnimRotate(root, rot[0], rot[1], rot[2] + 0.5 * turn, time, delay, curve, 0);
		}
		else {
			set_cell_flag(CELL_HALF_TURN, i, 0);
			GetRot(root, rot[0], rot[1], rot[2], 0, 0);
			AnimRotate(root, rot[0], rot[1], rot[2] + turn, 500.0, 0.0, ANIM_FUNC_EXPONENT, 0);
		}
	}
}

// From where the item is to an angle, always counterclockwise
/* @line 3837 */
stock Float:get_turn_left(root, Float:angle)
{
	new Float:rot[3];
	GetRot(root, rot[0], rot[1], rot[2], 0, 0);
	new Float:turn;

	if(rot[2] >= 0.0 && angle >= 0.0)
	{

		if(rot[2] < angle)
		{

			turn = angle - rot[2];
		}
		else {
			turn = g_pi * 2 - (rot[2] - angle);
		}
	} else if(rot[2] < 0.0 && angle >= 0.0)
	{
		turn = -rot[2] + angle;
	} else if(rot[2] >= 0.0 && angle < 0.0)
	{
		turn = g_pi * 2 - (rot[2] - angle);
	} else if(rot[2] < 0.0 && angle < 0.0)
	{
		if(rot[2] <= angle)
		{

			turn = angle - rot[2];
		}
		else {
			turn = g_pi * 2 - (rot[2] - angle);
		}
	}

	return turn;
}

// The same, always clockwise
/* @line 3882 */
stock Float:get_turn_right(root, Float:angle)
{
	new Float:rot[3];
	GetRot(root, rot[0], rot[1], rot[2], 0, 0);
	new Float:turn;

	if(rot[2] < 0.0 && angle < 0.0)
	{

		if(rot[2] <= angle)
		{

			turn = -2.0 * g_pi - (rot[2] - angle);
		}
		else {
			turn = angle - rot[2];
		}
	} else if(rot[2] < 0.0 && angle >= 0.0)
	{
		turn = -g_pi - rot[2] - g_pi + angle;
	} else if(rot[2] >= 0.0 && angle < 0.0)
	{

		turn = -rot[2] + angle;
	} else if(rot[2] >= 0.0 && angle >= 0.0)
	{

		if(rot[2] <= angle)
		{

			turn = -2.0 * g_pi - (rot[2] - angle);
			printf("ANGLE=%f\n", turn);
		}
		else
		{
			turn = angle - rot[2];
		}
	}


	return turn;
}

/* @line 3933 */
stock anim_item_scales(Float:time, Float:delay)
{
	new object;
	for(new i; i < iMenuSize; i++)
	{
		new place = i - iSelectIndex;
		if(place < 0) {
			place = iMenuSize + place;
		}
		object = get_cell(CELL_OBJECT, i);
		AnimScale(object, Float:get_cell(CELL_SX, place), Float:get_cell(CELL_SY, place), Float:get_cell(CELL_SZ,
				place), time, delay, ANIM_FUNC_LINEAR);
	}
}

/* @line 3957 */
stock anim_item_colors(Float:time, Float:delay)
{
	new object;
	new shadow;
	for(new i; i < iMenuSize; i++)
	{
		new place = i - iSelectIndex;
		if(place < 0) {
			place = iMenuSize + place;
		}
		object = get_cell(CELL_OBJECT, i);
		AnimColor(object, Float:get_cell(CELL_R, place), Float:get_cell(CELL_G, place), Float:get_cell(CELL_B,
				place), Float:get_cell(CELL_A, place), time, delay, ANIM_FUNC_LINEAR);





		if(bShadow)
		{
			shadow = get_cell(CELL_SHADOW, i);
			if(IsValidObject(shadow))
			{
				AnimColor(shadow, g_shadow_r, g_shadow_g, g_shadow_b, g_shadow_a, time, delay, ANIM_FUNC_LINEAR);
			}
		}
	}
}

/* @line 3993 */
stock fade_out_items(Float:time, Float:delay)
{
	new object;
	new shadow;

	for(new i; i < iMenuSize; i++)
	{
		new place = i - iSelectIndex;
		if(place < 0) {
			place = iMenuSize + place;
		}

		object = get_cell(CELL_OBJECT, i);
		AnimColor(object, Float:get_cell(CELL_R, place), Float:get_cell(CELL_G, place), Float:get_cell(CELL_B,
				place), 0.0, time, delay, ANIM_FUNC_LINEAR);






		if(bShadow)
		{

			shadow = get_cell(CELL_SHADOW, i);
			if(IsValidObject(shadow))
			{
				AnimColor(shadow, g_shadow_r, g_shadow_g, g_shadow_b, 0.0, time, delay, ANIM_FUNC_LINEAR);
			}
		}
	}
}

/* @line 4034 */
stock flash_particles(unused, unused2)
{
	new particle;
	for(new i; i < iMenuSize; i++)
	{

		particle = get_cell(CELL_PARTICLE, i);
		if(IsValidObject(particle))
		{
			Show(particle);
			SetColor(particle, 1.0, 1.0, 1.0, 1.0);
			AnimColor(particle, 1.0, 1.0, 1.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}
}

// Only the one of the selected item
/* @line 4056 */
stock fade_in_info_image(Float:time, unused)
{
	new info;
	for(new i; i < iMenuSize; i++)
	{
		info = get_cell(CELL_INFO, i);
		if(IsValidObject(info))
		{
			if(i == iSelectIndex)
			{
				Show(info);

				AnimColor(info, 1.0, 1.0, 1.0, 1.0, time, 1000.0, ANIM_FUNC_LINEAR);
			} else {
				Show(info);

				AnimColor(info, 1.0, 1.0, 1.0, 0.0, time, 0.0, ANIM_FUNC_LINEAR);
			}
		}
	}
}

// The items leave a trail of particles
/* @line 4085 */
stock wait_move()
{
	release_particles();
	new particle;

	new Float:next;

	new timer = CreateNull(Scene(0));
	AnimTimerManager(timer, 1800.0, 0.0, ANIM_FUNC_LINEAR);

	new Float:t = AnimDoTimer(timer, ANIM_TIMER);
	while(0.0 != _:t)
	{


		if(next < _:t) // NOTE: bug: bits of a Float as a number: always true
		{
			for(new i; i < iMenuSize; i++)
			{
				particle = get_cell(CELL_PARTICLE, i);
				if(IsValidObject(particle))
					add_particle(particle, texIdParticle, flParticleScale, 10, 200.0);
			}
			clear_messages();
			next = 0.025 + next;
		}
		t = AnimDoTimer(timer, ANIM_TIMER);
		update_items();
		sleep;
	}
	Destroy(timer);
}

new g_titles_ready;
new g_title_copy; // the one that is seen
new g_header_labels[2];
new g_title1_labels[2];
new g_title2_labels[2];
new g_title3_labels[2];

// A text above the ring and three below; two copies: one comes in while the other goes out
/* @line 4132 */
stock update_titles()
{
	if(!g_titles_ready) // the first time
	{
		for(new i; i < 2; i++)
		{

			g_header_labels[i] = CreateLabel(Disp2D(0));
			SetOptionI(g_header_labels[i], TAG("FONT"), FontID(0));
			SetOptionI(g_header_labels[i], TAG("FSIZ"), 16);
			SetOptionI(g_header_labels[i], TAG("VALN"), ALIGN_CENTER);
			SetOptionI(g_header_labels[i], TAG("HALN"), ALIGN_CENTER);
			SetOptionS(g_header_labels[i], TAG("UTF8"), "");
			SetColor(g_header_labels[i], 1.0, 1.0, 0.0, 0.0);
			SetPos(g_header_labels[i], 320.0, 125.0, 0.0, 0);


			g_title1_labels[i] = CreateLabel(Disp2D(0));
			SetOptionI(g_title1_labels[i], TAG("FONT"), FontID(0));
			SetOptionI(g_title1_labels[i], TAG("FSIZ"), 16);
			SetOptionI(g_title1_labels[i], TAG("VALN"), ALIGN_CENTER);
			SetOptionI(g_title1_labels[i], TAG("HALN"), ALIGN_CENTER);
			SetOptionS(g_title1_labels[i], TAG("UTF8"), "");
			SetColor(g_title1_labels[i], 1.0, 1.0, 0.0, 0.0);
			SetPos(g_title1_labels[i], 320.0, 400.0, 0.0, 0);


			g_title2_labels[i] = CreateLabel(Disp2D(0));
			SetOptionI(g_title2_labels[i], TAG("FONT"), FontID(0));
			SetOptionI(g_title2_labels[i], TAG("FSIZ"), 16);
			SetOptionI(g_title2_labels[i], TAG("VALN"), ALIGN_CENTER);
			SetOptionI(g_title2_labels[i], TAG("HALN"), ALIGN_CENTER);
			SetOptionS(g_title2_labels[i], TAG("UTF8"), "");
			SetColor(g_title2_labels[i], 1.0, 1.0, 0.0, 0.0);
			SetPos(g_title2_labels[i], 320.0, 420.0, 0.0, 0);


			g_title3_labels[i] = CreateLabel(Disp2D(0));
			SetOptionI(g_title3_labels[i], TAG("FONT"), FontID(0));
			SetOptionI(g_title3_labels[i], TAG("FSIZ"), 16);
			SetOptionI(g_title3_labels[i], TAG("VALN"), ALIGN_CENTER);
			SetOptionI(g_title3_labels[i], TAG("HALN"), ALIGN_CENTER);
			SetOptionS(g_title3_labels[i], TAG("UTF8"), "");
			SetColor(g_title3_labels[i], 1.0, 1.0, 0.0, 0.0);
			SetPos(g_title3_labels[i], 320.0, 440.0, 0.0, 0);
		}
		g_titles_ready = 1;
	}


	// The old ones
	AnimColor(g_header_labels[g_title_copy], 1.0, 1.0, 0.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);


	AnimMoveLine(g_title1_labels[g_title_copy], 320.0, 400.0, 0.0, 100.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_title2_labels[g_title_copy], 320.0, 420.0, 0.0, 100.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_title3_labels[g_title_copy], 320.0, 440.0, 0.0, 100.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimColor(g_title1_labels[g_title_copy], 1.0, 1.0, 1.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_title2_labels[g_title_copy], 1.0, 1.0, 1.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_title3_labels[g_title_copy], 1.0, 1.0, 1.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);


	g_title_copy++;
	if(g_title_copy >= 2) {
		g_title_copy = 0;
	}

	new header[256];
	new title1[256];
	new title2[256];
	new title3[256];
	get_group_tag_attr("MENU", g_group_name, iSelectIndex, "header", header, 256); // the new ones
	get_group_tag_attr("MENU", g_group_name, iSelectIndex, "title1", title1, 256);
	get_group_tag_attr("MENU", g_group_name, iSelectIndex, "title2", title2, 256);
	get_group_tag_attr("MENU", g_group_name, iSelectIndex, "title3", title3, 256);
	SetOptionS(g_header_labels[g_title_copy], TAG("UTF8"), header);
	SetOptionS(g_title1_labels[g_title_copy], TAG("UTF8"), title1);
	SetOptionS(g_title2_labels[g_title_copy], TAG("UTF8"), title2);
	SetOptionS(g_title3_labels[g_title_copy], TAG("UTF8"), title3);


	AnimColor(g_header_labels[g_title_copy], 1.0, 1.0, 0.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);


	AnimMoveLine(g_title1_labels[g_title_copy], 320.0, 330.0, 0.0, 500.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_title2_labels[g_title_copy], 320.0, 350.0, 0.0, 500.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_title3_labels[g_title_copy], 320.0, 370.0, 0.0, 500.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimColor(g_title1_labels[g_title_copy], 1.0, 1.0, 1.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_title2_labels[g_title_copy], 1.0, 1.0, 1.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_title3_labels[g_title_copy], 1.0, 1.0, 1.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);


	fit_label(g_title1_labels[g_title_copy], 300.0);
	fit_label(g_title2_labels[g_title_copy], 300.0);
	fit_label(g_title3_labels[g_title_copy], 300.0);
}

/* @line 4235 */
stock fit_label(label, Float:width)
{
	new rect[5];

	for(;;)
	{
		GetOptionP(label, TAG("RECT"), rect, 5);
		if(rect[0]) { break; }
		sleep;
		continue;
	}

	if(rect[3] / 64.0 > width)
	{
		SetLocalScale(label, width / (rect[3] / 64.0), 1.0, 1.0);
	}
	else {
		SetLocalScale(label, 1.0, 1.0, 1.0);
	}
}

/* @line 4263 */
stock fade_out_titles()
{
	new Float:color[4];
	for(new i; i < 2; i++)
	{

		GetColor(g_header_labels[i], color[0], color[1], color[2], color[3]);
		AnimColor(g_header_labels[i], color[0], color[1], color[2], 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);


		GetColor(g_title1_labels[i], color[0], color[1], color[2], color[3]);
		AnimColor(g_title1_labels[i], color[0], color[1], color[2], 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);

		GetColor(g_title2_labels[i], color[0], color[1], color[2], color[3]);
		AnimColor(g_title2_labels[i], color[0], color[1], color[2], 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);

		GetColor(g_title3_labels[i], color[0], color[1], color[2], color[3]);
		AnimColor(g_title3_labels[i], color[0], color[1], color[2], 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
	}
}

/* @line 4292 */
stock move_type0()
{
	fade_out_info_bar(objInfoBar);

	anim_item_places(500.0, 0.0, ANIM_FUNC_LINEAR);


	anim_item_angles(250.0, 0.0, ANIM_FUNC_LINEAR);

	anim_item_rots(500.0, 0.0, ANIM_FUNC_EXPONENT);
	anim_item_scales(500.0, 0.0);
	fade_out_items(200.0, 0.0);
	flash_particles(500.0, 0);

	fade_in_info_image(500.0, 0);
	wait_move();
	anim_item_colors(200.0, 0.0);













	for(new i; i < iMenuSize; i++)
	{
		new arm = get_cell(CELL_ARM, i);

		add_rings_along(arm);
	}














	open_info(0);
	clear_messages();
}

/* @line 4352 */
stock move_type1()
{
	bg_play_se(PSE_CUBES, 96);



	open_info(1000);


	set_cell_float(CELL_SPIN, iSelectIndex, 15.0);


	anim_item_places(700.0, 0.0, ANIM_FUNC_EXPONENT);
	anim_item_scales(500.0, 0.0);
	anim_item_colors(500.0, 0.0);
	anim_item_rots(500.0, 0.0, ANIM_FUNC_LINEAR);
	anim_item_angles(300.0, 0.0, ANIM_FUNC_LINEAR);



	new crystal;
	for(new i; i < iMenuSize; i++) // the ones at the back are not seen
	{
		new place = i - iSelectIndex;
		if(place < 0) {
			place = iMenuSize + place;
		}
		crystal = get_cell(CELL_CRYSTAL, i);
		new on = get_cell(CELL_CRYSTAL_ON, place);
		if(on) {
			Show(crystal);
		} else {
			Hide(crystal);
		}
	}


	new timer = CreateNull(Scene(0));

	AnimTimerManager(timer, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	new Float:t = AnimDoTimer(timer, ANIM_TIMER); // not read
	while(0.0 != AnimDoTimer(timer, ANIM_TIMER))
	{
		sleep;
		update_items();
	}
	Destroy(timer);


	// The selected one is brighter
	for(new j; j < iMenuSize; j++)
	{
		crystal = get_cell(CELL_CRYSTAL, j);
		if(j == iSelectIndex)
		{
			AnimColor(crystal, 0.0, 0.0, 1.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
		} else {
			AnimColor(crystal, 0.0, 0.0, 0.1, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}


	new Float:pos[3];
	crystal = get_cell(CELL_CRYSTAL, iSelectIndex);
	GetPos(crystal, pos[0], pos[1], pos[2], Scene(0)); // not read
	add_rings_at(0.0, 50.0, 0.0);


	clear_messages();
}

/* @line 4430 */
stock move_type2()
{
	do_load_images();

	anim_item_places(700.0, 0.0, ANIM_FUNC_EXPONENT);
	anim_item_angles(350.0, 0.0, ANIM_FUNC_LINEAR);

	anim_item_rots(500.0, 0.0, ANIM_FUNC_EXPONENT);
	anim_item_scales(500.0, 0.0);
	anim_item_colors(500.0, 0.0);
	update_titles();


	new object = get_cell(CELL_OBJECT, iSelectIndex);
	new flash = CreatePlane(object); // a white plane over the selected item
	new Float:scale[3];
	GetLocalScale(object, scale[0], scale[1], scale[2]);
	SetLocalScale(flash, scale[0], scale[1], scale[2]);
	SetPos(flash, 0.0, 0.0, 3.0, 0);
	SetColor(flash, 1.0, 1.0, 1.0, 0.0);
	AnimColor(flash, 1.0, 1.0, 1.0, 1.0, 100.0, 100.0, ANIM_FUNC_LINEAR);
	TimerDie(flash, 20);

	new timer = CreateNull(Scene(0));
	AnimTimerManager(timer, 1500.0, 0.0, ANIM_FUNC_LINEAR);
	while(AnimDoTimer(timer, ANIM_TIMER) < 0.9)
	{
		sleep;
		update_items();
	}

	Destroy(timer);
	clear_messages();
}

// The ones that came during a move
/* @line 4472 */
stock clear_messages()
{
	new msg, a, b, c;
	new text[256];
	while(RecvMessageStr(msg, text, 256)) { }
	while(RecvMessage(msg, a, b, c))
	{
	}
}

// Any item but this one
/* @line 4486 */
stock get_other_object(item)
{
	new other = random(iMenuSize);
	while(other == item) { // NOTE: bug: with one item it never ends
		other = random(iMenuSize);
	}
	new object = get_cell(CELL_OBJECT, other);
	return object;
}

/* @line 4502 */
stock find_item(object)
{
	for(new i; i < iMenuSize; i++)
	{
		new obj = get_cell(CELL_OBJECT, i);
		if(obj == object)
			return i;
	}
	return 0;
}
