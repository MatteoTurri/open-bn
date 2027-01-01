// TM2 images, decoded like the others; the library of Small 1.8.4 has these functions

#if defined _tm2_included
	#endinput
#endif
#define _tm2_included

// TM2 images, now decoded like the others
stock start_tm2_decode(url[])
{
	return imgDecStart(url, 0, 0, -1, 100, 0);
}

// IMG_DONE or IMG_FAILED
stock wait_tm2_decode()
{
	return wait_image_decode();
}
