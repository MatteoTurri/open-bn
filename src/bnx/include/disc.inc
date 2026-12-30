// The start of a top-level page and the filter of the detected disc types

stock start_top_page(keep_history)
{
	SetSystemParam(SYS_ALERT_ILLEGAL_DISC, 1); // the page before may have turned it off
	if(!keep_history) {
		hisClear();
	}
}

// Returns type if the page takes that disc, else 0
stock filter_disc_type(detect, type)
{
	new ret;

	if(type == CDVD_ILLEGAL) {
		return 0;
	}
	switch(detect) {
		case 0: { // detection is off
			ret = 0;
		}
		case DETECT_GAME: {
			if(type <= CDVD_PS2_DVD) { // up to CDVD_UNKNOWN there is no disc yet
				ret = type;
			}
		}
		case DETECT_MUSIC: {
			if(type <= CDVD_UNKNOWN || type == CDVD_PS1_CDDA || type == CDVD_PS2_CDDA || type == CDVD_CDDA) {
				ret = type;
			}
		}
		case DETECT_MOVIE: {
			if(type <= CDVD_UNKNOWN || type == CDVD_DVD_VIDEO || type == CDVD_DVD_VR) {
				ret = type;
			}
		}
		case DETECT_PHOTO: { // no disc for the photos
			ret = 0;
		}
		case DETECT_ALL: {
			ret = type;
		}
		default: {
			ret = 0;
		}
	}

	return ret;
}
