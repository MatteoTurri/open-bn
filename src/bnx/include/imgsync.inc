// The waits for the image decoder and for the image trimmer

stock wait_image_decode()
{
	for(;;) {
		new status = imgDecSync();
		if(IMG_BUSY != status) {
			return status;
		}
		sleep;
	}
	return 0;
}

// There is no wait: imgTrimSync never answers IMG_BUSY
stock wait_image_trim()
{
	for(;;) {
		new status = imgTrimSync();
		if(IMG_BUSY != status) {
			return status;
		}
		sleep;
	}
	return 0;
}
