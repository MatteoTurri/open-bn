// Waits for a string message and for the sounds that load

stock wait_message_str(msg, text[], maxlen)
{
	while(!FindMessageStr(msg, text, maxlen)) {
		sleep;
	}
}

// Returns 1 when it is ready, -1 if it failed
stock wait_bgm_load()
{
	for(;;) {
		new status = soundBgmLoadSync();
		if(0 != status) {
			return status;
		}
		sleep;
	}
	return 0;
}

stock wait_se_load()
{
	for(;;) {
		new status = soundSeLoadSync();
		if(0 != status) {
			return status;
		}
		sleep;
	}
	return 0;
}
