// The images of the page, loaded one at a time

#if defined _ikuneko_texture_included
	#endinput
#endif
#define _ikuneko_texture_included

const TEXTURE_MAX = 32;
const TEXTURE_RETRIES = 5;

// States of a texture, and ways to load it
const TEXTURE_FREE = 0;
const TEXTURE_WAIT = 0;    // load_texture: comes back when it is loaded; never set
const TEXTURE_LOAD = 1;
const TEXTURE_PRELOAD = 2; // only downloads it
const TEXTURE_READY = 9;

new g_texture_path[128]; // where the images are
new g_texture_url[128]; // the one that loads
new g_texture_state[TEXTURE_MAX];
new g_texture_id[TEXTURE_MAX];
new g_texture_tag[TEXTURE_MAX];
new Float:g_texture_w[TEXTURE_MAX];
new Float:g_texture_h[TEXTURE_MAX];
new g_texture_next; // where to look for a free one
new g_texture_loading; // the one that loads, or -1
new g_texture_retries;

stock init_textures()
{
	new i;
	copy_string(g_texture_path, "", 128);
	for(i = 0; i < TEXTURE_MAX; i++) {
		g_texture_state[i] = TEXTURE_FREE;
		g_texture_id[i] = 0;
		g_texture_tag[i] = 0;
	}
	g_texture_next = 0;
	g_texture_loading = -1;
	g_texture_retries = 0;
}

// Follows the one that loads, then looks for the next: those to show come first
stock update_textures()
{
	new src[64], i;
	while(-1 != g_texture_loading) {
		if(IMG_BUSY == (i = imgDecSync())) break;

		// Loaded, or never
		if(i == IMG_DONE || g_texture_retries >= TEXTURE_RETRIES) {
			if(g_texture_retries >= TEXTURE_RETRIES) { // NOTE: bug: the last retry is lost even when it works
				printf("Error(boyaTex): Decode Error. give up!\n");
				g_texture_state[g_texture_loading] = TEXTURE_READY;
				g_texture_id[g_texture_loading] = 0;
				g_texture_w[g_texture_loading] = 1.0;
				g_texture_h[g_texture_loading] = 1.0;
			} else if(g_texture_state[g_texture_loading] == TEXTURE_PRELOAD) {
				g_texture_state[g_texture_loading] = TEXTURE_FREE;
				g_texture_tag[g_texture_loading] = 0;
			} else {
				g_texture_state[g_texture_loading] = TEXTURE_READY;
				g_texture_id[g_texture_loading] = imgTexID();
				g_texture_w[g_texture_loading] = float(imgTexOrgWidth());
				g_texture_h[g_texture_loading] = float(imgTexOrgHeight());
				imgKeepTex(g_texture_id[g_texture_loading]);
			}

			g_texture_retries = 0;
			for(i = 0; i < TEXTURE_MAX && TEXTURE_LOAD != g_texture_state[g_texture_loading]; i++) {
				g_texture_loading = (g_texture_loading + 1) % TEXTURE_MAX;
			}

			if(i >= TEXTURE_MAX) {
				for(i = 0; i < TEXTURE_MAX && TEXTURE_PRELOAD != g_texture_state[g_texture_loading]; i++) {
					g_texture_loading = (g_texture_loading + 1) % TEXTURE_MAX;
				}
				if(i < TEXTURE_MAX) {
					// Already loaded for something to show
					if(-1 != find_texture(g_texture_tag[g_texture_loading])) {
						g_texture_state[g_texture_loading] = TEXTURE_FREE;
						g_texture_tag[g_texture_loading] = 0;
						i = TEXTURE_MAX;
					}
				}
			}

			if(i < TEXTURE_MAX) {
				get_tag_data(src, g_texture_tag[g_texture_loading], "src", 64);
				sprintf(g_texture_url, "%s%s", g_texture_path, src);
				if(g_texture_state[g_texture_loading] == TEXTURE_PRELOAD) {
					imgDecStart(g_texture_url, 0, 0, -1, 100, 1);
				} else {
					imgDecStart(g_texture_url, 0, 0, -1, 100, 0);
				}
			} else {
				g_texture_loading = -1;
			}
		} else if(g_texture_retries < TEXTURE_RETRIES) {
			printf("Error(boyaTex): Decode Error. retry %d.\n", ++g_texture_retries);
			if(g_texture_state[g_texture_loading] == TEXTURE_PRELOAD) {
				imgDecStart(g_texture_url, 0, 0, -1, 100, 1);
			} else {
				imgDecStart(g_texture_url, 0, 0, -1, 100, 0);
			}
		}
	}
}

stock find_texture(tag)
{
	new i;
	for(i = 0; i < TEXTURE_MAX; i++) {
		if(g_texture_tag[i] == tag && TEXTURE_PRELOAD != g_texture_state[i]) return i;
	}
	return -1;
}

stock set_texture_path(path[])
{
	copy_string(g_texture_path, path, 128);
}

// TEXTURE_WAIT, TEXTURE_LOAD or TEXTURE_PRELOAD; the number of the texture, or -1
stock load_texture(tag, mode)
{
	new src[64], i;
	for(i = 0; i < TEXTURE_MAX && TEXTURE_FREE != g_texture_state[g_texture_next]; i++) {
		g_texture_next = (g_texture_next + 1) % TEXTURE_MAX;
	}
	if(i >= TEXTURE_MAX) {
		printf("Error(boyaTex): Out of texture buffer.\n");
		return -1;
	}
	if(TEXTURE_WAIT == mode) {
		while(-1 != g_texture_loading) {
			next_frame();
		}
		get_tag_data(src, tag, "src", 64);
		sprintf(g_texture_url, "%s%s", g_texture_path, src);
		imgDecStart(g_texture_url, 0, 0, -1, 100, 0);
		for(;;) {
			while(IMG_BUSY == (i = imgDecSync())) {
				next_frame();
			}
			if(IMG_FAILED != i) {
				g_texture_retries = 0;
				g_texture_state[g_texture_next] = TEXTURE_READY;
				g_texture_id[g_texture_next] = imgTexID();
				g_texture_tag[g_texture_next] = tag;
				g_texture_w[g_texture_next] = float(imgTexOrgWidth());
				g_texture_h[g_texture_next] = float(imgTexOrgHeight());
				imgKeepTex(g_texture_id[g_texture_next]);
				break;
			} else if(g_texture_retries < TEXTURE_RETRIES) {
				printf("Warning(boyaTex): Decode Error. retry %d.\n", ++g_texture_retries);
				imgDecStart(g_texture_url, 0, 0, -1, 100, 0);
			} else {
				printf("Warning(boyaTex): Decode Error. give yp!\n");
				g_texture_state[g_texture_next] = TEXTURE_FREE;
				g_texture_retries = 0;
				return -1;
			}
		}
	} else {
		if(g_texture_loading == -1) {
			get_tag_data(src, tag, "src", 64);
			sprintf(g_texture_url, "%s%s", g_texture_path, src);
			if(mode == TEXTURE_PRELOAD) {
				imgDecStart(g_texture_url, 0, 0, -1, 100, 1);
				g_texture_state[g_texture_next] = TEXTURE_PRELOAD;
			} else {
				imgDecStart(g_texture_url, 0, 0, -1, 100, 0);
				g_texture_state[g_texture_next] = TEXTURE_LOAD;
			}
			g_texture_tag[g_texture_next] = tag;
			g_texture_loading = g_texture_next;
		} else {
			if(mode == TEXTURE_PRELOAD) {
				g_texture_state[g_texture_next] = TEXTURE_PRELOAD;
			} else {
				g_texture_state[g_texture_next] = TEXTURE_LOAD;
			}
			g_texture_tag[g_texture_next] = tag;
		}

		// The size from the page, until the image is there
		if(get_tag_data(src, tag, "width", 64) == 1) {
			g_texture_w[g_texture_next] = atof(src);
		} else {
			g_texture_w[g_texture_next] = 0.0;
		}
		if(get_tag_data(src, tag, "height", 64) == 1) {
			g_texture_h[g_texture_next] = atof(src);
		} else {
			g_texture_h[g_texture_next] = 0.0;
		}
	}
	return g_texture_next;
}

stock is_texture_ready(texture)
{
	return g_texture_state[texture] == TEXTURE_READY ? 1 : 0;
}

stock release_texture(texture)
{
	g_texture_state[texture] = TEXTURE_FREE;
	g_texture_tag[texture] = 0;
	if(0 != g_texture_id[texture]) {
		imgReleaseTex(g_texture_id[texture]);
		g_texture_id[texture] = 0;
	}
}

stock count_free_textures()
{
	new count, i;
	count = 0;
	for(i = 0; i < TEXTURE_MAX; i++) {
		if(TEXTURE_FREE == g_texture_state[i]) {
			count++;
		}
	}
	return count;
}
