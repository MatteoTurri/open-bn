// Requests to the folder thread of the mailer that wait for the result

// Returns 0, ERR_NOSPACE or 1
stock remove_message(folder, index)
{
	new ret;

	SystemCommand(SYSCMD_BUSY, 1);
	if(!mx_RemoveMsgStart(folder, index)) { // the thread is busy
		SystemCommand(SYSCMD_BUSY, 0);
		return 1;
	}
	sleep;
	for(;;) {
		if(mx_SyncFolder(ret)) { // done
			break;
		}
		sleep;
	}

	SystemCommand(SYSCMD_BUSY, 0);
	return ret;
}

// index follows its mail
stock sort_messages(folder, key, order, &index)
{
	new ret;

	SystemCommand(SYSCMD_BUSY, 1);
	if(!mx_SortMsgStart(folder, key, order, index)) {
		SystemCommand(SYSCMD_BUSY, 0);
		return 1;
	}
	sleep;
	for(;;) {
		if(mx_SyncFolder(ret)) { // done
			break;
		}
		sleep;
	}

	SystemCommand(SYSCMD_BUSY, 0);
	return ret;
}

// Reads the list of folder, if it is not in memory yet
stock update_message_list(folder)
{
	new ret;

	SystemCommand(SYSCMD_BUSY, 1);
	mx_UpdateListStart(folder);
	sleep;
	for(;;) {
		if(mx_SyncFolder(ret)) { // done
			break;
		}
		sleep;
	}

	SystemCommand(SYSCMD_BUSY, 0);
	return ret;
}

// Returns the index of the new mail, or -1 with the errno in error
stock save_message(folder, index, to[], cc[], bcc[], subject[], body[], mode, src_folder, src_index, &error)
{
	new new_index;

	SystemCommand(SYSCMD_BUSY, 1);
	if(!mx_SetMsgStart(folder, index, to, cc, bcc, subject, body, mode, src_folder, src_index, error)) {
		SystemCommand(SYSCMD_BUSY, 0);
		return -1; // the thread is busy
	}
	sleep;
	for(;;) {
		if(mx_SyncFolder(new_index)) {
			break;
		}
		sleep;
	}

	SystemCommand(SYSCMD_BUSY, 0);
	return new_index;
}

// Returns 1 if the text was cut, -1 on an error
stock read_message_body(folder, index, body[], maxlen)
{
	new ret;

	if(!mx_GetMsgBodyStart(folder, index, body, maxlen)) { // the thread is busy
		return -1;
	}
	sleep;
	for(;;) {
		if(mx_SyncFolder(ret)) {
			break;
		}
		sleep;
	}
	return ret;
}

// Puts quote_mark before each line, and the text between head and tail
stock read_quoted_body(folder, index, body[], maxlen, quote_mark[], head[], tail[])
{
	new ret;

	if(!mx_GetMsgBodyStart(folder, index, body, maxlen, quote_mark, head, tail)) {
		return -1;
	}
	sleep;
	for(;;) {
		if(mx_SyncFolder(ret)) {
			break;
		}
		sleep;
	}
	return ret;
}
