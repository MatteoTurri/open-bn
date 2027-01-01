// Textures of the ring that load by themselves

#if defined _ring_menu_tex_included
	#endinput
#endif
#define _ring_menu_tex_included

// The script of a plane: loads the image in the argument "uri"; not used
/* @line 37 */
public RingMenuTexMngr()
{
	new uri[256];
	GetArg("uri", uri, 256);

	imgDecStart(uri, 256, 256, PSMCT24, 100, 0);

	while(IMG_DONE != imgDecSync()) {
		sleep;
	}
	SetTexture(Self(), imgTexID(), 0);
	SetLocalScale(Self(), float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);






	printf("uri=%s\n", uri);
}
