// Images: decoded by a script of their own, tried three times, with the answers for the page

#if defined _image_included
	#endinput
#endif
#define _image_included

public iTexWidth = 256; // of the decoder
public iTexHeight = 256;
public iObjectIdx; // the number that the answer has
public iDecIdx; // the same for DecodeMng, always 0
public fFadeTime; // not read

// A plane whose script loads the image; it answers with "DEND" or "DERR"
/* @line 175 */
stock create_image_plane(parent, url[], index, fade_time)
{
	new plane = CreatePlane(parent);


	SetScale(plane, 1.0, 1.0, 1.0);
	SetColor(plane, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(plane, TAG("VALN"), ALIGN_CENTER); // no option of a plane, as the next
	SetOptionI(plane, TAG("HALN"), ALIGN_CENTER);




	AttachScript(plane, "TexObjMngr2", "", "");


	SetPubVar(plane, "iTexWidth", 256);
	SetPubVar(plane, "iTexHeight", 256);


	SetPubVar(plane, "iObjectIdx", index);
	SetPubVar(plane, "fFadeTime", fade_time);
	SendMessageStr(plane, TAG("DCDE"), url);

	return plane;
}

// A plane with the texture of an image
/* @line 209 hot:213 */
stock load_image(&plane, parent, url[])
{
	new loaded;

	plane = CreatePlane(parent);

	SetColor(plane, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(plane, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(plane, TAG("HALN"), ALIGN_CENTER);

	// Three tries
	for(new i; i < 3 && IMG_DONE != loaded; i++)
	{
		imgDecStart(url, 0, 0, -1, 100, 0);
		loaded = wait_image_decode();
	}
	// The size of the image itself
	if(loaded == IMG_DONE)
	{
		SetTexture(plane, imgTexID(), 0);
		SetLocalScale(plane, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);

		return 1;
	}


	return 0;
}

// The script of a plane that loads an image and tells the page; not used
/* @line 302 hot:308 */
public TexObjMngr()
{
	new me = Self();
	new msg;
	new text[256];


	for(;;)
	{


		while(RecvMessageStr(msg, text, 256))
		{
			if(msg == TAG("DCDE"))
			{
				imgDecStart(text, iTexWidth, iTexHeight, PSMCT24, 100, 0);
			}
		}


		new status = imgDecSync();
		if(status == IMG_DONE)
		{
			if(imgTexID())
			{
				SetTexture(me, imgTexID(), 0);
				SetLocalScale(me, 0.0 + imgTexOrgWidth(), 0.0 + imgTexOrgHeight(), 0.0 + imgTexOrgWidth());

				SendMessage(Scene(0), TAG("END_DEC"), me, imgTexID(), 0, 0);
			}
		}
		sleep;
	}

	return;
}

// The same, with three tries, and an answer for the errors
/* @line 345 hot:351 */
public TexObjMngr2()
{
	new me = Self();
	new msg;
	new text[256];
	new url[256];
	new tries;
	new name[64]; // not read
	new busy;

	for(;;)
	{


		while(RecvMessageStr(msg, text, 256))
		{
			if(msg == TAG("DCDE"))
			{
				tries = 0;
				busy = 1;
				copy_string(url, text, 256);
				imgDecStart(text, iTexWidth, iTexHeight, PSMCT24, 100, 0);
			}
		}

		if(busy)
		{
			new status = imgDecSync();
			if(status == IMG_DONE)
			{
				if(imgTexID())
				{
					busy = 0;
					SetTexture(me, imgTexID(), 0);
					SetLocalScale(me, 0.0 + imgTexOrgWidth(), 0.0 + imgTexOrgHeight(), 0.0 + imgTexOrgWidth());
					sprintf(name, "%d", iObjectIdx);
					SendMessage(Scene(0), TAG("DEND"), iObjectIdx, imgTexID(), imgTexOrgWidth(), imgTexOrgHeight());
				}
				else
				{
					busy = 0;
					SendMessage(Scene(0), TAG("DERR"), iObjectIdx, 0, 0, 0);
				}
			}
			else if(status == IMG_FAILED)
			{
				tries++; // it failed
				copy_string(text, url, 256);
				if(tries >= 3) // too many
				{
					sprintf(name, "%d", iObjectIdx);
					busy = 0;
					SendMessage(Scene(0), TAG("DERR"), iObjectIdx, 0, 0, 0);
				}
				else
				{
					imgDecStart(text, iTexWidth, iTexHeight, PSMCT24, 100, 0);
				}
			}
		}
		sleep;
	}

	return;
}

// A texture that stays until it is released, 0 for an error
/* @line 419 hot:425 */
stock load_kept_texture(url[], width, height)
{
	new texture;
	imgDecStart(url, width, height, PSMCT32, 100, 0);
	new status = imgDecSync();

	while(IMG_DONE != status)
	{
		status = imgDecSync();
		if(status == IMG_FAILED) {
			return 0; }
		sleep;
	}
	texture = imgTexID();
	imgKeepTex(texture);
	return texture;
}

// The same, from the "src" of an IMG element
/* @line 445 */
stock load_kept_image(id[], width, height)
{
	new unused;
	new url[256];
	get_tag_attr("IMG", id, "src", url, 256);
	return load_kept_texture(url, width, height);
}

// The script of an object that only decodes, for the page; not used
/* @line 488 hot:494 */
public DecodeMng()
{
	new msg;
	new text[256];
	new url[256];
	new tries;
	new busy;

	for(;;)
	{
		while(RecvMessageStr(msg, text, 256))
		{
			if(msg == TAG("DCDE"))
			{
				tries = 0;
				busy = 1;
				copy_string(url, text, 256);
				imgDecStart(text, iTexWidth, iTexHeight, PSMCT24, 100, 0);
			}
		}

		if(busy)
		{
			new status = imgDecSync();
			if(status == IMG_DONE)
			{
				if(imgTexID())
				{
					busy = 0;
					imgKeepTex(imgTexID());
					SendMessage(Scene(0), TAG("DEND"), iDecIdx, imgTexID(), imgTexOrgWidth(), imgTexOrgHeight());
				}
				else
				{
					busy = 0;
					SendMessage(Scene(0), TAG("DERR"), iDecIdx, 0, 0, 0);
				}
			}
			else if(status == IMG_FAILED)
			{
				tries++; // it failed
				copy_string(text, url, 256);
				if(tries >= 3)
				{
					busy = 0;
					SendMessage(Scene(0), TAG("DERR"), iDecIdx, 0, 0, 0);
				}
				else
				{
					imgDecStart(text, iTexWidth, iTexHeight, PSMCT24, 100, 0);
				}
			}
		}
		sleep;
	}

	return;
}
