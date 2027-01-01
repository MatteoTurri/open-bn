// The textures of the TEXTURE elements, each loaded once

#if defined _dialog_textures_included
	#endinput
#endif
#define _dialog_textures_included

#include <bn>

const TEXTURE_MAX = 32;

new g_texture_ids[64][32]; // TEXTURE_MAX are used
new g_texture_sizes[2][TEXTURE_MAX]; // widths and heights
new g_textures[TEXTURE_MAX];
new g_texture_count;

stock clear_textures()
{
	new i;
	for(i = 0; i < TEXTURE_MAX; i++) {
		g_texture_ids[i] = "NULL";
		g_texture_count--;
	}
	if(g_texture_count < 0) { g_texture_count = 0; }
}

// Loads it the first time, 0 when it fails
stock get_texture(id[])
{
	new index;
	if((index = find_texture_index(id)) == -1) {
		if((index = find_texture_index()) == -1) { return 0; }
		new texture, width, height;
		texture = load_texture(id, width, height);
		if(0 == texture) { return 0; }
		g_textures[index] = texture;
		copy_string(g_texture_ids[index], id, 32);
		g_texture_sizes[0][index] = width;
		g_texture_sizes[1][index] = height;
		g_texture_count++;
		printf("%d", g_texture_count);
	}
	return g_textures[index];
}

// The texture too, or 0
stock get_texture_size(id[], &width, &height)
{
	new index = find_texture_index(id);
	if(index >= 0 && index < TEXTURE_MAX) {
		width = g_texture_sizes[0][index];
		height = g_texture_sizes[1][index];
		return g_textures[index];
	}
	return 0;
}

// Without an id, a free place
stock find_texture_index(id[] = "NULL")
{
	new i;
	for(i = 0; i < TEXTURE_MAX; i++) {
		if(0 == strcmp(g_texture_ids[i], id)) { return i; }
	}
	return -1;
}

// The image of a TEXTURE element, or a part of it
stock load_texture(id[], &width, &height)
{
	new url[64];
	new tag = domFindTag(domRoot(), "TEXTURE", id, 1);
	if(0 == tag) { return 0; }
	if(0 == domGetData(tag, "src", url, 64)) { return 0; }
	new u[2]; // the part, in pixels
	new v[2];
	new w[2];
	new h[2];
	new keep[8]; // "ON" or "OFF"
	new trim;
	if(0 == domGetData(tag, "keep", keep, 8)) { keep = "ON"; }
	if(0 == domGetData(tag, "u", u, 2)) {
		u = "0";
	} else {
		trim = 1;
	}
	if(0 == domGetData(tag, "v", v, 2)) {
		v = "0";
	} else {
		trim = 1;
	}
	if(0 == domGetData(tag, "lw", w, 2)) {
		w = "0";
	} else {
		trim = 1;
	}
	if(0 == domGetData(tag, "lh", h, 2)) {
		h = "0";
	} else {
		trim = 1;
	}
	return decode_image(url, width, height, atoi(u), atoi(v), atoi(w), atoi(h), trim, keep);
}

// Another texture every period frames; 0 after the last one
stock next_texture(plane, textures[], period, &frame, &index)
{
	new count; // up to a 0
	while(0 != textures[count]) { count++; }
	if(0 == frame % period) {
		SetTexture(plane, textures[index % count], 0, -1);
		index++;
	}
	frame++;
	if(count == index) {
		index = 0;
		return 0;
	}
	return 1;
}

stock trim_image(x, y, w, h, keep[])
{
	imgTrimStart(x, y, w, h);
	new status;
	while(IMG_DONE != status) {
		sleep;
		status = wait_image_trim();
		if(0 == strcmp(keep, "ON")) { imgKeepTex(imgTexID()); }
		if(status == IMG_FAILED) { return 0; }
	}
	return imgTexID();
}

stock decode_image(url[], &width, &height, x, y, w, h, trim, keep[])
{
	printf("Image decode start '%s'\n", url);
	if(width <= 0 || height <= 0 || trim & 1) { // as it is, or to a size
		imgDecStart(url, 0, 0, -1, 100, trim);
	} else {
		imgDecStart(url, width, height, -1, 100, trim);
	}
	new status;
	while(IMG_DONE != status) {
		sleep;
		status = imgDecSync();
		if(status == IMG_FAILED) { return 0; }
	}
	new texture;
	if(trim & 1) {
		texture = trim_image(x, y, w, h, keep);
		if(x > 0 || y > 0 || w > 0 || h > 0) {
			width = imgTexWidth();
			height = imgTexHeight();
		} else {
			width = imgWidth();
			height = imgHeight();
		}
	} else {
		texture = imgTexID();
		if(0 == strcmp(keep, "ON")) { imgKeepTex(texture); }
		width = imgTexWidth();
		height = imgTexHeight();
	}
	printf("Image decode finished '%d x %d'\n", width, height);
	return texture;
}
