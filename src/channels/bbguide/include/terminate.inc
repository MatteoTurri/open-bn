// The end of a page

#if defined _terminate_included
	#endinput
#endif
#define _terminate_included

public Terminate; // its script is TerminateThread
public isTerminate; // set by anybody: the page ends

// To the top menu, and the main script ends
/* @line 37 */
public terminate()
{
	printf("******************************\n");
	printf("terminate callback\n");
	printf("******************************\n");


	xmlLoadStart("$$BUILDIN_TOPMENU$$", _, _, XMLLOAD_MAIN);
	wait_xml_load(); // the top menu is there

	Abort(Scene(0));
}

// Only stops the caller, the loop is never reached; not used
/* @line 55 */
public CallTerminate()
{
	Abort(Self());
	for(;;) {
		isTerminate = 1;
		sleep;
	}
}

// The object whose script leaves the page; not used
/* @line 69 */
public CreateTerminate(parent)
{
	Terminate = CreateNull(parent);
	isTerminate = 0;
	AttachScript(Terminate, "TerminateThread");
}

// The same as terminate, when isTerminate is set
/* @line 81 */
public TerminateThread()
{
	new msg;
	for(;;) { // without a sleep: nothing else would run
		if(isTerminate) { break; }
		while(RecvMessage(msg)) { // throw away the messages
		}
	}
	printf("******************************\n");
	printf("terminate callback\n");
	printf("******************************\n");


	xmlLoadStart("$$BUILDIN_TOPMENU$$", _, _, XMLLOAD_MAIN);
	wait_xml_load();

	Abort(Scene(0));
}
