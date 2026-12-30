// The format of a memory card for the ID, behind a dialog

// Returns 1 when it is done; status is the result
stock run_eds_format(focus_obj, device, dialog_id[], &status)
{
	new ok;

	status = edsClientFormat(device);
	if(0 != status) {
		printf("@@@ Error edsClientFormat() : [%d]\n", status);
		return 0;
	}
	status = wait_eds_with_dialog(focus_obj, dialog_id);
	switch(status) {
		case 0: {
			ok = 1;
		}
		case EDS_NO_CARD: { // no memory card
		}
		case EDS_CARD_CHANGED: {
		}
		default: {
			printf("@@@@ Error : Unknown format status. : [%d]\n", status);
		}
	}

	return ok;
}
