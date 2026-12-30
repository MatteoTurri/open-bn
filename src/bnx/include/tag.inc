// The FourCC of a string and the packing of color bytes

stock TAG(fourcc[])
{
	return swapchars(fourcc[0]); // the first four characters
}

stock pack_color_bytes(packed[], bytes[])
{
	for(new i; i < 4; i++) { // a cell for each color
		for(new j; j < 4; j++) {
			packed{i * 4 + 3 - j} = bytes[i * 4 + j]; // the first byte is the lowest
		}
	}
}
