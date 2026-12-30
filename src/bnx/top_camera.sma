// /opt0/bn/script/top_camera.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// The camera of the top page: goes to an icon, sways in front of it, flies into it

#include <core>
#include <bn>

#pragma dynamic 1280

#include "topmenu.inc"

// The sway in front of an icon: what the next move is
const SWAY_OFF = 0;
const SWAY_OUT = 2; // back to the full distance
const SWAY_IN = 3;  // nearer

#include "wait.inc"

#include "tag.inc"

#include <float>

#include "imgsync.inc"

wait_message(msg, &a, &Float:b, &c=0, &d=0)
{
	while(!FindMessage(msg, a, b, c, d)) {
		sleep;
	}
}

is_packed(str[])
{
	return str[0] <= 0 || str[0] > 255; // a packed string has more in a cell
}

// maxlen is in cells
copy_string(dest[], src[], maxlen)
{
	new len = strlen(src) + 1;

	if(is_packed(src)) {
		len = (len + 3) / 4; // four characters in a cell
	}
	len = min(len, maxlen);
	for(new i; i < len; i++) {
		dest[i] = src[i];
	}
}

// Returns the length of the attribute, 0 without the element
get_tag_attr(tag[], id[], attr[], value[], maxlen)
{
	if(0 == tag[0] || 0 == id[0]) {
		return 0;
	}
	new node = domFindTag(domRoot(), tag, id, 0);
	if(node) {
		new len = domGetData(node, attr, value, maxlen);
		if(0 == strcmp(attr, "src") || 0 == strcmp(attr, "href")) { // made full paths
			xmlMakeFullPath(value, maxlen);
		}
		return len;
	}
	return 0;
}

#include "imgdec.inc"

// The background camera follows this one, by these shares
link_bg_camera(Float:pos_follow, Float:rot_follow)
{
	new bg_scene = wndGetScene(WND_BG);
	if(bg_scene) {
		SendMessage(bg_scene, TAG("LINK"), Camera(0), pos_follow, rot_follow, 0);
	}
}

#include "pfs.inc"

// The background camera goes home, in duration ms if animate
release_bg_camera(animate, duration)
{
	new bg_scene = wndGetScene(WND_BG);
	if(bg_scene) {
		SendMessage(bg_scene, TAG("RELS"), animate, duration, 0, 0);
	}
}

#include "string.inc"

#include "dom.inc"

// On a plane of the camera: the flash as an icon is opened
public channel_glowup()
{
	new self = Self();
	{
		new url[256];
		get_tag_attr("IMG", "channel_glowup", "src", url, 256);
		start_image_decode2(url);
	}

	new status;
	while(IMG_BUSY == status) {
		status = finish_image_decode();
	}
	SetTexture(self, imgTexID(), 0, -1);
	for(;;) {
		SetColor(self, 1.0, 1.0, 1.0, 0.0);
		SetScale(self, 50.0, 50.0, 1.0);
		new target;
		new Float:duration;
		wait_message(TAG("INTO"), target, duration);
		if(!target) { // no icon: the end
			return;
		}

		// Start behind the icon
		new Float:step_time = 0.8 * duration;
		{
			new Float:x;
			new Float:y;
			new Float:z;
			GetOffPos(target, x, y, z, 0.0, -5.0, -100.0, Parent(0));
			SetPos(self, x, y, z, 0);
			LookAt(self, Parent(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);
			AnimMoveHermite(self, 0.0, 0.0, 20.0, step_time, 0.0, ANIM_FUNC_EXPONENT, 1.0);
		}

		// Grow as it comes to the camera
		AnimScale(self, 400.0, 400.0, 1.0, step_time, 0.0, ANIM_FUNC_SLOWER);
		AnimColor(self, 1.0, 1.0, 1.0, 0.65, step_time, 0.0, ANIM_FUNC_LINEAR);
		wait_ms(floatround(1.2 * step_time, 0));
		release_bg_camera(0, 0); // the background goes home at once

		// Shrink and fade
		AnimScale(self, 32.0, 32.0, 1.0, step_time, 0.0, ANIM_FUNC_SLOWER);
		AnimColor(self, 1.0, 1.0, 1.0, 0.0, step_time, 0.0, ANIM_FUNC_ANGULER);
		wait_ms(floatround(step_time, 0));
	}
}

public Float:best_dist; // to the 2D display
public pad_enable; // nearly there: the list takes the pad

// On the camera of the page
public camera_main()
{
	new sway;
	new target;
	new old_target;
	new look_at = CreateNull(Scene(0)); // the camera looks at it
	new up = CreateNull(Scene(0)); // a point above the icon
	new preload; // always 0
	new label_received;
	new near; // so near that the icon gets "BUSY"
	new settled;
	new Float:dist;
	new Float:look_dist;
	new view = VIEW_WIDE;
	new Float:screen_w;
	new Float:screen_h;

	get_screen_size5(screen_w, screen_h);
	{
		new Float:x;
		new Float:y;
		map_screen_point(x, y, best_dist, 0.5 * screen_w, 0.5 * screen_h, Self());
	}

	// The flash
	new glow;
	glow = CreatePlane(Self());
	SetColor(glow, 1.0, 1.0, 1.0, 0.0);
	AttachScript(glow, "channel_glowup", "", "");
	new colors[4];
	static white_bytes[16] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
			0xFF};
	pack_color_bytes(colors, white_bytes);

	// The label of the icon, never shown
	new label = CreateLabel(Disp2D(0));
	SetPos(label, 0.5 * screen_w, 0.78 * screen_h, 0.0, 0);
	SetColor(label, 0.0, 0.0, 0.0, 0.0);
	SetOptionI(label, TAG("FONT"), FontID(0));
	SetOptionI(label, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(label, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(label, TAG("FSIZ"), 24);
	SetOptionP(label, TAG("COL4"), colors, 4);

	// Start from the center
	SetPos(Self(), 0.0, 0.0, 0.0, 0);
	LookAt(Self(), Scene(0), 0.0, 0.0, -500.0, 0, 0.0, 0.0, 0.0);
	new Float:progress;
	new label_text[256];
	for(;;) {
		new old_settled = settled;
		new old_near = near;
		new msg;
		new a;
		new Float:b;
		new Float:c;

		// The messages of top_list
		while(RecvMessage(msg, a, b, c)) {
			if(msg == TAG("FLON")) { // never sent
				preload = 0;
			}
			if(msg == TAG("RSET")) { // back home
				AnimMoveHermite(Self(), 0.0, 0.0, 0.0, 2000.0, 0.0, ANIM_FUNC_EXPONENT, 0.6);
				new Float:x;
				new Float:y;
				new Float:z;
				x = 0.0;
				y = 0.0;
				z = -best_dist;
				AnimMoveHermite(look_at, x, y, z, 2000.0, 0.0, ANIM_FUNC_EXPONENT, 0.6);
				AnimMoveHermite(up, x, 1000.0 + y, z, 1700.0, 0.0, ANIM_FUNC_EXPONENT, 0.6);
				target = 0;
				old_target = 0;
				settled = 0;
				pad_enable = 0;
				near = 0;
			}

			if(msg == TAG("DIST")) {
				view = a;
				settled = 0;
				pad_enable = 0;
				if(target) {
					if(VIEW_CLOSE == view) {
						printf("send preload message !!\n");
						if(preload) { // never so
							SendMessage(target, TAG("LOAD"), 0, 0, 0, 0);
						}
					} else if(view == VIEW_WIDE) {
						SendMessage(target, TAG("SLEP"), 300.0, 0, 0, 0);
					}
				}
			}

			if(msg == TAG("LOOK")) {
				old_target = target;
				target = a;
				new Float:x;
				new Float:y;
				new Float:z;
				new Float:height = -5.0;
				if(view == VIEW_WIDE) {
					GetPos(target, x, y, z, 0);
					dist = 0.7 * sqrt(x * x + y * y + z * z);
					look_dist = 0.0;
				} else {
					dist = 0.9 * best_dist;
					look_dist = 0.0;
				}
				if(target && target != old_target) {
					if(old_target) {
						SendMessage(old_target, TAG("SLEP"), 300.0, 0, 0, 0);
					}
				}

				if(target && VIEW_CLOSE == view) {
					if(preload) {
						SendMessage(target, TAG("LOAD"), 0, 0, 0, 0);
					}
				}

				// The camera, the point it looks at and the one above
				GetOffPos(target, x, y, z, 0.0, height, dist, Parent(0));
				AnimMoveHermite(Self(), x, y, z, 1200.0, 0.0, ANIM_FUNC_EXPONENT, 0.6);
				GetOffPos(target, x, y, z, 0.0, height, look_dist, Parent(0));
				AnimMoveHermite(look_at, x, y, z, 1200.0, 0.0, ANIM_FUNC_EXPONENT, 0.6);
				GetOffPos(target, x, y, z, 0.0, 1200.0, 0.0, Parent(0));
				AnimMoveHermite(up, x, y, z, 1100.0, 0.0, ANIM_FUNC_EXPONENT, 0.6);
				settled = 0;
				pad_enable = 0;
				near = 0;
			}

			if(msg == TAG("FRST")) { // the icon, duration
				target = a;
				new Float:duration = b;
				new Float:x;
				new Float:y;
				new Float:z;
				new Float:height = -5.0;
				if(view == VIEW_WIDE) {
					dist = 4.0 * best_dist;
					look_dist = 0.0;
				} else {
					dist = best_dist;
					look_dist = 0.0;
				}
				SetPos(Self(), 0.0, 0.0, 0.0, 0);
				GetOffPos(target, x, y, z, 0.0, height, dist, Parent(0));
				AnimMoveHermite(Self(), x, y, z, duration, 0.0, ANIM_FUNC_EXPONENT, 0.6);
				GetOffPos(target, x, y, z, 0.0, height, look_dist, Parent(0));
				SetPos(look_at, x, y, z, 0);
				AnimMoveHermite(look_at, x, y, z, duration, 0.0, ANIM_FUNC_EXPONENT, 0.6);
				GetOffPos(target, x, y, z, 0.0, 1200.0, 0.0, Parent(0));
				SetPos(up, x, y, z, 0);
				AnimMoveHermite(up, x, y, z, duration, 0.0, ANIM_FUNC_EXPONENT, 0.6);
				settled = 0;
				pad_enable = 0;
				near = 0;
				link_bg_camera(0.4, 0.4);
				adjust_bg_camera();
			}

			if(msg == TAG("BACK")) { // the icon, duration, start distance
				target = a;
				new Float:duration = b;
				new Float:start_dist = c;
				new Float:height = -5.0;
				new Float:x;
				new Float:y;
				new Float:z;
				dist = best_dist;
				look_dist = 0.0;

				// Start near the icon and go away from it
				GetOffPos(target, x, y, z, 0.0, height, start_dist, Parent(0));
				SetPos(Self(), x, y, z, 0);
				GetOffPos(target, x, y, z, 0.0, height, look_dist, Parent(0));
				SetPos(look_at, x, y, z, 0);
				GetOffPos(target, x, y, z, 0.0, 1000.0, 0.0, Parent(0));
				SetPos(up, x, y, z, 0);
				GetOffPos(target, x, y, z, 0.0, height, dist, Parent(0));
				AnimMoveHermite(Self(), x, y, z, duration, 0.0, ANIM_FUNC_EXPONENT, 1.0);
				settled = 0;
				pad_enable = 0;
				near = 0;
				link_bg_camera(0.4, 0.4);
				adjust_bg_camera();
			}

			if(msg == TAG("INTO")) { // the icon, duration
				old_target = target;
				target = a;
				new Float:duration = b;
				new Float:x;
				new Float:y;
				new Float:z;
				dist = -20.0;
				look_dist = -100.0;
				GetOffPos(target, x, y, z, 0.0, 0.0, dist, Parent(0));
				AnimMoveHermite(Self(), x, y, z, duration, 0.0, ANIM_FUNC_EXPONENT, 1.0);
				GetOffPos(target, x, y, z, 0.0, 0.0, look_dist, Parent(0));
				AnimMoveHermite(look_at, x, y, z, duration, 0.0, ANIM_FUNC_EXPONENT, 1.0);
				SendMessage(glow, TAG("INTO"), target, duration, 0, 0);
				settled = 0;
				pad_enable = 0;
				near = 0;
			}

			if(msg == TAG("LOFF")) { // never sent
				AnimColor(label, 0.0, 0.0, 0.0, 0.0, 250.0, 0.0, ANIM_FUNC_LINEAR);
				label_received = 0;
			}
		}

		new str[256];

		// The label of the icon; never sent
		while(RecvMessageStr(msg, str, 256)) {
			if(msg == TAG("LABL")) {
				printf("label %s\n", str);
				label_received = 1;
				copy_string(label_text, str, 256);
			}
		}

		label_received = 0; // so the label is never shown
		new Float:old_progress = progress;
		progress = AnimGetCurrTime(Self(), ANIM_MOVE);

		// The last fifth of the way
		if((progress > 0.8 || ANIM_DONE == AnimGetState(Self(), ANIM_MOVE)) && VIEW_CLOSE == view) {
			near = 1;
		}
		if(progress > 0.8 || ANIM_DONE == AnimGetState(Self(), ANIM_MOVE)) {
			pad_enable = 1;
		}
		if(progress > 0.98 || ANIM_DONE == AnimGetState(Self(), ANIM_MOVE)) { // at the end of the way
			settled = 1;
		}
		if(label_received) {
			if((progress > 0.7 && old_progress <= 0.7) || ANIM_DONE == AnimGetState(Self(), ANIM_MOVE)) {
				SetOptionS(label, TAG("UTF8"), label_text);
				AnimColor(label, 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
			} else if(old_progress > progress) {
				AnimColor(label, 1.0, 1.0, 1.0, 0.0, 600.0, 0.0, ANIM_FUNC_LINEAR);
			}
		}

		// Tell the icon that the camera is near
		if(near && old_near != near) {
			if(target && VIEW_CLOSE == view) {
				printf("send busy message1 !!\n");
				SendMessage(target, TAG("BUSY"), target, 0, 0, 0);
			}
		}

		// It has arrived: the sway starts with a move nearer
		if(settled && old_settled != settled && target) {
			sway = SWAY_IN;
			new Float:x;
			new Float:y;
			new Float:z;
			GetPos(Self(), x, y, z, 0);
			AnimMoveLine(Self(), x, y, z, 0.0, 0.0, ANIM_FUNC_LINEAR); // ends the move
		} else if(!settled && old_settled != settled) { // on the way again
			sway = SWAY_OFF;
		}
		if(sway >= SWAY_OUT && ANIM_DONE == AnimGetState(Self(), ANIM_MOVE)) {
			new Float:x;
			new Float:y;
			new Float:z;
			if(sway == SWAY_IN) { // 12% nearer in 16 seconds
				GetOffPos(target, x, y, z, 0.0, -5.0, 0.88 * dist, Scene(0));
				AnimMoveLine(Self(), x, y, z, 16000.0, 0.0, ANIM_FUNC_ANGULER);
				sway = SWAY_OUT;
			} else if(sway == SWAY_OUT) {
				GetOffPos(target, x, y, z, 0.0, -5.0, dist, Scene(0));
				AnimMoveLine(Self(), x, y, z, 16000.0, 0.0, ANIM_FUNC_ANGULER);
				sway = SWAY_IN;
			}
		}

		// On the way, follow an icon that moves
		if(target && !settled) {
			new Float:x;
			new Float:y;
			new Float:z;
			new Float:height = -5.0;
			GetOffPos(target, x, y, z, 0.0, height, dist, Parent(0));
			AnimModMove(Self(), x, y, z); // only a new target of the move
			GetOffPos(target, x, y, z, 0.0, height, look_dist, Parent(0));
			AnimModMove(look_at, x, y, z);
			GetOffPos(target, x, y, z, 0.0, 1000.0, 0.0, Parent(0));
			AnimModMove(up, x, y, z);
		}

		LookAt(Self(), look_at, 0.0, 0.0, 0.0, up, 0.0, 0.0, 0.0);
		sleep;
	}
}
