// Checks of the credit card fields and of the save devices

stock is_valid_card_number(number[])
{
	new i;
	new c;

	if(!(strlen(number) >= 10 && strlen(number) <= 16)) { // 10 to 16 digits
		return 0;
	}
	for(i = 0; number{i}; i++) {
		c = number{i};
		if(!(c >= '0' && c <= '9')) {
			return 0;
		}
	}
	return 1;
}

stock is_valid_security_code(code[])
{
	new len;
	len = strlen(code);
	if(!(len >= 3 && len <= 4)) { // 3 or 4 characters
		return 0;
	}
	return 1;
}

// Tells whether the ID can be saved there; status comes from edsClientPoll
stock is_device_ready(device, status)
{
	device = device & ~EDS_SAVE_REPLACE;
	if(0 == device) { // the hard disk
		return 1;
	}
	if(device == 1) {
		if(status >> 4 & 3 == 2) { // bits 4-5: a PS2 memory card
			return 1;
		}
	} else if(device == 2) {
		if(status >> 0 & 3 == 2) { // bits 0-1, the same
			return 1;
		}
	}
	return 0;
}
