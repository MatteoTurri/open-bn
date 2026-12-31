// The message box

const MSGBOX_INFO = 0;
const MSGBOX_ERROR = 1; // red
const MSGBOX_YESNO = 2;

// Sleeps until the answer (msgboxSync)
native msgboxStart(type, const message[], const yes[], const no[], flag);
native msgboxSync();

// Shows it and waits: 1 yes, 2 no, -1 cancelled
/* @line 8:36 */
stock run_msgbox(type, const message[], const yes[], const no[], flag)
{
	msgboxStart(type, message, yes, no, flag);
	for(;;) {
		new answer = msgboxSync();
		if(0 != answer) { return answer; }
		sleep;
	}
	return 0;
}
