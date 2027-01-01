// common/trim_tex.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=9
// An image, or a part of it

#include <bn>
#include "terminate.inc"

public iTexWidth; // of the image
public iTexHeight;
public iTrimX; // the part that is seen
public iTrimY;
public iTrimW;
public iTrimH;
public iHAlign = ALIGN_CENTER;
public iVAlign = 1; // in the middle; 0: the top, 2: the bottom
public iZType; // ZSORT_*
new g_plane;
new g_width;
new g_height;
new g_shown_x = -1; // what is drawn now
new g_shown_y = -1;
new g_shown_w = -1;
new g_shown_h = -1;

/* @line 60 */
main()
{
	new src[128];
	new status;
	new is_tm2;
	GetArg("src", src, 128); // the image


	if(iTexWidth <= 0 || iTexHeight <= 0)
	{
		printf("warning : texture size not defined\n");
	}


	if(strlen(src) <= 0)
	{
		printf("warning : texture name empty\n");
		return;
	}


	// A tm2 image is not shown
	is_tm2 = has_extension(src, "tm2");
	if(is_tm2)
	{
		printf("warning : texture file type is tm2\n");
		return;
	}








	imgDecStart(src, iTexWidth, iTexHeight, -1, 100, 0);


	status = wait_image_decode();
	if(IMG_DONE != status) {
		terminate();
	}
	// The page gives the size
	g_width = iTexWidth;
	g_height = iTexHeight;









	g_plane = CreatePlane3x3(Self());
	SetColor(g_plane, 1.0, 1.0, 1.0, 0.0);



	SetOptionI(g_plane, TAG("ALPH"), BLEND_ALPHA);
	SetOptionI(g_plane, TAG("ZSRT"), iZType);


	AnimColor(g_plane, 1.0, 1.0, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);


	for(;;)
	{
		// Nothing has changed
		if(iTrimX == g_shown_x && iTrimY == g_shown_y && iTrimW == g_shown_w && iTrimH == g_shown_h)
		{



			sleep;
			continue;
		}
		else
		{
			g_shown_x = iTrimX;
			g_shown_y = iTrimY;
			g_shown_w = iTrimW;
			g_shown_h = iTrimH;
		}

		// Not more than the image
		if(iTrimX > g_width) {
			iTrimX = g_width;
		}
		if(iTrimY > g_height) {
			iTrimY = g_height;
		}
		if(iTrimX + iTrimW > g_width) {
			iTrimW = g_width - iTrimX;
		}
		if(iTrimY + iTrimH > g_height) {
			iTrimH = g_height - iTrimY;
		}


		if(iTrimX >= 0 && iTrimY >= 0 && iTrimW > 0 && iTrimH > 0)
		{
			new Float:x = -1.0 * (g_width - iTrimW) / 2 + iTrimX; // the part keeps its place in the image
			new Float:y = -1.0 * (g_height - iTrimH) / 2 + iTrimY;
			// The object is on the left side
			if(ALIGN_LEFT == iHAlign) {
				x = x + g_width / 2;
			}
			else if(iHAlign == ALIGN_RIGHT) {
				x = x - g_width / 2;
			}
			if(0 == iVAlign) {
				y = y + g_height / 2;
			}
			else if(iVAlign == 2) {
				y = y - g_height / 2;
			}
			{








				new Float:tex_margins[4];
				new margins[4];
				// What is left out on each side
				tex_margins[0] = float(iTrimX) / float(g_width);
				tex_margins[1] = 1.0 - float(iTrimX + iTrimW) / float(g_width);
				tex_margins[2] = float(iTrimY) / float(g_height);
				tex_margins[3] = 1.0 - float(iTrimY + iTrimH) / float(g_height);

				SetOptionP(g_plane, TAG("MGNT"), tex_margins, 4);
				SetOptionP(g_plane, TAG("MGN"), margins, 4);
			}


			SetTexture(g_plane, imgTexID(), 0, -1);
			SetPos(g_plane, x, y, 0.0, 0);
			SetScale(g_plane, float(iTrimW), float(iTrimH), 0.0);
		}
		else
		{
			SetScale(g_plane, 0.0, 0.0, 0.0); // nothing is seen
		}

		sleep;
	}

	return;
}

// 1 if the path ends with a dot and the extension
/* @line 223 */
has_extension(path[], extension[])
{
	new path_len = strlen(path);
	new len = strlen(extension);

	for(new i; i < len; i++)
	{
		if(toupper(path{path_len - 1 - i}) != toupper(extension{len - 1 - i}))
		{
			return 0;
		}
	}

	if('.' != toupper(path{path_len - 1 - len}))
	{
		return 0;
	}

	return 1;
}
