// What the pages of Ikuneko share: the parts below, and the work of every frame

#if defined _ikuneko_included
	#endinput
#endif
#define _ikuneko_included

// Before anything else
stock init_parts()
{
	init_page();
	init_messages();
	init_textures();
	init_objects();
	init_animations();
	init_spare();
	init_lists();
}

// Every loop of the scripts waits here
stock next_frame()
{
	update_messages();
	update_textures();
	update_objects();
	update_animations();
	update_lists();
	sleep;
}

#include "ikuneko_link.inc"
#include "ikuneko_page.inc"
#include "ikuneko_message.inc"
#include "ikuneko_texture.inc"
#include "ikuneko_object.inc"
#include "ikuneko_animation.inc"
#include "ikuneko_list.inc"
