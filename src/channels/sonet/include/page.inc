// The way back from a page

#if defined _page_included
	#endinput
#endif
#define _page_included

#include <bn>

stock go_back()
{
	hisJump(-1);
}

// NOTE: bug: no return, so it is always 0
stock can_go_back()
{
	hisCheck(-1);
}
