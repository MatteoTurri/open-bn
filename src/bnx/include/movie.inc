// The natives of movie.so: the play list and the player of the movies

#pragma library "movie"
native movieListClear();
native movieListAdd(const path[]);
native movieListNum();
native moviePlay(index); // until it ends or is stopped; returns 0 or an error
native movieGetTimeStart(const path[]); // the length of a movie
native movieGetTimeSync(&hours, &minutes, &seconds); // 0 while it reads, 1 done, -1 on an error
#pragma library
