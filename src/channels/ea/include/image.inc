// The images of the page and the planes that show them, hidden and as large as the image

#if defined _image_included
	#endinput
#endif
#define _image_included

// Plane of an IMG element
/* @line 12 */
stock create_image(id[])
{
	new url[64];
	get_tag_attr("IMG", id, "src", url, 64);

	new texture = load_texture(url);
	new plane = create_texture_plane(texture);
	return plane;
}

// The same for another element
/* @line 26 */
stock create_tag_image(tag[], id[])
{
	new url[64];
	get_tag_attr(tag, id, "src", url, 64);

	new texture = load_texture(url);
	new plane = create_texture_plane(texture);
	return plane;
}

// Plane of a text
/* @line 40 */
stock create_text(text[], size)
{
	imgDecStringStart(text, size, 64, 64, 0);
	if(IMG_DONE != wait_image_decode())
		return 0;

	new texture = imgTexID();
	new plane = CreatePlane(Disp2D(0));
	Hide(plane);

	SetTexture(plane, texture, 0, -1);
	new Float:width = float(imgTexOrgWidth());
	new Float:height = float(imgTexOrgHeight());
	SetLocalScale(plane, width, height, 0.0);
	return plane;
}

// Plane of the last texture loaded, as large as the image
/* @line 62 */
stock create_texture_plane(texture)
{
	new plane = CreatePlane(Disp2D(0));
	Hide(plane);
	SetTexture(plane, texture, 0, -1);
	new Float:width = float(imgTexOrgWidth());
	new Float:height = float(imgTexOrgHeight());
	SetLocalScale(plane, width, height, 0.0);
	return plane;
}

// 0 without the image
/* @line 78 */
stock load_texture(url[])
{
	printf("Loading texture %s\n", url);
	if(!strlen(url))
		return 0;

	imgDecStart(url, 0, 0, -1, 100, 0);
	if(wait_image_decode() == IMG_DONE) {
		new texture = imgTexID();
		return texture;
	}
	return 0;
}
