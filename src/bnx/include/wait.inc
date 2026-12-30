// Waits in frames, and the absolute value

stock ms_to_frames(ms)
{
	return ms * FrameRate() / 1000;
}

stock abs(value)
{
	return value > 0 ? value : -value;
}

stock wait_ms(ms)
{
	new frames = ms * FrameRate() / 1000;
	for(new i; i < frames; i++) {
		sleep;
	}
}

stock wait_forever()
{
	for(;;) { // until the script is destroyed
		sleep;
	}
}
