// Waits for the XML loader and for the software keyboard

// Returns 1 when the page is loaded, -1 if it failed
stock wait_xml_load()
{
	new status;

	for(;;) {
		status = xmlLoadSync();
		if(0 != status) {
			return status;
		}
		sleep;
	}
	return 0;
}

// Returns 1 when the text is confirmed, -1 when cancelled
stock wait_skb()
{
	new status;

	for(;;) {
		status = skbSync();
		if(0 != status) {
			return status;
		}
		sleep;
	}
	return 0;
}
