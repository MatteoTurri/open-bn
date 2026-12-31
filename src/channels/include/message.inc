/*
 * The messages between the scripts.
 */

#if KIT < 7 // Small 1.8.4 has no {Float,_}
native SendMessage(obj, msg, a, b, c, d);
native RecvMessage(&msg, &a=0, &b=0, &c=0, &d=0);
native FindMessage(msg, &a=0, &b=0, &c=0, &d=0);
#else
native SendMessage(obj, msg, {Float,_}:a, {Float,_}:b, {Float,_}:c, {Float,_}:d);
native RecvMessage(&msg, &{Float,_}:a=0, &{Float,_}:b=0, &{Float,_}:c=0, &{Float,_}:d=0);
// First message with this id
native FindMessage(msg, &{Float,_}:a=0, &{Float,_}:b=0, &c=0, &d=0);
#endif
native SendMessageStr(obj, msg, const str[]);
native RecvMessageStr(&msg, str[], maxlength);
native FindMessageStr(msg, str[], maxlength);

// Sleeps until msg arrives
/* @line 1:18 6:24 9:18 */
stock wait_message(msg, &a=0, &b=0, &c=0, &d=0)
{
	while(!FindMessage(msg, a, b, c, d)) { sleep; }
}

// The same, with a string
/* @line 1:23 6:29 */
stock wait_message_str(msg, text[], maxlen)
{
	while(!FindMessageStr(msg, text, maxlen)) { sleep; }
}
