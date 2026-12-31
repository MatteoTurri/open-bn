// PSBB/main/bg.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The window behind every page of the channel (bg.xml): the picture and the music

#include <bn>

/* @line 8 */
main()
{
	SetClipRange(Camera(0), 100.0, 1000000.0);
	SetPos(Camera(0), 0.0, 0.0, 1000.0, 0);
	SetRot(Camera(0), 0.0, g_pi, 0.0, 0, 0); // towards the origin

	// One shows the picture, the other the next one
	new planes[2];
	new i;
	// The one on the screen
	new texture;

	for(i = 0; i < 2; i++)
	{
		planes[i] = CreatePlane(Disp2D(0));
		Hide(planes[i]);
		SetPos(planes[i], 320.0, 240.0, 0.0, 0);
		SetOptionI(planes[i], TAG("ZSRT"), ZSORT_BACKGROUND);
		SetScale(planes[i], 640.0, 480.0, 0.0);
		Show(planes[i]);
	}

	SetColor(planes[0], 1.0, 1.0, 1.0, 0.0);
	SetColor(planes[1], 1.0, 1.0, 1.0, 0.0);
	// Plane on the screen
	new front;
	// The user can turn it off
	new bgm_on = 1;
	new bgm_loaded;
	new fading; // not read
	new closed;

	for(;;)
	{
		new msg, a, b, c, d;
		new url[64];
		new state[64];

		// Messages without a string
		while(RecvMessage(msg, a, b, c, d))
		{
			if(msg == TAG("BGM0")) { // music on or off
				if(bgm_on)
				{
					bgm_on = 0;
					soundBgmStop();
				}
				else
				{
					bgm_on = 1;
					soundBgmPlay();
				}
			}

			if(msg == TAG("BGMC")) // the music starts
			{

				if(!bgm_loaded)
				{
					load_bgm(0);
					bgm_loaded = 1;
					if(bgm_on) {
						soundBgmSeek(0);
						soundBgmPlay();
					}
				}
			}

			if(msg == TAG("CLOS")) // the end
			{
				closed = 1;
			}
		}



		// A new picture
		while(RecvMessageStr(msg, url, 64))
		{
			if(msg == TAG("BGIM"))
			{
				fading = 1;
				new back = front; // the planes change places
				front++; if(front >= 2) { front = 0; }

				new new_texture = load_texture(url);
				SetTexture(planes[front], new_texture, 0, -1);

				SetOptionI(planes[back], TAG("ZSRT"), ZSORT_BACKGROUND);
				SetOptionI(planes[front], TAG("ZSRT"), ZSORT_OVERLAY);
				// Fades in over the old one
				SetColor(planes[front], 1.0, 1.0, 1.0, 0.0);

				AnimColor(planes[front], 1.0, 1.0, 1.0, 1.0, 333.0, 0.0, ANIM_FUNC_LINEAR);
				while(ANIM_DONE != AnimGetState(planes[front], ANIM_TIMER)) // NOTE: bug: there is no timer: this does not wait
				{
					sleep;
				}

				// The old picture
				imgReleaseTex(texture);
				texture = new_texture;
				fading = 0;
			}
		}


		// Starts again at the end
		if(bgm_on && bgm_loaded)
		{
			soundGetInfo(SNDINFO_BGM_STATE, state, 64);
			if(0 == state[0]) {
				soundBgmSeek(0);
				soundBgmPlay();
			}
		}

		if(closed) {
			break;
		}
		sleep;
	}

	soundBgmStop();
}

// 0 without the image
/* @line 140 */
load_texture(url[])
{
	imgDecStart(url, 0, 0, -1, 100, 0);
	if(wait_image_decode() == IMG_DONE) {
		new texture = imgTexID();
		imgKeepTex(texture);
		return texture;
	}
	return 0;
}

// Music of a BGM element, unless it is the one that plays; 1 when it is ready
/* @line 158 */
load_bgm(index)
{
	new done;
	new bd[64];
	new hd[64];
	new sq[64];


	new id[32];
	sprintf(id, "bgm_%d", index);
	get_tag_attr("BGM", id, "bd", bd, 64);
	get_tag_attr("BGM", id, "hd", hd, 64);
	get_tag_attr("BGM", id, "sq", sq, 64);

	// get_tag_attr does this for src and href only
	xmlMakeFullPath(bd, 64);
	xmlMakeFullPath(hd, 64);
	xmlMakeFullPath(sq, 64);

	// Is this one loaded already?
	new changed;
	new path[64];

	soundGetInfo(SNDINFO_BGM_STATE, path, 64);
	if(0 == path[0]) { changed = 1; }

	soundGetInfo(SNDINFO_BGM_BD, path, 64);
	if(strcmp(path, bd)) { changed = 1; }

	soundGetInfo(SNDINFO_BGM_HD, path, 64);
	if(strcmp(path, hd)) { changed = 1; }

	soundGetInfo(SNDINFO_BGM_SQ, path, 64);
	if(strcmp(path, sq)) { changed = 1; }

	if(changed)
	{
		soundBgmLoadStart(bd, hd, sq);


		new status = wait_bgm_load();
		if(status > 0) { done = 1; }
	} else {
		done = 1;
	}
	return done;
}
