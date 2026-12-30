// /opt0/bn/script/movie/pssmovie.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// Plays the movie of argument "file", then loads the page of argument "bref"

#include <core>
#include <bn>
#include <float>

#pragma dynamic 1280

#include "movie.inc"

play_list()
{
	if(0 == movieListNum()) {
		printf("playlist is empty.\n");
		return;
	}
	moviePlay(0); // the first one
}

new g_file[256];
new g_back_url[256];

main()
{
	GetArg("file", g_file, 256);
	GetArg("bref", g_back_url, 256);
	if(g_file[0]) {
		movieListClear();
		movieListAdd(g_file);
	}
	play_list();
	if(g_back_url[0]) {
		xmlLoadStart(g_back_url, "", "", XMLLOAD_MAIN);
	} else { // nowhere to go
	}
}
