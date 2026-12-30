// /opt0/bn/script/feegaguide/common/texture_obj.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// An image button of the guide, which dims without the focus

#include <core>
#include <bn>

#pragma dynamic 1280

#include "wait.inc"

#include "tag.inc"

#include <float>

#include "imgsync.inc"

#include "xmlsync.inc"

#include "string.inc"

public Terminate;
public isTerminate;

// Goes back to the top menu and ends the page
public terminate()
{
	printf("******************************\n");
	printf("terminate callback\n");
	printf("******************************\n");
	xmlLoadStart("$$BUILDIN_TOPMENU$$", _, _, XMLLOAD_MAIN);
	wait_xml_load(); // the top menu is there
	Abort(Scene(0));
}

// Stops this script, the loop is never reached; not used
public CallTerminate()
{
	Abort(Self());
	for(;;) {
		isTerminate = 1;
		sleep;
	}
}

// Creates the object of TerminateThread; not used
public CreateTerminate(parent)
{
	Terminate = CreateNull(parent);
	isTerminate = 0;
	AttachScript(Terminate, "TerminateThread", "", "");
}

public TerminateThread()
{
	new msg;

	for(;;) { // without a sleep
		if(isTerminate) {
			break;
		}
		while(RecvMessage(msg)) { // throw away the messages
		}
	}
	printf("******************************\n");
	printf("terminate callback\n");
	printf("******************************\n");
	xmlLoadStart("$$BUILDIN_TOPMENU$$", _, _, XMLLOAD_MAIN);
	wait_xml_load();
	Abort(Scene(0));
}

public manager; // told "DCOK" after the decoding
public focus;
public active; // has the focus
public cursor; // not used
public alpha_blend_mode = BLEND_ALPHA;
public Float:meta_alpha = 1.0; // overall alpha, set by "FADE"
public btn; // shows the image
public expand = 1; // keep the size of the object, 0: of the image
public read_num = 10; // attempts to decode, 0 for no limit

main()
{
	new tex_size = 32;
	{
		new arg[32];
		if(GetArg("tex_size", arg, 32)) {
			tex_size = atoi(arg);
		}
	}

	new name[64];
	new src[64];
	sprintf(name, "btn");

	// The image
	if(GetArg(name, src, 64)) {
		SetLocalScale(btn, 70.0, 70.0, 70.0);
		SetColor(btn, 1.0, 1.0, 1.0, 0.0);
		SetOptionI(btn, TAG("ALPH"), alpha_blend_mode);
		decode_texture(btn, src, tex_size, tex_size, -1);
	}

	fade(100.0, 0.0);
	wait_ms(100);
	for(;;) {
		new msg;
		new a;
		new Float:b;

		while(RecvMessage(msg, a, b)) {
			if(msg == TAG("FOCS")) {
				handle_focus(a);
			} else if(msg == TAG("FADE")) { // alpha, duration
				meta_alpha = a;
				fade(b, 0.0);
			} else if(msg == TAG("TEX")) { // _, texture
				SetTexture(btn, b, 0, -1);
			} else if(msg == TAG("PUSH") && a == TAG("RRHT")) { // the circle; never sent
				sndSePlay(SE_DECIDE);

				// Blink three times
				AnimColor(btn, 1.0, 1.0, 1.0, 0.0 * meta_alpha, 100.0, 0.0, ANIM_FUNC_LINEAR);
				wait_ms(100);
				AnimColor(btn, 1.0, 1.0, 1.0, 1.0 * meta_alpha, 100.0, 0.0, ANIM_FUNC_LINEAR);
				wait_ms(100);
				AnimColor(btn, 1.0, 1.0, 1.0, 0.0 * meta_alpha, 100.0, 0.0, ANIM_FUNC_LINEAR);
				wait_ms(100);
				AnimColor(btn, 1.0, 1.0, 1.0, 1.0 * meta_alpha, 100.0, 0.0, ANIM_FUNC_LINEAR);
				wait_ms(100);
				AnimColor(btn, 1.0, 1.0, 1.0, 0.0 * meta_alpha, 100.0, 0.0, ANIM_FUNC_LINEAR);
				wait_ms(100);
				AnimColor(btn, 1.0, 1.0, 1.0, 1.0 * meta_alpha, 100.0, 0.0, ANIM_FUNC_LINEAR);
				wait_ms(100);
				wait_ms(100);
			}
		}

		sleep;
	}

	return;
}

// Fades to meta_alpha, half of it without the focus
fade(Float:duration, Float:delay)
{
	new Float:alpha = 0.5;
	if(active) {
		alpha = 1.0;
	}
	AnimColor(btn, 1.0, 1.0, 1.0, alpha * meta_alpha, duration, delay, ANIM_FUNC_LINEAR);
}

// Takes the focus, "FOUT" gives it up
handle_focus(how)
{
	active = 1;
	if(how == TAG("FOUT")) {
		focus_out();
		return;
	}
	if(how == TAG("FRST")) { // nothing to do
	}
	sndSePlay(SE_CURSOR);
	set_focus(focus, btn, 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
	fade(100.0, 0.0);
}

new g_tex;

focus_out()
{
	active = 0;
	fade(100.0, 40.0);
}

// Decodes url onto obj, then sends "DCOK"; an error of the decoder goes back to the top menu
decode_texture(obj, url[], width, height, image_mode)
{
	if(0 == strlen(url)) {
		return;
	}
	new path[256];
	sprintf(path, url);
	new tries;
	while(tries < read_num || 0 == read_num) {
		imgDecStart(path, width, height, image_mode, 100, 0);
		if(IMG_DONE != wait_image_decode()) {
			terminate();
		}
		g_tex = imgTexID();
		if(0 != g_tex) {
			SendMessage(manager, TAG("DCOK"), TAG("DCOK"), 0, 0, 0);
			SetTexture(obj, g_tex, 0, -1);
			new Float:aspect = 1.0 * imgTexOrgWidth() / imgTexOrgHeight();

			// Shrink one side to the aspect of the image
			if(expand) {
				new Float:scale[3];
				GetLocalScale(obj, scale[0], scale[1], scale[2]);
				if(aspect > 1.0) {
					SetLocalScale(obj, scale[0], scale[1] / aspect, scale[2]);
				} else {
					SetLocalScale(obj, scale[0] * aspect, scale[1], scale[2]);
				}
			} else {
				SetLocalScale(obj, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
			}
			return;
		}

		tries++;
	}

	// Every attempt has failed
	SendMessage(manager, TAG("DCOK"), TAG("DCOK"), 0, 0, 0);
	return;
}
