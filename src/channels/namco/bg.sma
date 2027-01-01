// bg.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=6
// A window behind the page with nothing in it

#include <bn>

/* @line 5 */
main()
{
	for(;;) {
		new msg, a, b, c;
		while(0 != RecvMessage(msg, a, b, c)) { // throw away the messages
		}

		sleep;
	}
}
